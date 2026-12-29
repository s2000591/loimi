// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
#include "Bench.h"
#include <sstream>
namespace loimi::tracker {
struct Session {
    Bench host;
    Grid grid;
    std::array<te::MidiClip*,tracks> clips{};
    std::array<te::ExternalPlugin*,tracks> plugins{};
    Pattern synced;
    explicit Session(te::Engine& e):host(e){}
    te::Edit& edit(){return *host.edit;}
    te::TransportControl& transport(){return edit().getTransport();}
    te::AudioTrack& track(int i){return *te::getAudioTracks(edit())[i];}
    void create(const File& working){
        host.edit=te::createEmptyEdit(host.engine,working);
        check(host.edit!=nullptr,"Empty edit");
        edit().ensureNumberOfAudioTracks(tracks);
        for(int i=0;i<tracks;++i){
            track(i).setName("Raita "+String(i+1));
            auto c=track(i).insertMIDIClip("01",span(8),nullptr);
            check(c!=nullptr,"MIDI clip");
            clips[i]=c.get();
        }
        sync(true);
    }
    void install(int i,const File& path){
        auto desc=host.inspect(path);
        auto p=edit().getPluginCache().createNewPlugin(te::ExternalPlugin::xmlTypeName,desc);
        auto* next=dynamic_cast<te::ExternalPlugin*>(p.get());
        check(next!=nullptr,"VST3 load failed");
        auto* prev=plugins[i];
        track(i).pluginList.insertPlugin(p,0,nullptr);
        next->initialiseFully();
        if(!next->getAudioPluginInstance()){
            next->deleteFromParent();
            throw std::runtime_error("VST3 load failed");
        }
        if(prev)prev->deleteFromParent();
        plugins[i]=next;
        edit().restartPlayback();
    }
    void sync(bool force=false){
        auto& pattern=grid.song;
        bool timing=force||synced.length!=pattern.length||synced.bpm!=pattern.bpm;
        if(timing){
            transport().stop(false,false);
            edit().tempoSequence.getTempo(0)->setBpm(pattern.bpm);
            auto end=te::TimePosition::fromSeconds(pattern.seconds(pattern.length));
            for(auto* c:clips)c->setEnd(end,true);
            transport().setLoopRange(span(pattern.seconds(pattern.length)));
        }
        for(int i=0;i<tracks;i++){
            int x=i*voices;
            if(!timing && synced.data[x]==pattern.data[x] && synced.data[x+1]==pattern.data[x+1])continue;
            auto& seq=clips[i]->getSequence();
            seq.clear(nullptr);
            pattern.events(i,[&](int note,int row,int duration,int vel){
                seq.addNote(note,te::BeatPosition::fromBeats(row*.25),
                    te::BeatDuration::fromBeats(duration*.25),vel,0,nullptr);
            });
        }
        synced=pattern;
    }
    void start(int row,bool loop){
        sync();
        auto& t=transport();
        t.looping=loop;
        t.setPosition(te::TimePosition::fromSeconds(grid.song.seconds(row)));
        t.play(false);
    }
    void save(const File& f){
        sync();
        std::ostringstream stream;
        stream<<"L1 "<<grid.song.length<<' '<<grid.song.bpm<<' '<<grid.step<<' '<<grid.octave;
        for(auto& col:grid.song.data)for(auto c:col)stream<<' '<<c.note<<' '<<c.volume;
        edit().state.setProperty("loimiGrid",String(stream.str()),nullptr);
        for(auto* p:plugins)if(p)p->flushPluginStateToValueTree();
        juce::TemporaryFile temp(f);
        check(te::EditFileOperations(edit()).writeToFile(temp.getFile(),false)
              &&temp.getFile().getSize()>0&&temp.overwriteTargetFileWithTemporary(),"Save failed");
    }
    void restore(const File& f){
        check(f.existsAsFile(),"File missing");
        host.edit=te::loadEditFromFile(host.engine,f);
        check(host.edit && te::getAudioTracks(edit()).size()>=tracks,"Invalid Loimi project");
        auto& s=grid.song;
        std::istringstream input(edit().state.getProperty("loimiGrid").toString().toStdString());
        std::string version;
        check((input>>version>>s.length>>s.bpm>>grid.step>>grid.octave)&&version=="L1"&&
            s.length>=1&&s.length<=capacity&&s.bpm>=30&&s.bpm<=300&&grid.step>=0&&grid.step<=9&&
            grid.octave>=0&&grid.octave<=7,"Unsupported Loimi pattern");
        for(auto& col:s.data)for(auto& c:col)
            check((input>>c.note>>c.volume)&&c.note>=cut&&c.note<=119&&c.volume>=0&&c.volume<=64,"Invalid cell");
        for(int i=0;i<tracks;++i){
            for(auto* c:track(i).getClips())if(auto* mc=dynamic_cast<te::MidiClip*>(c))clips[i]=mc;
            check(clips[i]!=nullptr,"Missing MIDI clip");
            for(auto* p:track(i).pluginList.getPlugins())if(auto* ext=dynamic_cast<te::ExternalPlugin*>(p)){
                ext->initialiseFully();
                check(ext->getAudioPluginInstance()!=nullptr,"Missing VST3");
                plugins[i]=ext;
            }
        }
        sync(true);
    }
    void render(const File& dest){
        sync();
        host.render(dest,grid.song.seconds(grid.song.length)+2.);
        transport().setLoopRange(span(grid.song.seconds(grid.song.length)));
    }
};
}
