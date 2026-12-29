// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <memory>
#include <deque>
#include <optional>
#include <string_view>
#include <vector>

namespace loimi::tracker {
constexpr int tracks=4, maxTracks=32, voices=4, lanes=tracks*voices, capacity=128;
constexpr int empty=-1, off=-2, cut=-3;
constexpr int ppq=960, rowTicks=ppq/4, maxTicks=capacity*rowTicks;
struct Tone {
    int note=empty,volume=48;
    int delay=0,gate=0,exactVelocity=0; // zero gate follows the next tracker entry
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
struct Phrase {
    int loop=0; // 0 follows the section length
    std::array<Lane,voices> data{};
    bool operator==(const Phrase&)const=default;
};
constexpr int maxParts=64;
struct Part {
    int length=64;
    std::vector<int> ids=std::vector<int>(tracks);
};
struct Event {
    int note,row,duration,velocity;
    int delay=0,ticks=0;
    int startTick()const{return row*rowTicks+delay;}
    bool operator==(const Event&)const=default;
};
struct State {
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
            auto next=std::make_shared<Phrase>();next->loop=ptr->loop;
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
    int sectionAt(int row)const{
        for(int k=0;k<int(order.size());++k)
            if((row-=order[k].length)<0)return k;
        return int(order.size())-1;
    }
    std::vector<Event> timeline(int t)const{
        std::vector<Event> result;
        int offsetRows=0;
        for(const auto& section:order){
            const auto& phrase=*bank[t][section.ids[t]];
            int size=phrase.loop?phrase.loop:section.length;
            for(int base=0;base<section.length;base+=size){
                const int count=std::min(size,section.length-base);
                for(const auto& lane:phrase.data)
                    visitLane(lane,count,[&](const Tone& n,int row,int,int,int ticks){
                        result.push_back({n.note,offsetRows+base+row,(n.delay+ticks+rowTicks-1)/rowTicks,
                                          n.velocity(),n.delay,ticks});
                    });
            }
            offsetRows+=section.length;
        }
        return result;
    }
};

struct Grid : State {
    int step=1,octave=4,mark=-1,volumeDigit=-1;
    bool volume=false;
    Cell last;
    std::optional<Point> anchor;
    std::vector<std::vector<Cell>> clipboard;
    std::deque<State> past,future;
    // Topology belongs to both the grid and the audio graph. A pattern
    // undo cannot safely recreate a removed plug-in instance.
    void resizeTracks(int remove=-1){
        if(remove<0 && count()>=maxTracks)return;
        if(remove>=0 && (count()==1||remove>=count()))return;
        commit();
        if(remove<0){
            columns.push_back(1);
            bank.push_back({std::make_shared<const Phrase>()});
            for(auto& section:order)section.ids.push_back(0);
        }else{
            columns.erase(columns.begin()+remove);
            bank.erase(bank.begin()+remove);
            for(auto& section:order)section.ids.erase(section.ids.begin()+remove);
            if(cursor.x/voices>remove)cursor.x-=voices;
        }
        song.data.resize(width());
        cursor.x=std::min(cursor.x,width()-1);
        past.clear();future.clear();resetSelection();
    }
    void resetSelection(){
        anchor.reset();volumeDigit=-1;mark=-1;readPart();
    }
    void selectPart(int n){
        commit();
        part=std::clamp(n,0,int(order.size())-1);
        resetSelection();
    }
    bool insertPart(bool blank){
        if(order.size()>=maxParts)return false;
        if(blank)for(auto& b:bank)if(b.size()>=maxParts)return false;
        commit();remember();
        Part next=order[part];
        if(blank)for(int t=0;t<count();t++){
            next.ids[t]=int(bank[t].size());
            bank[t].push_back(std::make_shared<const Phrase>());
        }
        order.insert(order.begin()+part+1,next);
        ++part;cursor.y=0;resetSelection();
        return true;
    }
    void removePart(){
        if(order.size()==1)return;
        commit();remember();
        order.erase(order.begin()+part);
        part=std::min(part,int(order.size())-1);
        resetSelection();
    }
    void movePart(int d){
        if(part+d<0||part+d>=int(order.size()))return;
        commit();remember();
        std::swap(order[part],order[part+d]);part+=d;
        resetSelection();
    }
    void choose(int t,int n){
        if(n<0||n>=int(bank[t].size())||n==id(t))return;
        commit();remember();order[part].ids[t]=n;resetSelection();
    }
    bool fork(int t,bool blank){
        if(bank[t].size()>=maxParts)return false;
        commit();remember();
        auto src=bank[t][id(t)];
        bank[t].push_back(blank?std::make_shared<const Phrase>():src);
        order[part].ids[t]=int(bank[t].size())-1;resetSelection();
        return true;
    }
    // Flatten only this placement, keeping explicit loop-boundary note offs.
    bool expandLoop(int t){
        int period=loopLength(t);
        if(period>=song.length||bank[t].size()>=maxParts)return false;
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
            if(bank[t].size()>=maxParts)return false;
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
        auto a=anchor.value_or(cursor);
        return {std::min(cursor.x,a.x),std::min(cursor.y,a.y),
                std::max(cursor.x,a.x),std::max(cursor.y,a.y)};
    }
    void move(int x,int y,bool extend=false){
        if(!extend)anchor.reset();
        else if(!anchor)anchor=cursor;
        cursor={std::clamp(x,0,width()-1),std::clamp(y,0,song.length-1)};
        volumeDigit=-1;
    }
    void advance(){
        if(step==0)move(adjacent(cursor.x,1)%width(),cursor.y);
        else move(cursor.x,(cursor.y+step)%loopLength(cursor.x/voices));
    }
    void selectAll(){anchor=Point{};cursor={lastColumn(),song.length-1};}
    void selectColumn(){
        auto r=box();
        if(anchor && r.top==0 && r.bottom==song.length-1)selectAll();
        else{anchor=Point{cursor.x,0};cursor.y=song.length-1;}
    }
    void chunk(){
        int start=cursor.y/4*4;
        if(anchor)start=box().top;
        int end=anchor?box().bottom+4:start+3;
        anchor=Point{cursor.x,start};cursor.y=std::min(end,song.length-1);
    }
    void remember(){
        if(past.size()>=128)past.pop_front();
        past.push_back(*this);
        future.clear();
    }
    void undo(bool redo=false){
        auto& src=redo?future:past; auto& dst=redo?past:future;
        if(src.empty())return;
        dst.push_back(*this);
        static_cast<State&>(*this)=src.back();src.pop_back();
        anchor.reset();volumeDigit=-1;
        if(mark>=song.length)mark=-1;
    }
    void length(int n){
        remember();song.length=std::clamp(n,1,capacity);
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
        const auto r=box();
        for(int x=0,col=r.left;x<int(clipboard.size())&&col<width();x++,col=adjacent(col,1))
            for(int y=0;y<int(clipboard[x].size())&&r.top+y<song.length&&y<loopLength(col/voices);y++){
                auto& dest=song.data[col][(r.top+y)%loopLength(col/voices)];
                if(!mix||dest.note==empty)dest=clipboard[x][y];
            }
        move(r.left,r.top);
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
