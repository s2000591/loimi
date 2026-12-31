// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arrangement.h"
#include "TimelineCache.h"
#include "Automation.h"
#include "AudioClips.h"
#include <sstream>
namespace loimi::tracker {
inline juce::Colour trackColour(const LabelData& l,juce::Colour fallback){
    constexpr juce::uint32 colours[]={0,0xff3d806c,0xff406fa2,0xff805f9e,0xffa26b41,0xffa4495b,0xff387c86,0xff72723a};
    return l.colour>0&&l.colour<8?juce::Colour(colours[l.colour]):fallback;
}
struct Session {
    Bench host;
    Grid grid;
    TimelineCache timelineCache;
    std::vector<te::MidiClip*> clips;
    std::vector<te::ExternalPlugin*> plugins;
    std::vector<std::vector<Event>> compiled;
    int syncedRows=0,syncedFrom=0,syncedLength=0,syncedBpm=0;
    explicit Session(te::Engine& e):host(e){}
    te::Edit& edit(){return *host.edit;}
    te::TransportControl& transport(){return edit().getTransport();}
    te::AudioTrack& track(int i){return *te::getAudioTracks(edit())[i];}
    // Tracker tracks stay first. Mixer-only channels are real audio tracks in the same Edit.
    int mixCount(){return te::getAudioTracks(edit()).size();}
    String kind(int i){return track(i).state.getProperty("loimiMix").toString();}
    int addMix(const String& role,const String& name){
        auto t=edit().insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit()),nullptr);
        check(t!=nullptr,"Mikserin kanavaraja saavutettu");
        t->state.setProperty("loimiMix",role,nullptr);
        t->setName(name);
        return mixCount()-1;
    }
    int addBus(){
        int n=1;
        for(int i=grid.count();i<mixCount();++i)if(kind(i)=="bus")++n;
        auto name="Bussi "+String(n);
        for(int i=grid.count();i<mixCount();++i)if(track(i).getName()==name){
            name="Bussi "+String(++n);i=grid.count()-1;
        }
        return addMix("bus",name);
    }
    int destination(int i){
        auto* dest=track(i).getOutput().getDestinationTrack();
        if(dest)for(int j=grid.count();j<mixCount();++j)if(&track(j)==dest)return j;
        return -1;
    }
    bool canRoute(int from,int to){
        if(to==-1)return true;
        if(to<grid.count()||to>=mixCount()||kind(to)!="bus")return false;
        for(int n=mixCount();n-->0&&to>=0;){
            if(to==from)return false;
            to=destination(to);
        }
        return to<0;
    }
    void route(int i,int to){
        check(canRoute(i,to),"Virheellinen tai kiertävä reitti");
        auto& out=track(i).getOutput();
        if(to<0)out.setOutputToDefaultDevice(false);
        else out.setOutputToTrack(&track(to));
        edit().restartPlayback();
    }
    void deleteBus(int i){
        check(i>=grid.count()&&kind(i)=="bus"&&effects(i).empty(),"Poista ensin bussin efektit");
        for(int j=0;j<mixCount();++j)check(destination(j)!=i,"Ohjaa ensin bussin tulot muualle");
        edit().deleteTrack(&track(i));
        edit().restartPlayback();
    }
    te::RackInstance* rack(int i){
        for(auto* p:chain(i).getPlugins())if(auto* r=dynamic_cast<te::RackInstance*>(p))return r;
        return nullptr;
    }
    void splitOutputs(int i){
        check(i>=0&&i<grid.count()&&plugins[i]&&!rack(i),"Valitse soitin ilman erillislähtöjä");
        auto* synth=plugins[i];
        auto* instance=synth->getAudioPluginInstance();
        check(instance!=nullptr,"VST3 puuttuu");
        auto original=instance->getBusesLayout();
        auto layout=original;
        for(int b=1;b<layout.outputBuses.size();++b)
            if(layout.outputBuses[b].isDisabled())layout.outputBuses.getReference(b)=instance->getBus(false,b)->getDefaultLayout();
        struct Pair {int left,right;String name;};
        std::vector<Pair> outputs;
        int pin=1;
        for(int b=0;b<layout.outputBuses.size();++b){
            int width=layout.outputBuses[b].size();
            for(int j=0;j<width;j+=2){
                String name=instance->getBus(false,b)->getName();
                if(width>2)name+=" "+String(1+j/2);
                outputs.push_back({pin+j,pin+std::min(j+1,width-1),name});
            }
            pin+=width;
        }
        check(outputs.size()>1&&pin<=65,"Soitin tarvitsee vähintään kaksi lähtöä, enintään 64 kanavaa");
        check(!transport().isPlaying(),"Pysäytä toisto ennen lähtöjen muutosta");
        if(layout!=original)check(synth->setBusesLayout(layout),"VST3 ei hyväksynyt lisälähtöjä");
        const int before=mixCount();
        te::Plugin::Array source;source.add(synth);
        te::RackType::Ptr group;
        try{
            for(size_t j=1;j<outputs.size();++j)
                addMix("out",synth->getName()+" / "+outputs[j].name);
            group=te::RackType::createTypeToWrapPlugins(source,edit());
            check(group&&group->getOutputNames().size()>=pin,"VST3-lähtöjen luonti epäonnistui");
            for(int j=0;j<int(outputs.size());++j){
                int dest=j?before+j-1:i;
                auto p=chain(dest).insertPlugin(te::RackInstance::create(*group),0);
                auto* r=dynamic_cast<te::RackInstance*>(p.get());
                check(r!=nullptr,"Mikserilähtö puuttuu");
                r->setNumOutputChannels(2);
                r->setInputMapping(0,-1);r->setInputMapping(1,-1);
                r->setOutputMapping(0,outputs[j].left);
                r->setOutputMapping(1,outputs[j].right);
            }
            edit().restartPlayback();
        }catch(...){
            while(mixCount()>before)edit().deleteTrack(&track(mixCount()-1));
            if(group){
                if(auto* r=rack(i))r->deleteFromParent();
                synth->removeFromParent();chain(i).insertPlugin(synth,0,nullptr);
                edit().getRackList().removeRackType(group);
            }
            if(layout!=original)synth->setBusesLayout(original);
            edit().restartPlayback();throw;
        }
    }
    void joinOutputs(int i){
        auto* main=rack(i);
        check(i>=0&&i<grid.count()&&main&&plugins[i],"Ei erillislähtöjä");
        check(!transport().isPlaying(),"Pysäytä toisto ennen lähtöjen muutosta");
        auto group=main->type;
        std::vector<int> remove;
        for(int j=mixCount()-1;j>=grid.count();--j)
            if(auto* r=rack(j);r&&r->type==group){
                check(effects(j).empty(),"Poista ensin lisälähtöjen efektit");
                remove.push_back(j);
            }
        te::Plugin::Ptr synth=plugins[i];
        synth->removeFromParent();
        for(int j:remove)edit().deleteTrack(&track(j));
        main->deleteFromParent();
        chain(i).insertPlugin(synth,0,nullptr);
        edit().getRackList().removeRackType(group);
        edit().restartPlayback();
    }
    void create(const File& working){
        host.edit=te::createEmptyEdit(host.engine,working);
        check(host.edit!=nullptr,"Empty edit");
        for(int i=0;i<grid.count();++i)appendChannel(i);
        sync(true);
    }
    void appendChannel(int i){
        if(i>0&&mixCount()>i&&kind(i).isNotEmpty()){
            auto t=edit().insertNewAudioTrack(te::TrackInsertPoint(track(i),true),nullptr);
            check(t!=nullptr,"Raitaraja saavutettu");
        }else edit().ensureNumberOfAudioTracks(i+1);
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
            check(!rack(remove),"Sulje ensin soittimen lisälähdöt mikserissä");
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
    te::ExternalPlugin* install(int i,const File& path,bool instrument=true,const juce::PluginDescription* picked=nullptr,te::ExternalPlugin* before=nullptr){
        check(i>=0||!instrument,"Master accepts effects only");
        check(!instrument||audio(i).empty(),"Valitse soittimelle raita ilman audioklippejä.");
        check(!instrument||!rack(i),"Sulje ensin soittimen lisälähdöt mikserissä");
        auto desc=picked?*picked:host.inspect(path,instrument);
        if(picked){
            check(desc.pluginFormatName=="VST3"&&desc.isInstrument==instrument&&path.exists(),"Plugin puuttuu. Päivitä haku.");
            host.engine.getPluginManager().knownPluginList.addType(desc);
        }

        auto p=edit().getPluginCache().createNewPlugin(te::ExternalPlugin::xmlTypeName,desc);
        auto* next=dynamic_cast<te::ExternalPlugin*>(p.get());
        check(next!=nullptr,"VST3 load failed");
        auto& list=chain(i);
        list.insertPlugin(p,before?list.indexOf(before):instrument?0:(i<0?-1:list.indexOf(fader(i))),nullptr);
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
        return next;
    }
    template<class F> void visitAutomation(F fn){
        auto visit=[&](te::Plugin& plugin){
            for(auto* p:plugin.getAutomatableParameters())if(p->hasAutomationPoints())fn(*p);
        };
        for(int i=-1;i<mixCount();++i){
            visit(*fader(i));
            if(i>=0&&i<grid.count()&&rack(i)&&plugins[i])visit(*plugins[i]);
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
        auto events=timelineCache.build(grid);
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
    bool loopFromMarker=false;
    void seekClip(int track,int target){
        auto& t=transport();
        const auto position=timeAt(grid.song.seconds(target));
        if(t.looping.get()){
            const auto span=t.getLoopRange();
            if(loopFromMarker||position<span.getStart()||position>=span.getEnd()){
                const int first=grid.startRow(grid.part,track);
                const int end=first+grid.clipRows(grid.part,track);
                t.setLoopRange({timeAt(grid.song.seconds(loopFromMarker?target:first)),timeAt(grid.song.seconds(end))});
            }
        }
        t.setPosition(position);
    }
    void start(int row,bool loop,bool beginning=false,int shift=0,int durationRows=0,bool fromMarker=false){
        sync();
        loopFromMarker=loop&&fromMarker;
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
        for(int i=-1;i<mixCount();++i)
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
        check(mixCount()>=grid.count(),"Track count mismatch");
        for(int i=0;i<mixCount();++i)
            check(i<grid.count()?kind(i).isEmpty():kind(i)=="out"||kind(i)=="bus","Invalid mixer channel");
        clips.assign(grid.count(),nullptr);plugins.assign(grid.count(),nullptr);
        compiled.resize(grid.count());
        for(int i=-1;i<mixCount();++i){
            check(fader(i)!=nullptr,"Missing fader");
            if(i>=0&&i<grid.count()){
                if(auto* r=rack(i);r&&r->type){
                    for(auto* inner:r->type->getPlugins())if(auto* synth=dynamic_cast<te::ExternalPlugin*>(inner)){
                        synth->initialiseFully();
                        check(synth->getAudioPluginInstance()!=nullptr,"Missing multi-output VST3");
                        plugins[i]=synth;
                    }
                    check(plugins[i]!=nullptr,"Missing multi-output instrument");
                }
                for(auto* c:track(i).getClips())if(auto* mc=dynamic_cast<te::MidiClip*>(c))clips[i]=mc;
                check(clips[i]!=nullptr,"Missing MIDI clip");
            }
            for(auto* p:chain(i).getPlugins())if(auto* ext=dynamic_cast<te::ExternalPlugin*>(p)){
                ext->initialiseFully();
                check(ext->getAudioPluginInstance()!=nullptr,"Missing VST3");
                if(i>=0&&i<grid.count()&&ext->isSynth())plugins[i]=ext;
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
