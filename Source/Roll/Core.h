// SPDX-License-Identifier: GPL-3.0-or-later
// Notes and note operations. No JUCE, no pixels.
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include "../Meter.h"

namespace loimi::roll {
constexpr int beat=960;             // pulses in a quarter note
constexpr int trackerRow=beat/4;    // only for showing the tracker position

struct Note {
    std::uint64_t id=0;             // stays the same through every edit
    int start=0,length=trackerRow;  // pulses
    int pitch=60,velocity=100;      // row in the scale, 1..127
    int instrument=-1;
    int end()const{return start+length;}
    bool operator==(const Note&)const=default;
};
using Notes=std::vector<Note>;

// Calculate each drag from the original values, including after hitting a limit.
inline Notes adjustVelocity(Notes notes,int delta){
    for(auto& n:notes)n.velocity=std::clamp(n.velocity+delta,1,127);
    return notes;
}

struct VelocityMode {
    bool locked=false,held=false,used=false;
    double pressed=0;
    bool active()const{return locked||held;}
    void press(double ms){
        if(held)return; // keyboard repeat
        held=true;used=false;pressed=ms;
    }
    void release(double ms){
        if(held&&!used&&ms-pressed<250.)locked=!locked;
        held=false;
    }
};

// One finished, undoable change. "before" leaves the document and "after" enters it.
struct Edit {
    std::string name;
    Notes before,after;
    bool empty()const{return before==after;}
    Edit inverse()const{return {name,after,before};}
};

// The view sees the data only through this. Loimi can later put its own song model behind it.
struct Document {
    virtual ~Document()=default;
    virtual const Notes& notes()const=0;
    virtual int length()const=0;    // pattern length in pulses
    virtual Meter meter()const{return {};}
    virtual std::uint64_t nextId()=0;
    virtual void apply(const Edit&)=0;
    virtual bool canUndo()const=0;
    virtual bool canRedo()const=0;
    virtual void undo()=0;
    virtual void redo()=0;
};

struct MemoryDocument final:Document {
    Notes data;
    int size=16*beat;
    std::uint64_t last=0;
    std::vector<Edit> past,future;

    void add(int start,int length,int pitch,int velocity=100){
        data.push_back({nextId(),start,length,pitch,velocity});sort();
    }
    const Notes& notes()const override{return data;}
    int length()const override{return size;}
    std::uint64_t nextId()override{return ++last;}
    void apply(const Edit& e)override{
        if(e.empty())return;
        replace(e);past.push_back(e);future.clear();
    }
    bool canUndo()const override{return !past.empty();}
    bool canRedo()const override{return !future.empty();}
    void undo()override{step(past,future,true);}
    void redo()override{step(future,past,false);}
private:
    void step(std::vector<Edit>& from,std::vector<Edit>& to,bool back){
        if(from.empty())return;
        auto e=from.back();from.pop_back();
        replace(back?e.inverse():e);to.push_back(std::move(e));
    }
    void replace(const Edit& e){
        std::erase_if(data,[&](const Note& n){
            return std::any_of(e.before.begin(),e.before.end(),[&](const Note& b){return b.id==n.id;});
        });
        data.insert(data.end(),e.after.begin(),e.after.end());sort();
    }
    void sort(){
        std::sort(data.begin(),data.end(),[](const Note& a,const Note& b){
            return a.start!=b.start?a.start<b.start:a.pitch!=b.pitch?a.pitch<b.pitch:a.id<b.id;
        });
    }
};

// Grid 1 means free timing.
inline int floorTo(int t,int grid){return t>=0?t/grid*grid:-((-t+grid-1)/grid*grid);}
inline int roundTo(int t,int grid){return floorTo(t+grid/2,grid);}

// Moves the whole group by the same amount, so its inner timing never changes.
inline Notes moveNotes(Notes notes,int dt,int dp,int patternLength,int rows){
    if(notes.empty())return notes;
    int first=notes[0].start,last=first,low=notes[0].pitch,high=low;
    for(auto& n:notes){
        first=std::min(first,n.start);last=std::max(last,n.start);
        low=std::min(low,n.pitch);high=std::max(high,n.pitch);
    }
    dt=std::max(-first,std::min(dt,std::max(0,patternLength-1-last)));
    dp=std::max(-low,std::min(dp,rows-1-high));
    for(auto& n:notes){n.start+=dt;n.pitch+=dp;}
    return notes;
}
inline Notes resizeNotes(Notes notes,int dt,bool leftEdge,int minimum){
    for(auto& n:notes){
        const int end=n.end(),shortest=std::max(1,std::min(minimum,n.length));
        if(leftEdge){n.start=std::clamp(n.start+dt,0,end-shortest);n.length=end-n.start;}
        else n.length=std::max(shortest,n.length+dt);
    }
    return notes;
}
// "Duplicate" puts the copy after the original, at the next full beat distance.
inline int duplicateDistance(const Notes& notes){
    if(notes.empty())return 0;
    int first=notes[0].start,end=notes[0].end();
    for(auto& n:notes){first=std::min(first,n.start);end=std::max(end,n.end());}
    return (end-first+beat-1)/beat*beat;
}

// Row names and colours. Another tuning is another set of these: for example 19 names per octave.
struct Scale {
    std::vector<std::string> names{"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
    std::vector<bool> dark{false,true,false,true,false,false,true,false,true,false,true,false};
    int rows=128;
    int size()const{return int(names.size());}
    std::string name(int row)const{return names[std::size_t(row%size())]+std::to_string(row/size());}
    bool isDark(int row)const{return dark[std::size_t(row%size())];}
    bool isRoot(int row)const{return row%size()==0;}
};
}
