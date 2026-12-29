// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <deque>
#include <optional>
#include <string_view>
#include <vector>

namespace loimi::tracker {
constexpr int tracks=4, voices=2, lanes=tracks*voices, capacity=128;
constexpr int empty=-1, off=-2, cut=-3;
struct Cell {
    int note=empty, volume=48;
    bool operator==(const Cell&)const=default;
};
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
    std::array<std::array<Cell,capacity>,lanes> data{};
    bool operator==(const Pattern&)const=default;
    double seconds(int row)const{return row*15.0/bpm;}
    template<class Emit> void events(int track,Emit emit)const{
        for(int x=track*voices;x<(track+1)*voices;++x){
            int end=length;
            for(int y=length-1;y>=0;--y){
                const auto c=data[x][y];
                if(c.note==empty)continue;
                if(c.note>=0 && c.volume>0)
                    emit(c.note,y,end-y,std::min(127,c.volume*2));
                end=y;
            }
        }
    }
};
struct State {Pattern song;Point cursor;};
struct Grid : State {
    int step=1,octave=4,mark=-1,volumeDigit=-1;
    bool volume=false;
    Cell last;
    std::optional<Point> anchor;
    std::vector<std::vector<Cell>> clipboard;
    std::deque<State> past,future;
    Box box()const{
        auto a=anchor.value_or(cursor);
        return {std::min(cursor.x,a.x),std::min(cursor.y,a.y),
                std::max(cursor.x,a.x),std::max(cursor.y,a.y)};
    }
    void move(int x,int y,bool extend=false){
        if(!extend)anchor.reset();
        else if(!anchor)anchor=cursor;
        cursor={std::clamp(x,0,lanes-1),std::clamp(y,0,song.length-1)};
        volumeDigit=-1;
    }
    void advance(){
        if(step==0)move((cursor.x+1)%lanes,cursor.y);
        else move(cursor.x,(cursor.y+step)%song.length);
    }
    void selectAll(){anchor=Point{};cursor={lanes-1,song.length-1};}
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
        song.data[cursor.x][cursor.y]=c;advance();
    }
    void digit(int v){
        auto& c=song.data[cursor.x][cursor.y];
        if(c.note<0)return;
        if(volumeDigit<0){volumeDigit=v;return;}
        remember();c.volume=std::min(64,10*volumeDigit+v);advance();
    }
    template<class Fn> void each(Fn fn){
        auto r=box();remember();
        for(int x=r.left;x<=r.right;x++)for(int y=r.top;y<=r.bottom;y++)fn(song.data[x][y]);
    }
    void erase(){
        bool single=!anchor;
        each([&](Cell& c){if(volume&&single)c.volume=48;else c={};});
        if(single)advance();
    }
    void transpose(int amount){
        each([=](Cell& c){if(c.note>=0)c.note=std::clamp(c.note+amount,0,119);});
    }
    void copy(bool remove=false){
        auto r=box();clipboard.clear();
        for(int x=r.left;x<=r.right;++x){
            auto& lane=song.data[x];
            clipboard.emplace_back(lane.begin()+r.top,lane.begin()+r.bottom+1);
        }
        if(remove)each([](Cell& c){c={};});
    }
    void paste(bool mix=false){
        if(clipboard.empty())return;
        remember();
        const auto r=box();
        for(int x=0;x<int(clipboard.size())&&r.left+x<lanes;x++)
            for(int y=0;y<int(clipboard[x].size())&&r.top+y<song.length;y++){
                auto& dest=song.data[r.left+x][r.top+y];
                if(!mix||dest.note==empty)dest=clipboard[x][y];
            }
        move(r.left,r.top);
    }
    void shift(bool insert,bool all){
        remember();
        for(int x=0;x<lanes;++x)if(all||x==cursor.x){
            auto& lane=song.data[x];
            if(insert){
                for(int y=song.length-1;y>cursor.y;y--)lane[y]=lane[y-1];
                lane[cursor.y]={};
            }else{
                for(int y=cursor.y;y<song.length-1;y++)lane[y]=lane[y+1];
                lane[song.length-1]={};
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
