// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arrangement.h"
#include "Automation.h"
#include "AudioClips.h"
#include <sstream>
namespace loimi::tracker {
struct Session {
    Bench host;
    Grid grid;
    std::vector<te::MidiClip*> clips;
    std::vector<te::ExternalPlugin*> plugins;
    std::vector<std::vector<Event>> compiled;
    int syncedRows=0,syncedFrom=0,syncedLength=0,syncedBpm=0;
    explicit Session(te::Engine& e):host(e){}
    te::Edit& edit(){return *host.edit;}
    te::TransportControl& transport(){return edit().getTransport();}
    te::AudioTrack& track(int i){return *te::getAudioTracks(edit())[i];}
    void create(const File& working){
        host.edit=te::createEmptyEdit(host.engine,working);
        check(host.edit!=nullptr,"Empty edit");
        for(int i=0;i<grid.count();++i)appendChannel(i);
        sync(true);
    }
    void appendChannel(int i){
        edit().ensureNumberOfAudioTracks(i+1);
        track(i).setName("Raita "+String(i+1));
        auto c=track(i).insertMIDIClip("01",span(8),nullptr);
        check(c!=nullptr,"MIDI clip");
        clips.push_back(c.get());plugins.push_back(nullptr);compiled.emplace_back();
    }
    void resizeTracks(int remove=-1){
        if(remove<0){
            check(grid.count()<maxTracks,"Enintään 32 raitaa");
            appendChannel(grid.count());
        }else{
            check(grid.count()>1&&remove<grid.count(),"Viimeistä raitaa ei voi poistaa");
            edit().deleteTrack(&track(remove));
            clips.erase(clips.begin()+remove);
            plugins.erase(plugins.begin()+remove);
            compiled.erase(compiled.begin()+remove);
        }
        grid.resizeTracks(remove);
        for(int i=0;i<grid.count();++i)track(i).setName("Raita "+String(i+1));
        sync(true);
    }
    // -1 is the stereo master. Inserts always precede the channel fader.
    te::PluginList& chain(int i){return i<0?edit().getMasterPluginList():track(i).pluginList;}
    te::VolumeAndPanPlugin* fader(int i){
        return i<0?edit().getMasterVolumePlugin().get():track(i).getVolumePlugin();
    }
    std::vector<te::ExternalPlugin*> effects(int i){
        std::vector<te::ExternalPlugin*> result;
        for(auto* p:chain(i).getPlugins())
            if(auto* fx=dynamic_cast<te::ExternalPlugin*>(p);fx&&!fx->isSynth())result.push_back(fx);
        return result;
    }
    void swapEffects(int i,int a,int b){
        auto fx=effects(i);
        auto parent=fx.at(a)->state.getParent();
        auto from=parent.indexOf(fx.at(a)->state),to=parent.indexOf(fx.at(b)->state);
        check(from>=0&&to>=0,"Missing insert");
        parent.moveChild(from,to,&edit().getUndoManager());
        edit().restartPlayback();
    }
    std::vector<Wave*> audio(int i){return waves(track(i));}
    double songEnd(){
        double end=grid.song.seconds(grid.midiEnd());
        for(int i=0;i<grid.count();++i)
            for(auto* w:audio(i))end=std::max(end,w->getPosition().getEnd().inSeconds());
        return end;
    }
    void install(int i,const File& path,bool instrument=true){
        check(i>=0||!instrument,"Master accepts effects only");
        check(!instrument||audio(i).empty(),"Valitse soittimelle raita ilman audioklippejä.");
        auto desc=host.inspect(path,instrument);

        auto p=edit().getPluginCache().createNewPlugin(te::ExternalPlugin::xmlTypeName,desc);
        auto* next=dynamic_cast<te::ExternalPlugin*>(p.get());
        check(next!=nullptr,"VST3 load failed");
        auto& list=chain(i);
        list.insertPlugin(p,instrument?0:(i<0?-1:list.indexOf(fader(i))),nullptr);
        check(list.indexOf(next)>=0,"VST3 insert failed");
        next->initialiseFully();
        if(!next->getAudioPluginInstance()){
            next->deleteFromParent();
            throw std::runtime_error("VST3 load failed");
        }
        if(instrument){
            if(plugins[i])plugins[i]->deleteFromParent();
            plugins[i]=next;
        }
        edit().restartPlayback();
    }
    template<class F> void visitAutomation(F fn){
        auto visit=[&](te::Plugin& plugin){
            for(auto* p:plugin.getAutomatableParameters())if(p->hasAutomationPoints())fn(*p);
        };
        for(int i=-1;i<grid.count();++i){
            visit(*fader(i));
            for(auto* plugin:chain(i).getPlugins())
                if(auto* ext=dynamic_cast<te::ExternalPlugin*>(plugin))visit(*ext);
        }
    }
    void setLoop(){
        int start=grid.offset(grid.part);
        auto pos=[&](int row){return te::TimePosition::fromSeconds(grid.song.seconds(row));};
        transport().setLoopRange({pos(start),pos(start+grid.song.length)});
    }
    void sync(bool force=false){
        grid.commit();
        const auto& pattern=grid.song;
        const int rows=grid.midiEnd(),from=grid.offset(grid.part);
        bool timing=force||syncedRows!=rows||syncedBpm!=pattern.bpm;
        bool range=timing||syncedFrom!=from||syncedLength!=pattern.length;
        if(timing){
            transport().stop(false,false);
            auto* tempo=edit().tempoSequence.getTempo(0);
            const double oldBpm=tempo->getBpm();
            tempo->setBpm(pattern.bpm);
            if(oldBpm!=pattern.bpm)visitAutomation([&](Parameter& p){
                if(!p.automatableEditElement.remapOnTempoChange)
                    p.getCurve().rescaleAllPositions(oldBpm/pattern.bpm,nullptr);
                p.curveHasChanged();p.updateStream();
            });
            auto end=te::TimePosition::fromSeconds(pattern.seconds(rows));
            for(auto* c:clips)c->setEnd(end,true);
        }
        if(range){
            setLoop();
            if(!timing&&transport().looping.get()&&transport().isPlaying())
                transport().setPosition(te::TimePosition::fromSeconds(pattern.seconds(from)));
        }
        auto events=grid.timelines();
        for(int i=0;i<grid.count();++i){
            auto& next=events[i];
            if(!force&&next==compiled[i])continue;
            auto& seq=clips[i]->getSequence();
            seq.clear(nullptr);
            for(auto n:next)
                seq.addNote(n.note,te::BeatPosition::fromBeats(double(n.startTick())/ppq),
                    te::BeatDuration::fromBeats(double(n.ticks)/ppq),n.velocity,0,nullptr);
            compiled[i]=std::move(next);
        }
        syncedRows=rows;syncedFrom=from;syncedLength=pattern.length;syncedBpm=pattern.bpm;
    }
    void start(int row,bool loop,bool beginning=false,int shift=0,int durationRows=0){
        sync();
        auto& t=transport();
        if(loop){
            int first=grid.offset(grid.part)+shift;
            int last=first+(durationRows?durationRows:grid.song.length);
            t.setLoopRange({timeAt(grid.song.seconds(first)),timeAt(grid.song.seconds(last))});
            if(grid.offset(grid.part)+row>=last)row=shift;
        }
        t.looping=loop;
        int target=beginning?0:grid.offset(grid.part)+row;
        t.setPosition(te::TimePosition::fromSeconds(grid.song.seconds(target)));
        t.play(false);
    }
    void save(const File& f){
        sync();
        edit().state.setProperty("loimiGrid",String(storeGrid(grid)),nullptr);
        for(auto* p:plugins)if(p)p->flushPluginStateToValueTree();
        for(int i=-1;i<grid.count();++i)
            for(auto* fx:effects(i))fx->flushPluginStateToValueTree();
        juce::TemporaryFile temp(f);
        check(te::EditFileOperations(edit()).writeToFile(temp.getFile(),false)
              &&temp.getFile().getSize()>0&&temp.overwriteTargetFileWithTemporary(),"Save failed");
    }
    void restore(const File& f){
        check(f.existsAsFile(),"File missing");
        host.edit=te::loadEditFromFile(host.engine,f);
        check(host.edit!=nullptr,"Invalid Loimi project");
        grid=readGrid(edit().state.getProperty("loimiGrid").toString().toStdString());
        check(te::getAudioTracks(edit()).size()==grid.count(),"Track count mismatch");
        clips.assign(grid.count(),nullptr);plugins.assign(grid.count(),nullptr);
        compiled.resize(grid.count());
        for(int i=-1;i<grid.count();++i){
            check(fader(i)!=nullptr,"Missing fader");
            if(i>=0){
                for(auto* c:track(i).getClips())if(auto* mc=dynamic_cast<te::MidiClip*>(c))clips[i]=mc;
                check(clips[i]!=nullptr,"Missing MIDI clip");
            }
            for(auto* p:chain(i).getPlugins())if(auto* ext=dynamic_cast<te::ExternalPlugin*>(p)){
                ext->initialiseFully();
                check(ext->getAudioPluginInstance()!=nullptr,"Missing VST3");
                if(i>=0&&ext->isSynth())plugins[i]=ext;
            }
        }
        sync(true);
        visitAutomation(prepareAutomation);
    }
    void render(const File& dest){
        sync();
        for(int i=0;i<grid.count();++i)for(auto* w:audio(i)){
            auto file=w->getOriginalFile();
            check(file.existsAsFile(),"Puuttuva WAV / "+file.getFullPathName());
            check(file!=dest,"Lähdetiedostoa ei voi korvata.");
        }
        host.render(dest,songEnd()+2.);
        setLoop();
    }
};
}
