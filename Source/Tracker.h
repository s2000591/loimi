// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <memory>
#include <deque>
#include <optional>
#include <string_view>
#include <vector>
#include "Meter.h"

namespace loimi::tracker {
constexpr int tracks=4, maxTracks=32, voices=4, lanes=tracks*voices, capacity=128;
constexpr int empty=-1, off=-2, cut=-3;
constexpr int ppq=960, rowTicks=ppq/4, maxTicks=capacity*rowTicks;
struct Tone {
    int note=empty,volume=48;
    int delay=0,gate=0,exactVelocity=0; // zero gate follows the next tracker entry
    int instrument=-1; // -1 follows the lane, -2 is a removed destination
    int velocity()const{return exactVelocity?exactVelocity:std::min(127,volume*2);}
    bool operator==(const Tone&)const=default;
};
struct Cell:Tone {
    std::vector<Tone> extra;
    Cell(int pitch=empty,int vol=48):Tone{pitch,vol}{}
    void setVolume(int v){volume=v;exactVelocity=0;}
    bool operator==(const Cell&)const=default;
};
using Lane=std::array<Cell,capacity>;
// A tracker note runs until the next entry. A roll note has an independent
// gate. OFF/CUT and a loop boundary close sounding voices in that column.
template<class Emit> void visitLane(const Lane& lane,int rows,Emit emit){
    int next=rows*rowTicks,stop=next;
    for(int y=rows-1;y>=0;--y){
        const auto& c=lane[y];
        if(c.note==empty)continue;
        if(c.note<0){next=stop=y*rowTicks;continue;}
        auto send=[&](const Tone& n,int slot){
            int at=y*rowTicks+n.delay;
            int ticks=n.gate?std::min(n.gate,stop-at):next-at;
            if(n.velocity()&&ticks>0)emit(n,y,slot,at,ticks);
        };
        send(c,0);
        int start=c.delay;
        for(int j=0;j<int(c.extra.size());++j){
            send(c.extra[j],j+1);
            start=std::min(start,c.extra[j].delay);
        }
        next=y*rowTicks+start;
    }
}
struct Point {
    int x=0,y=0;
    bool operator==(const Point&)const=default;
};
struct Box {
    int left,top,right,bottom;
    bool contains(Point p)const{return p.x>=left&&p.x<=right&&p.y>=top&&p.y<=bottom;}
};
struct Pattern {
    int length=64,bpm=120;
    std::vector<std::array<Cell,capacity>> data{lanes};
    bool operator==(const Pattern&)const=default;
    double seconds(int row)const{return row*15.0/bpm;}
    template<class Emit> void events(int track,Emit emit)const{
        for(int x=track*voices;x<(track+1)*voices;++x)
            visitLane(data[x],length,[&](const Tone& n,int row,int,int,int ticks){
                emit(n.note,row,(n.delay+ticks+rowTicks-1)/rowTicks,n.velocity());
            });
    }
};
struct LabelData {
    std::string name;
    int colour=0;
    bool drums=false;
    bool operator==(const LabelData&)const=default;
};
struct Phrase {
    std::string name;
    bool star=false;
    int loop=0; // 0 follows the section length
    std::array<Lane,voices> data{};
    bool operator==(const Phrase&)const=default;
};
constexpr int maxParts=64;
struct Placement {
    int start=-1,group=0,length=0,semitones=0; // -1 follows the order position, otherwise absolute rows
    bool muted=false;
};
constexpr int maxRow=capacity*maxParts-1;
struct Part {
    LabelData label;
    int length=64;
    Meter meter; // display only, never moves a note
    std::vector<Placement> places=std::vector<Placement>(tracks);
    std::vector<int> ids=std::vector<int>(tracks);
};
struct Event {
    int note,row,duration,velocity;
    int delay=0,ticks=0;
    int startTick()const{return row*rowTicks+delay;}
    bool operator==(const Event&)const=default;
};
struct State {
    std::vector<LabelData> labels=std::vector<LabelData>(tracks);
    Pattern song; // Working copy of the active section
    Point cursor;
    int part=0;
    std::vector<Part> order{Part{}};
    // Share unchanged phrases across undo snapshots. Every replacement is immutable.
    std::vector<std::vector<std::shared_ptr<const Phrase>>> bank{tracks};
    std::vector<int> columns=std::vector<int>(tracks,1);
    int needed(int t)const{
        for(int v=voices-1;v>0;--v){
            auto used=[](const Lane& l){return std::any_of(l.begin(),l.end(),[](auto& c){return c.note!=empty;});};
            if(used(song.data[t*voices+v]))return v+1;
            for(auto& p:bank[t])if(used(p->data[v]))return v+1;
        }
        return 1;
    }
    int adjacent(int x,int step)const{
        int t=x/voices;
        if(step<0&&x%voices==0)return t?x-voices+columns[t-1]-1:-1;
        if(step>0&&x%voices+1>=columns[t])return (t+1)*voices;
        return x+step;
    }
    int lastColumn()const{return width()-voices+columns.back()-1;}
    int count()const{return int(bank.size());}
    int width()const{return count()*voices;}
    State(){
        for(auto& row:bank)row.push_back(std::make_shared<const Phrase>());
    }
    int id(int t)const{return order[part].ids[t];}
    const Phrase& source(int t)const{return *bank[t][id(t)];}
    int loopLength(int t)const{
        int n=source(t).loop;
        return n>0?std::min(n,song.length):song.length;
    }
    int linked(int t)const{
        return int(std::count_if(order.begin(),order.end(),[&](const Part& p){return p.ids[t]==id(t);}));
    }
    void commit(){
        order[part].length=song.length;
        for(int t=0;t<count();t++){
            auto& ptr=bank[t][id(t)];
            auto start=song.data.begin()+voices*t;
            if(std::equal(ptr->data.begin(),ptr->data.end(),start))continue;
            auto next=std::make_shared<Phrase>();next->loop=ptr->loop;next->name=ptr->name;next->star=ptr->star;
            std::copy_n(start,voices,next->data.begin());
            ptr=next;
            columns[t]=std::max(columns[t],needed(t));
        }
    }
    void readPart(){
        song.length=order[part].length;
        for(int t=0;t<count();t++)
            for(int v=0;v<voices;v++)song.data[voices*t+v]=source(t).data[v];
        cursor.y=std::min(cursor.y,song.length-1);
        cursor.x=std::min(cursor.x,cursor.x/voices*voices+columns[cursor.x/voices]-1);
    }
    int offset(int index)const{
        int row=0;
        for(int k=0;k<index;k++)row+=order[k].length;
        return row;
    }
    int total()const{return offset(int(order.size()));}
    // First row of every bar. Each section starts a new bar, also after an uneven one.
    std::vector<int> bars(int until)const{
        std::vector<int> result;
        int at=0;
        for(auto& p:order){
            for(int r=0;r<p.length;r+=p.meter.bar())result.push_back(at+r);
            at+=p.length;
        }
        for(;at<until;at+=Meter{}.bar())result.push_back(at);
        return result;
    }
    double barCount(int a,int b)const{
        double n=0;
        for(int k=a;k<=b;++k)n+=double(order.at(k).length)/order[k].meter.bar();
        return n;
    }
    int sectionAt(int row)const{
        for(int k=0;k<int(order.size());++k)
            if((row-=order[k].length)<0)return k;
        return int(order.size())-1;
    }
    int startRow(int k,int t)const{
        int r=order[k].places[t].start;
        return r<0?offset(k):r;
    }
    int clipRows(int k,int t)const{
        auto& p=order[k];int length=p.places[t].length;
        return length?std::min(length,p.length):p.length;
    }
    int midiEnd()const{
        int end=total();
        for(auto& p:order)for(auto& a:p.places)
            if(a.start>=0)end=std::max(end,a.start+(a.length?std::min(a.length,p.length):p.length));
        return end;
    }
    int hit(int row,int t)const{
        // Pinned clips appear above the original section grid.
        for(int pinned=1;pinned>=0;--pinned)
            for(int k=int(order.size())-1;k>=0;--k){
                if((order[k].places[t].start>=0)!=bool(pinned))continue;
                int start=startRow(k,t);
                if(row>=start&&row<start+clipRows(k,t))return k;
            }
        return -1;
    }
    template<class Emit> void emitClip(int k,int t,int offsetRows,Emit emit)const{
        auto& section=order[k];
        if(section.places[t].muted)return;
        const auto& phrase=*bank[t][section.ids[t]];
        int size=phrase.loop?phrase.loop:section.length;
        int length=clipRows(k,t);
        for(int base=0;base<length;base+=size){
            const int rows=std::min(size,length-base);
            for(const auto& lane:phrase.data)
                visitLane(lane,rows,[&](const Tone& n,int row,int,int,int ticks){
                    int out=n.instrument==-1?t:n.instrument;
                    if(out<0||out>=count())return;
                    emit(out,Event{std::clamp(n.note+section.places[t].semitones,0,127),offsetRows+base+row,
                        (n.delay+ticks+rowTicks-1)/rowTicks,n.velocity(),n.delay,ticks});
                });
        }
    }
    std::vector<std::vector<Event>> timelines()const{
        std::vector<std::vector<Event>> result(count());
        bool reorder=false;
        for(int k=0;k<int(order.size());++k)for(int t=0;t<count();++t){
            if(order[k].places[t].muted)continue;
            reorder|=order[k].places[t].start>=0;
            emitClip(k,t,startRow(k,t),[&](int out,Event event){
                reorder|=out!=t;result[out].push_back(event);
            });
        }
        if(reorder)for(auto& line:result)std::stable_sort(line.begin(),line.end(),
            [](auto& a,auto& b){return a.startTick()<b.startTick();});
        return result;
    }
    std::vector<Event> timeline(int t)const{auto all=timelines();return std::move(all.at(t));}

};

struct Grid : State {
    int step=1,octave=4,mark=-1,volumeDigit=-1;
    bool volume=false;
    Cell last;
    std::optional<Point> anchor,frozenEnd;
    void clearBlock(){anchor.reset();frozenEnd.reset();}
    void startBlock(Point at){anchor=at;frozenEnd.reset();}
    std::vector<std::vector<Cell>> clipboard;
    // A snapshot shares immutable phrases. The active editor buffer is rebuilt
    // on restore, never retained as a second copy of every track in history.
    struct Snapshot {
        std::function<void(bool)> mediaEdge;
        decltype(State::labels) labels;
        decltype(State::order) order;
        decltype(State::bank) bank;
        decltype(State::columns) columns;
        Point cursor;
        int part,bpm;
        explicit Snapshot(const State& s):labels(s.labels),order(s.order),bank(s.bank),
            columns(s.columns),cursor(s.cursor),part(s.part),bpm(s.song.bpm){}
        void restore(State& s){
            s.labels=std::move(labels);s.order=std::move(order);s.bank=std::move(bank);
            s.columns=std::move(columns);s.part=part;s.song.bpm=bpm;s.cursor=cursor;
            s.readPart();
        }
    };
    std::deque<Snapshot> past,future;
    // Topology belongs to both the grid and the audio graph. A pattern
    // undo cannot safely recreate a removed plug-in instance.
    using ClipKey=std::pair<int,int>; // order index, track
    Placement& placement(ClipKey key){return order.at(key.first).places.at(key.second);}
    bool shiftClips(const std::vector<ClipKey>& keys,int delta){
        // Zero resets each placement, including mixed selections.
        std::vector<std::pair<ClipKey,int>> changes;
        for(auto key:keys){
            int old=placement(key).semitones;
            int value=delta?std::clamp(old+delta,-48,48):0;
            if(old!=value)changes.emplace_back(key,value);
        }
        if(changes.empty())return false;
        commit();remember();
        for(auto [key,value]:changes)placement(key).semitones=value;
        return true;
    }
    std::vector<ClipKey> members(ClipKey key){
        int id=placement(key).group;
        if(!id)return {key};
        std::vector<ClipKey> result;
        for(int k=0;k<int(order.size());++k)for(int t=0;t<count();++t)
            if(order[k].places[t].group==id)result.emplace_back(k,t);
        return result;
    }
    void cleanGroups(){
        std::array<int,maxParts*maxTracks+1> sizes{};
        for(auto& p:order)for(auto& a:p.places)++sizes[a.group];
        for(auto& p:order)for(auto& a:p.places)if(sizes[a.group]<2)a.group=0;
    }
    void groupClips(const std::vector<ClipKey>& keys){
        if(keys.size()<2)return;
        commit();remember();
        std::array<bool,maxParts*maxTracks+1> used{};
        for(auto& p:order)for(auto& a:p.places)used[a.group]=true;
        int id=1;while(id<int(used.size())&&used[id])++id;
        for(auto key:keys){
            auto& a=placement(key);a.start=startRow(key.first,key.second);a.group=id;
        }
        cleanGroups();
    }
    void ungroup(ClipKey key){
        if(!placement(key).group)return;
        commit();remember();for(auto member:members(key))placement(member).group=0;
    }
    int limitMove(ClipKey key,int delta){
        for(auto [k,t]:members(key)){
            int r=startRow(k,t);
            delta=std::clamp(delta,-r,maxRow-r);
        }
        return delta;
    }
    void slide(ClipKey key,int delta){
        delta=limitMove(key,delta);if(!delta)return;
        commit();remember();
        for(auto [k,t]:members(key))order[k].places[t].start=startRow(k,t)+delta;
    }
    void resetPosition(ClipKey key){
        commit();remember();
        for(auto member:members(key))placement(member).start=-1;
    }
    void assignInstrument(int target,int slot=-1){
        if(target< -1||target>=count())return;
        each([&](Cell& c){
            if(c.note<0)return;
            if(slot<=0)c.instrument=target;
            for(int i=0;i<int(c.extra.size());++i)if(slot<0||slot==i+1)c.extra[i].instrument=target;
        });
    }
    void resizeTracks(int remove=-1){
        if(remove<0 && count()>=maxTracks)return;
        if(remove>=0 && (count()==1||remove>=count()))return;
        commit();
        if(remove<0){
            labels.emplace_back();columns.push_back(1);
            bank.push_back({std::make_shared<const Phrase>()});
            for(auto& section:order){section.ids.push_back(0);section.places.push_back({});}
        }else{
            labels.erase(labels.begin()+remove);columns.erase(columns.begin()+remove);
            bank.erase(bank.begin()+remove);
            for(auto& section:order){
                section.ids.erase(section.ids.begin()+remove);
                section.places.erase(section.places.begin()+remove);
            }
            cleanGroups();
            auto remap=[&](Cell& c){
                auto fix=[&](Tone& n){
                    if(n.instrument==remove)n.instrument=-2;
                    else if(n.instrument>remove)--n.instrument;
                };
                fix(c);for(auto& n:c.extra)fix(n);
            };
            for(auto& b:bank)for(auto& ptr:b){
                auto p=std::make_shared<Phrase>(*ptr);
                for(auto& lane:p->data)for(auto& c:lane)remap(c);
                ptr=p;
            }
            for(auto& lane:clipboard)for(auto& c:lane)remap(c);
            remap(last);
            if(cursor.x/voices>remove)cursor.x-=voices;
        }
        song.data.resize(width());
        cursor.x=std::min(cursor.x,width()-1);
        past.clear();future.clear();resetSelection();
    }
    void resetSelection(){
        clearBlock();volumeDigit=-1;mark=-1;readPart();
    }
    void selectPart(int n){
        commit();
        part=std::clamp(n,0,int(order.size())-1);
        resetSelection();
    }
    bool insertPart(bool blank,bool independent=false){
        if(order.size()>=maxParts)return false;

        commit();remember();
        Part next=order[part];
        next.places.assign(count(),{});
        if(!blank)for(int t=0;t<count();++t){
            next.places[t].semitones=order[part].places[t].semitones;
            if(independent)next.places[t].length=order[part].places[t].length;
            if(independent){
                auto src=bank[t][id(t)];
                next.ids[t]=int(bank[t].size());
                bank[t].push_back(src);
            }
        }
        if(blank)for(int t=0;t<count();t++){
            next.ids[t]=int(bank[t].size());
            bank[t].push_back(std::make_shared<const Phrase>());
        }
        order.insert(order.begin()+part+1,next);
        ++part;cursor.y=0;resetSelection();
        return true;
    }
    // Source part per output span. -1 inserts silence.
    struct Plan {
        std::vector<int> source;
        int target=0,amount=1,action=0;
        bool duplicate(int n)const{return (action==1||action==5)&&n>=target&&n<target+amount;}
    };
    Plan plan(int a,int b,int action)const{
        Plan p;
        int n=int(order.size());
        if(a<0||b<a||b>=n)return p;
        for(int i=0;i<n;++i)p.source.push_back(i);
        p.amount=b-a+1;p.target=a;p.action=action;
        auto& v=p.source;
        if(action==1||action==5||action==0){
            p.target=b+1;
            if(action==0)p.amount=1;
            if(n+p.amount>maxParts)return {};
            for(int i=0;i<p.amount;++i)v.insert(v.begin()+p.target+i,action==0?-1:a+i);
        }else if(action==2){
            v.erase(v.begin()+a,v.begin()+b+1);
            p.target=std::min(a,int(v.size())-1);p.amount=1;
        }else if(action==3&&a>0){
            std::rotate(v.begin()+a-1,v.begin()+a,v.begin()+b+1);--p.target;
        }else if(action==4&&b+1<n){
            std::rotate(v.begin()+a,v.begin()+b+1,v.begin()+b+2);++p.target;
        }else return {};
        return p;
    }
    void applyPlan(const Plan& p){
        if(p.source.empty())return;
        commit();remember();
        std::vector<Part> result;
        int at=0;
        for(int i=0;i<int(p.source.size());++i){
            int src=p.source[i];
            auto next=order[src<0?part:src];
            if(src<0){next.label={};next.places.assign(count(),{});}
            for(int t=0;t<count();++t){
                auto& place=next.places[t];
                if(place.start>=0)place.start=std::clamp(place.start+at-offset(src),0,maxRow);
                if(p.duplicate(i))place.group=0;
                if(src<0||(p.duplicate(i)&&p.action==1)){
                    auto data=src<0?std::make_shared<const Phrase>():bank[t][next.ids[t]];
                    next.ids[t]=int(bank[t].size());bank[t].push_back(data);
                }
            }
            at+=next.length;result.push_back(std::move(next));
        }
        order=std::move(result);part=p.target;cursor.y=0;browseTrack=-1;cleanGroups();resetSelection();
    }
    void removePart(){
        if(order.size()==1)return;
        commit();remember();
        order.erase(order.begin()+part);cleanGroups();
        part=std::min(part,int(order.size())-1);
        resetSelection();
    }
    void movePart(int d){
        if(part+d<0||part+d>=int(order.size()))return;
        commit();remember();
        std::swap(order[part],order[part+d]);part+=d;
        resetSelection();
    }
    // Browse through the originals without allocating a new slot for each keystroke.
    int browseTrack=-1,browseId=-1,browseSource=-1;
    bool browsing(int t)const{
        return t==browseTrack&&id(t)==browseId&&linked(t)==1&&browseSource>=0
            &&browseSource<browseId&&browseId+1==int(bank[t].size())
            &&bank[t][browseId]==bank[t][browseSource];
    }
    int adjacentPhrase(int t,int direction){
        commit();
        bool reuse=browsing(t);
        int size=int(bank[t].size())-int(reuse);
        return ((reuse?browseSource:id(t))+size+direction)%size;
    }
    bool copyPhrase(int t,int n){
        if(n<0||n>=int(bank[t].size())||n==id(t))return true;
        commit();
        const bool reuse=browsing(t);

        remember();
        auto src=bank[t][n];
        if(reuse)bank[t][id(t)]=src;
        else{
            order[part].ids[t]=int(bank[t].size());
            bank[t].push_back(src);
        }
        browseTrack=t;browseId=id(t);browseSource=n;
        resetSelection();return true;
    }
    void choose(int t,int n){
        if(n<0||n>=int(bank[t].size())||n==id(t))return;
        commit();remember();order[part].ids[t]=n;resetSelection();
    }
    bool fork(int t,bool blank){

        commit();remember();
        auto src=bank[t][id(t)];
        bank[t].push_back(blank?std::make_shared<const Phrase>():src);
        order[part].ids[t]=int(bank[t].size())-1;resetSelection();
        return true;
    }
    // Flatten only this placement, keeping explicit loop-boundary note offs.
    bool expandLoop(int t){
        int period=loopLength(t);
        if(period>=song.length)return false;
        commit();
        auto next=std::make_shared<Phrase>();
        for(int v=0;v<voices;++v){
            auto& lane=source(t).data[v];
            for(int base=0;base<song.length;base+=period){
                int rows=std::min(period,song.length-base);
                std::copy_n(lane.begin(),rows,next->data[v].begin()+base);
                visitLane(lane,rows,[&](const Tone&,int y,int slot,int,int ticks){
                    auto& c=next->data[v][base+y];
                    (slot?c.extra[slot-1]:static_cast<Tone&>(c)).gate=ticks;
                });
            }
        }
        remember();order[part].ids[t]=int(bank[t].size());bank[t].push_back(next);
        resetSelection();return true;
    }
    bool detachPart(){
        commit();
        std::vector<int> shared;
        for(int t=0;t<count();++t)if(linked(t)>1){
    
            shared.push_back(t);
        }
        if(shared.empty())return false;
        remember();
        for(int t:shared){
            auto original=bank[t][id(t)];
            order[part].ids[t]=int(bank[t].size());
            bank[t].push_back(original);
        }
        resetSelection();return true;
    }
    void cycle(int t,int n){
        commit();remember();
        auto p=source(t);p.loop=std::clamp(n,0,capacity);
        bank[t][id(t)]=std::make_shared<const Phrase>(p);
        resetSelection();
    }
    Box box()const{
        auto a=anchor.value_or(cursor),b=frozenEnd.value_or(cursor);
        return {std::min(b.x,a.x),std::min(b.y,a.y),
                std::max(b.x,a.x),std::max(b.y,a.y)};
    }
    void move(int x,int y,bool extend=false){
        if(extend){
            if(!anchor||frozenEnd)startBlock(cursor);
        }else if(anchor&&!frozenEnd)frozenEnd=cursor;
        cursor={std::clamp(x,0,width()-1),std::clamp(y,0,song.length-1)};
        volumeDigit=-1;
    }
    void advance(){
        if(step==0)move(adjacent(cursor.x,1)%width(),cursor.y);
        else move(cursor.x,(cursor.y+step)%loopLength(cursor.x/voices));
    }
    void selectAll(){startBlock({});cursor={lastColumn(),song.length-1};}
    void selectColumn(){
        auto r=box();
        if(anchor && r.top==0 && r.bottom==song.length-1)selectAll();
        else{startBlock({cursor.x,0});cursor.y=song.length-1;}
    }
    void chunk(){
        // One beat, then one beat more with every repeat.
        const auto& meter=order[part].meter;
        const auto beat=meter.place(anchor?box().bottom+1:cursor.y);
        const int start=anchor?box().top:beat.start,end=beat.start+beat.length-1;
        startBlock({cursor.x,start});cursor.y=std::min(end,song.length-1);
    }
    void remember(){
        commit();
        past.emplace_back(*this);
        if(past.size()>128)past.pop_front();
        future.clear();
    }
    void undo(bool redo=false){
        auto& src=redo?future:past; auto& dst=redo?past:future;
        if(src.empty())return;
        commit();
        dst.emplace_back(*this);
        auto& edge=src.back().mediaEdge;
        try{if(edge)edge(redo);}
        catch(...){dst.pop_back();throw;}
        dst.back().mediaEdge=std::move(edge);
        src.back().restore(*this);src.pop_back();
        clearBlock();volumeDigit=-1;
        if(mark>=song.length)mark=-1;
    }
    // osa.tahtilaji: sections a..b, one undo step.
    bool setMeter(int a,int b,const Meter& next){
        if(a<0||b<a||b>=int(order.size()))return false;
        if(std::all_of(order.begin()+a,order.begin()+b+1,[&](auto& p){return p.meter==next;}))return false;
        commit();remember();
        for(int k=a;k<=b;++k)order[k].meter=next;
        return true;
    }
    void length(int n){
        clearBlock();remember();song.length=std::clamp(n,1,capacity);
        move(cursor.x,cursor.y);if(mark>=song.length)mark=-1;
    }
    void put(Cell c){
        remember();last=c;
        song.data[cursor.x][cursor.y%loopLength(cursor.x/voices)]=c;advance();
    }
    void digit(int v){
        auto& c=song.data[cursor.x][cursor.y%loopLength(cursor.x/voices)];
        if(c.note<0)return;
        if(volumeDigit<0){volumeDigit=v;return;}
        remember();c.setVolume(std::min(64,10*volumeDigit+v));advance();
    }
    template<class Fn> void each(Fn fn){
        auto r=box();remember();
        for(int x=r.left;x<=r.right;x++)for(int y=r.top;y<=r.bottom && y<r.top+loopLength(x/voices);y++)fn(song.data[x][y%loopLength(x/voices)]);
    }
    // Field edits ignore retained blocks and never shift surrounding notes.
    bool clearFieldAt(int row){
        auto& cell=song.data[cursor.x][row%loopLength(cursor.x/voices)];
        if(volume ? (cell.volume==48 && !cell.exactVelocity) : cell==Cell{})return false;
        remember();
        if(volume)cell.setVolume(48);
        else cell={};
        return true;
    }
    void eraseField(){
        clearFieldAt(cursor.y);
        advance();
    }
    bool erasePreviousField(){
        if(cursor.y==0)return false;
        const int row=cursor.y-1;
        const bool erased=clearFieldAt(row);
        move(cursor.x,row);
        return erased;
    }
    void erase(){
        bool single=!anchor;
        each([&](Cell& c){if(volume&&single)c.setVolume(48);else c={};});
        if(single)advance();
    }
    void transpose(int amount){
        each([=](Cell& c){
            auto shiftPitch=[&](Tone& t){if(t.note>=0)t.note=std::clamp(t.note+amount,0,127);};
            shiftPitch(c);for(auto& n:c.extra)shiftPitch(n);
        });
    }
    void copy(bool remove=false){
        auto r=box();clipboard.clear();
        for(int x=r.left;x<=r.right;x=adjacent(x,1)){
            auto& lane=song.data[x];
            clipboard.emplace_back();
            for(int y=r.top;y<=r.bottom;y++)clipboard.back().push_back(lane[y%loopLength(x/voices)]);
        }
        if(remove)each([](Cell& c){c={};});
    }
    void paste(bool mix=false){
        if(clipboard.empty())return;
        remember();
        if(frozenEnd)clearBlock();
        const auto r=box();
        for(int x=0,col=r.left;x<int(clipboard.size())&&col<width();x++,col=adjacent(col,1))
            for(int y=0;y<int(clipboard[x].size())&&r.top+y<song.length&&y<loopLength(col/voices);y++){
                auto& dest=song.data[col][(r.top+y)%loopLength(col/voices)];
                if(!mix||dest.note==empty)dest=clipboard[x][y];
            }
        clearBlock();move(r.left,r.top);
    }
    void shift(bool insert,bool all){
        remember();
        for(int x=0;x<width();++x)if(all||x==cursor.x){
            const int limit=loopLength(x/voices),at=cursor.y%limit;
            auto& lane=song.data[x];
            if(insert){
                for(int y=limit-1;y>at;y--)lane[y]=lane[y-1];
                lane[at]={};
            }else{
                for(int y=at;y<limit-1;y++)lane[y]=lane[y+1];
                lane[limit-1]={};
            }
        }
    }
    int pitch(char key)const{
        constexpr std::string_view lower="ZSXDCVGBHNJM",upper="Q2W3ER5T6Y7UI9O0P";
        auto n=lower.find(key);
        if(n==lower.npos){
            n=upper.find(key);
            if(n==upper.npos)return empty;
            n+=12;
        }
        return octave*12+int(n);
    }
};
}
