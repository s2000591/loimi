// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
#include <cmath>

namespace loimi::tracker {
struct Knot {
    int tick=0;
    float level=0;
    bool operator==(const Knot&)const=default;
};
struct Envelope {
    std::vector<Knot> points;
    bool bypass=false;
    bool operator==(const Envelope&)const=default;
    static double seconds(int tick,int bpm){return (60.*tick)/(ppq*bpm);}
    static int tickAt(double seconds,int bpm){return int(std::llround(seconds*bpm*ppq/60.));}
    static int snap(double tick,int step,int start,int end){
        return std::clamp(start+int(std::round((tick-start)/step))*step,start,end);
    }
    int put(Knot k){
        k.tick=std::max(0,k.tick);k.level=std::clamp(k.level,0.f,1.f);
        auto p=std::lower_bound(points.begin(),points.end(),k.tick,[](auto x,int t){return x.tick<t;});
        if(p!=points.end()&&p->tick==k.tick)*p=k;
        else p=points.insert(p,k);
        return int(p-points.begin());
    }
    float at(int tick,float fallback=0)const{
        if(points.empty())return fallback;
        auto p=std::lower_bound(points.begin(),points.end(),tick,[](auto x,int t){return x.tick<t;});
        if(p==points.end())return points.back().level;
        if(p==points.begin())return p->level;
        auto a=*(p-1);
        return a.level+(p->level-a.level)*float(tick-a.tick)/(p->tick-a.tick);
    }
};
struct EnvelopeHistory {
    Envelope current;
    std::deque<Envelope> past,future;
    bool commit(Envelope next){
        if(next==current)return false;
        if(past.size()>=128)past.pop_front();
        past.push_back(std::move(current));future.clear();current=std::move(next);return true;
    }
    bool undo(bool redo=false){
        auto& from=redo?future:past;auto& to=redo?past:future;
        if(from.empty())return false;
        to.push_back(std::move(current));current=std::move(from.back());from.pop_back();return true;
    }
};
}
