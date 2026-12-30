// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
namespace loimi::tracker {
struct PlaybackOptions {
    enum Mode { pattern, markLoop, markOnce, wholeSong, modes };
    int mode=pattern, input=-1;
    bool writeDuringPlay=false;
    struct Request {int row; bool repeat,whole;};
    Request request(int mark,int length)const{
        int at=std::clamp(mark,0,std::max(0,length-1));
        switch(mode){
            case markLoop:return {at,true,false};
            case markOnce:return {at,false,false};
            case wholeSong:return {0,false,true};
            default:return {0,true,false};
        }
    }
    bool locked(bool playing)const{return playing&&!writeDuringPlay;}
    int destination(int active)const{return input<0?active:input;}
    void removed(int track){
        if(input==track)input=-1;
        else if(input>track)--input;
    }
    void assign(Cell& c)const{
        if(c.note>=0){
            c.instrument=input;
            for(auto& tone:c.extra)tone.instrument=input;
        }
    }
};
}
