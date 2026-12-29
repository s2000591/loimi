// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arrangement.h"
#include "Bench.h"
#include <sstream>
namespace loimi::tracker {
struct Session {
    Bench host;
    Grid grid;
    std::array<te::MidiClip*,tracks> clips{};
    std::array<te::ExternalPlugin*,tracks> plugins{};
    std::array<std::vector<Event>,tracks> compiled;
    int syncedRows=0,syncedFrom=0,syncedLength=0,syncedBpm=0;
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
    void setLoop(){
        int start=grid.offset(grid.part);
        auto pos=[&](int row){return te::TimePosition::fromSeconds(grid.song.seconds(row));};
        transport().setLoopRange({pos(start),pos(start+grid.song.length)});
    }
    void sync(bool force=false){
        grid.commit();
        const auto& pattern=grid.song;
        const int rows=grid.total(),from=grid.offset(grid.part);
        bool timing=force||syncedRows!=rows||syncedBpm!=pattern.bpm;
        bool range=timing||syncedFrom!=from||syncedLength!=pattern.length;
        if(timing){
            transport().stop(false,false);
            edit().tempoSequence.getTempo(0)->setBpm(pattern.bpm);
            auto end=te::TimePosition::fromSeconds(pattern.seconds(rows));
            for(auto* c:clips)c->setEnd(end,true);
        }
        if(range){
            setLoop();
            if(!timing&&transport().looping.get()&&transport().isPlaying())
                transport().setPosition(te::TimePosition::fromSeconds(pattern.seconds(from)));
        }
        for(int i=0;i<tracks;++i){
            auto next=grid.timeline(i);
            if(!force&&next==compiled[i])continue;
            auto& seq=clips[i]->getSequence();
            seq.clear(nullptr);
            for(auto n:next)
                seq.addNote(n.note,te::BeatPosition::fromBeats(n.row*.25),
                    te::BeatDuration::fromBeats(n.duration*.25),n.velocity,0,nullptr);
            compiled[i]=std::move(next);
        }
        syncedRows=rows;syncedFrom=from;syncedLength=pattern.length;syncedBpm=pattern.bpm;
    }
    void start(int row,bool loop,bool beginning=false){
        sync();
        auto& t=transport();
        t.looping=loop;
        int target=beginning?0:grid.offset(grid.part)+row;
        t.setPosition(te::TimePosition::fromSeconds(grid.song.seconds(target)));
        t.play(false);
    }
    void save(const File& f){
        sync();
        edit().state.setProperty("loimiGrid",String(storeGrid(grid)),nullptr);
        for(auto* p:plugins)if(p)p->flushPluginStateToValueTree();
        juce::TemporaryFile temp(f);
        check(te::EditFileOperations(edit()).writeToFile(temp.getFile(),false)
              &&temp.getFile().getSize()>0&&temp.overwriteTargetFileWithTemporary(),"Save failed");
    }
    void restore(const File& f){
        check(f.existsAsFile(),"File missing");
        host.edit=te::loadEditFromFile(host.engine,f);
        check(host.edit && te::getAudioTracks(edit()).size()>=tracks,"Invalid Loimi project");
        grid=readGrid(edit().state.getProperty("loimiGrid").toString().toStdString());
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
        host.render(dest,grid.song.seconds(grid.total())+2.);
        setLoop();
    }
};
}
