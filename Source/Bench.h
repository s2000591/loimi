// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <tracktion_engine/tracktion_engine.h>
#include "Pattern.h"
#include <stdexcept>

namespace loimi {
namespace te = tracktion;
using juce::File;
using juce::String;
inline void check(bool result, const String& msg) {
    if(!result) throw std::runtime_error(msg.toStdString());
}

inline te::TimeRange span(double seconds) {
    return {te::TimePosition::fromSeconds(0.),te::TimePosition::fromSeconds(seconds)};
}

struct Bench {
    te::Engine& engine;
    std::unique_ptr<te::Edit> edit;
    std::array<te::MidiClip*,2> clips{};
    std::array<te::ExternalPlugin*,2> synth{};
    bool alternate=false;

    explicit Bench(te::Engine& e): engine(e) {}

    juce::PluginDescription inspect(const File& path,bool instrument=true) {
        auto& pm=engine.getPluginManager();
        for(auto* format:pm.pluginFormatManager.getFormats()) {
            if(format->getName()!="VST3") continue;
            juce::OwnedArray<juce::PluginDescription> found;
            format->findAllTypesForFile(found,path.getFullPathName());
            for(auto* d:found) if(d->isInstrument==instrument) {
                pm.knownPluginList.addType(*d);
                return *d;
            }
        }
        throw std::runtime_error(instrument?"VST3-instrumenttia ei löytynyt.":"VST3-efektiä ei löytynyt.");
    }
    void start(const File& path,const File& work) {
        const auto description=inspect(path);
        edit=te::createEmptyEdit(engine,work);
        check(edit!=nullptr,"Tyhjä projekti ei auennut.");
        edit->ensureNumberOfAudioTracks(2);
        edit->tempoSequence.getTempo(0)->setBpm(60.);
        for(int i=0;i<2;++i){
            auto& track=*te::getAudioTracks(*edit)[i];
            track.setName(i==0?"01 / G C E C":"02 / G");
            auto plugin=edit->getPluginCache().createNewPlugin(te::ExternalPlugin::xmlTypeName,description);
            check(plugin!=nullptr,"VST3-lataus epäonnistui.");
            track.pluginList.insertPlugin(plugin,0,nullptr);
            synth[i]=dynamic_cast<te::ExternalPlugin*>(plugin.get());
            auto clip=track.insertMIDIClip(i==0?"A":"G",span(8),nullptr);
            clips[i]=clip.get();
            validate(i);
            write(i);
        }
        loop();
    }
    void validate(int i) {
        check(clips[i] && synth[i],"Raidalta puuttuu soitin tai MIDI-klippi.");
        synth[i]->initialiseFully();
        check(synth[i]->getAudioPluginInstance()!=nullptr,"Tämä VST3 ei latautunut synkronisesti.");
    }
    void loop() {
        auto& t=edit->getTransport();
        t.setLoopRange(span(8));
        t.looping=true;
    }
    void write(int i) {
        auto& list=clips[i]->getSequence();
        list.clear(nullptr);
        playPattern(i,alternate,[&](Note n){
            list.addNote(n.pitch,te::BeatPosition::fromBeats(n.row*.25),
                te::BeatDuration::fromBeats(n.duration*.25),n.velocity,0,nullptr);
        });
    }
    void swapPattern(){
        alternate=!alternate;
        write(0);
        edit->state.setProperty("loimiB",alternate,nullptr);
        // Keep the existing transport and the long note on lane 2.
    }
    bool connectMidi(int index=0,const String& deviceID={}){
        bool routed=false,modified=false;
        for(auto& input:engine.getDeviceManager().getMidiInDevices()){
            if(input->getDeviceType()!=te::InputDevice::physicalMidiDevice) continue;
            if(deviceID.isNotEmpty()&&input->getDeviceID()!=deviceID)continue;
            input->setEnabled(true);
            input->setMonitorMode(te::InputDevice::MonitorMode::on);
        }
        edit->getTransport().ensureContextAllocated();
        for(auto* input:edit->getAllInputDevices())
            if(input->getInputDevice().getDeviceType()==te::InputDevice::physicalMidiDevice) {
                auto id=te::getAudioTracks(*edit)[index]->itemID;
                bool selected=deviceID.isEmpty()||input->getInputDevice().getDeviceID()==deviceID;
                for(auto old:input->getTargets()){
                    if(selected&&old==id)continue;
                    auto result=input->removeTarget(old,&edit->getUndoManager());
                    check(result.wasOk(),result.getErrorMessage());
                    modified=true;
                }
                if(!selected)continue;
                if(!input->getTargets().contains(id)){
                    auto result=input->setTarget(id,true,&edit->getUndoManager(),0);
                    check(bool(result),"MIDI-reititys epäonnistui.");
                    modified=true;
                }
                routed=true;
            }
        if(modified)edit->restartPlayback();
        return routed;
    }
    void save(const File& file) {
        for(auto* plugin:synth) plugin->flushPluginStateToValueTree();
        juce::TemporaryFile temp(file);
        check(te::EditFileOperations(*edit).writeToFile(temp.getFile(),false)
              && temp.getFile().getSize()>0 && temp.overwriteTargetFileWithTemporary(),
              "Projektin kirjoitus epäonnistui.");
    }
    void restore(const File& file) {
        check(file.existsAsFile(),"Tallennusta ei ole vielä.");
        edit=te::loadEditFromFile(engine,file);
        check(edit && te::getAudioTracks(*edit).size()>=2,"Virheellinen koepenkin projekti.");
        alternate=bool(edit->state.getProperty("loimiB",false));
        for(int i=0;i<2;i++){
            auto& track=*te::getAudioTracks(*edit)[i];
            for(auto* c:track.getClips()) if(auto* clip=dynamic_cast<te::MidiClip*>(c)) clips[i]=clip;
            for(auto* p:track.pluginList.getPlugins()) if(auto* ext=dynamic_cast<te::ExternalPlugin*>(p)) synth[i]=ext;
            validate(i);
        }
        loop();
    }
    void render(const File& dest,double duration=10) {
        juce::WavAudioFormat format;
        te::Renderer::Parameters params(*edit);
        params.destFile=dest;
        params.time=span(duration);
        params.tracksToDo=te::toBitSet(te::getAllTracks(*edit));
        params.audioFormat=&format;
        params.bitDepth=32;
        params.sampleRateForAudio=48000;
        params.canRenderInMono=false;
        params.useMasterPlugins=true;
        edit->getTransport().looping=false;
        auto file=te::Renderer::renderToFile("Loimi WAV",params);
        loop();
        check(file.existsAsFile(),"WAV-vienti epäonnistui.");
    }
};
}
