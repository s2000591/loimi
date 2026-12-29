// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "RollDocument.h"
#include <cmath>

namespace loimi::tracker {
// One pass over the selected source loop. Time is relative to the record
// boundary, so messages during an optional listening pass have negative ticks.
struct MidiTake {
    int length;
    explicit MidiTake(int ticks):length(ticks){}
    static int tick(double time,double start,int bpm){
        return int(std::llround((time-start)*(bpm*ppq/60.)));
    }
    void input(int at,int status,int key,int value){
        if(at<0||at>=length||key<0||key>127||value<0||value>127)return;
        auto& ch=channels[status&15];
        const int kind=status&240;
        if(kind==0x90&&value){
            auto& held=ch.keys[key];
            if(held.velocity)close(held,key,at);
            held={at,value,false};
            ++started;
        }else if(kind==0x80||kind==0x90){
            auto& held=ch.keys[key];
            if(ch.pedal)held.released=true;
            else close(held,key,at);
        }else if(kind==0xb0){
            if(key==64||key==121){
                ch.pedal=key==64&&value>=64;
                if(!ch.pedal)for(int n=0;n<128;++n)
                    if(ch.keys[n].released)close(ch.keys[n],n,at);
            }else if(key==120||key==123){
                for(int n=0;n<128;++n)close(ch.keys[n],n,at);
                ch.pedal=false;
            }
        }
    }
    void finish(int at){
        for(auto& ch:channels)for(int n=0;n<128;n++)
            close(ch.keys[n],n,std::clamp(at,0,length));
        std::stable_sort(notes.begin(),notes.end(),[](auto& a,auto& b){
            return std::tie(a.start,a.pitch)<std::tie(b.start,b.pitch);
        });
    }
    bool insert(Grid& grid,int track,std::string& error)const{
        if(notes.empty())return false;
        RollDocument doc(grid,track);
        auto add=notes;
        for(auto& n:add)n.id=doc.nextId();
        error.clear();
        doc.warning=[&](const char* msg){error=msg;};
        doc.apply({"MIDI",{},std::move(add)});
        return error.empty();
    }
    roll::Notes notes;
    int started=0;
private:
    struct Held {int start=0,velocity=0;bool released=false;};
    struct Channel {std::array<Held,128> keys{};bool pedal=false;};
    std::array<Channel,16> channels{};
    void close(Held& key,int pitch,int at){
        if(key.velocity)notes.push_back({0,key.start,std::max(1,at-key.start),pitch,key.velocity});
        key={};
    }
};
}
