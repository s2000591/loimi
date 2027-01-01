// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
#include "Roll/Core.h"
#include <functional>
#include <map>
#include <set>

namespace loimi::tracker {
static_assert(rowTicks==roll::trackerRow && ppq==roll::beat);

// The roll edits the selected source loop. IDs last for this editing session.
// Grid owns the only undo history and the only persistent note data.
struct RollDocument final:roll::Document {
    using ID=std::uint64_t;
    struct Address {int lane,row,slot;};
    Grid& grid;
    const int track;
    std::function<void()> changed;
    std::function<void(const char*)> warning;
    explicit RollDocument(Grid& g,int t):grid(g),track(t){read({});}
    // Transport positions are absolute, even for clips moved in the arrangement.
    int playbackRow(int localRow)const{
        return grid.startRow(grid.part,track)+std::clamp(localRow,0,grid.clipRows(grid.part,track)-1);
    }
    int length()const override{return grid.loopLength(track)*rowTicks;}
    Meter meter()const override{return grid.order[grid.part].meter;}
    const roll::Notes& notes()const override{return visible;}
    ID nextId()override{return ++last;}
    bool canUndo()const override{return depth>0&&!grid.past.empty();}
    bool canRedo()const override{return undone>0&&!grid.future.empty();}
    void undo()override{if(canUndo())step(false);}
    void redo()override{if(canRedo())step(true);}

    void apply(const roll::Edit& e)override{
        if(e.empty())return;
        // A dynamics edit must preserve tracker gate=0, chord slots and column routing.
        if(e.before.size()==e.after.size()){
            bool dynamics=true;
            for(size_t i=0;i<e.after.size();++i){
                auto n=e.before[i];
                n.velocity=e.after[i].velocity;
                if(n!=e.after[i]||n.velocity<1||n.velocity>127||!location.count(n.id)){
                    dynamics=false;break;
                }
            }
            if(dynamics){
                grid.remember();
                for(const auto& n:e.after){
                    auto [v,y,k]=location.at(n.id);
                    auto& c=grid.song.data[track*voices+v][y];
                    Tone& tone=k?c.extra[k-1]:static_cast<Tone&>(c);
                    if(tone.velocity()==n.velocity)continue;
                    tone.exactVelocity=n.velocity;
                    tone.volume=(n.velocity+1)/2;
                }
                depth=std::min(128,depth+1);undone=0;
                grid.commit();
                for(auto& n:visible){
                    auto [v,y,k]=location.at(n.id);
                    const auto& c=grid.song.data[track*voices+v][y];
                    n.velocity=k?c.extra[k-1].velocity():c.velocity();
                }
                if(changed)changed();
                return;
            }
        }
        auto& lanes=grid.song.data;
        std::array<Lane,voices> work;
        std::copy_n(lanes.begin()+track*voices,voices,work.begin());
        std::set<ID> removed;
        for(auto& n:e.before)removed.insert(n.id);
        roll::Notes keep;
        // Remove in reverse slot order so indices into a chord stay valid.
        for(auto it=visible.rbegin();it!=visible.rend();++it){
            if(!removed.count(it->id))continue;
            auto [v,y,k]=location.at(it->id);
            auto& c=work[v][y];
            if(k)c.extra.erase(c.extra.begin()+k-1);
            else if(c.extra.empty())c={};
            else{static_cast<Tone&>(c)=c.extra.front();c.extra.erase(c.extra.begin());}
        }
        for(const auto& n:visible)if(!removed.count(n.id))keep.push_back(n);
        for(auto n:e.after){
            if(n.start<0||n.start>=length()||n.pitch<0||n.pitch>127||n.velocity<1||n.velocity>127||
               n.length<1||n.length>maxTicks)return reject("Nuotti ei mahdu kuvioon.");
            int row=n.start/rowTicks;
            int first=location.count(n.id)?location.at(n.id).lane:0;
            int v=first;
            auto blocked=[](const Cell& c){return c.note==off||c.note==cut;};
            if(work[v][row].note!=empty){
                for(int k=0;k<voices;++k){
                    if(blocked(work[v][row])&&!blocked(work[k][row]))v=k;
                    if(k<grid.columns[track]&&work[k][row].note==empty){v=k;break;}
                }
            }
            auto& c=work[v][row];
            if(blocked(c))return reject("Kaikissa sarakkeissa on katkaisu. Siirrä katkaisu ensin.");
            Tone tone{n.pitch,(n.velocity+1)/2,n.start%rowTicks,n.length,n.velocity,n.instrument};
            if(c.note==empty)static_cast<Tone&>(c)=tone;
            else{
                if(c.extra.size()>=4096)return reject("Liikaa nuotteja samassa solussa.");
                c.extra.push_back(tone);
            }
            keep.push_back(n);
        }
        // Editing a later onset in the roll must not resize an untouched
        // tracker note. Materialise its gate only if its end would change.
        for(const auto& n:visible){
            if(removed.count(n.id))continue;
            auto [v,y,k]=location.at(n.id);
            auto& c=work[v][y];
            if(k||c.gate)continue;
            int end=length();
            for(int r=y+1;r<length()/rowTicks;++r){
                auto& next=work[v][r];
                if(next.note==empty)continue;
                int delay=next.delay;
                for(auto& x:next.extra)delay=std::min(delay,x.delay);
                end=r*rowTicks+delay;break;
            }
            if(end!=n.end())c.gate=n.length;
        }
        grid.remember();
        for(int v=0;v<voices;++v)lanes[track*voices+v]=std::move(work[v]);
        depth=std::min(128,depth+1);undone=0;
        grid.commit();read(keep);
        if(changed)changed();
    }
private:
    int depth=0,undone=0;
    ID last=0;
    roll::Notes visible;
    std::map<ID,Address> location;
    void reject(const char* msg){if(warning)warning(msg);}
    void step(bool redo){
        grid.undo(redo);depth+=redo?1:-1;undone+=redo?-1:1;
        grid.commit();read(visible);
        if(changed)changed();
    }
    void read(const roll::Notes& previous){
        std::multimap<std::array<int,4>,ID> ids;
        for(auto& n:previous)ids.emplace(std::array{n.start,n.pitch,n.velocity,n.instrument},n.id);
        visible.clear();location.clear();
        for(int v=0;v<voices;++v)
            visitLane(grid.song.data[track*voices+v],grid.loopLength(track),
                [&](const Tone& n,int row,int slot,int at,int ticks){
                    auto match=ids.find({at,n.note,n.velocity(),n.instrument});
                    ID id=match==ids.end()?nextId():match->second;
                    if(match!=ids.end())ids.erase(match);
                    location[id]={v,row,slot};
                    visible.push_back({id,at,n.gate?n.gate:ticks,n.note,n.velocity(),n.instrument});
                });
        std::sort(visible.begin(),visible.end(),[](auto& a,auto& b){
            return std::tie(a.start,a.pitch,a.id)<std::tie(b.start,b.pitch,b.id);
        });
    }
};
}
