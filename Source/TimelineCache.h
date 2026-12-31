// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
namespace loimi::tracker {
// Session calls this after commit. Phrase identity is stable until a note changes.
// Cache in order/track traversal order so ties on routed notes remain deterministic.
struct TimelineCache {
    struct Key {
        std::shared_ptr<const Phrase> phrase;
        int start,rows,section,shift;
        bool muted;
        bool operator==(const Key&)const=default;
    };
    struct Slot {Key key{};std::vector<std::pair<int,Event>> events;};
    std::vector<Slot> slotsByPosition;
    int tracksCached=0,rebuilt=0;
    std::vector<std::vector<Event>> build(const State& s){
        int n=s.count();
        if(n!=tracksCached){slotsByPosition.clear();tracksCached=n;}
        slotsByPosition.resize(s.order.size()*n);
        std::vector<std::vector<Event>> result(n);
        int row=0;rebuilt=0;
        bool sort=false;
        for(int k=0;k<int(s.order.size());++k){
            const auto& part=s.order[k];
            for(int t=0;t<n;++t){
                const auto& p=part.places[t];
                auto& slot=slotsByPosition[k*n+t];
                Key key{s.bank[t][part.ids[t]],p.start<0?row:p.start,s.clipRows(k,t),part.length,p.semitones,p.muted};
                if(key!=slot.key){
                    Slot next;
                    s.emitClip(k,t,key.start,[&](int dest,Event e){next.events.emplace_back(dest,e);});
                    next.key=std::move(key);slot=std::move(next);++rebuilt;
                }
                sort|=!p.muted&&p.start>=0;
                for(auto& [dest,e]:slot.events){sort|=dest!=t;result[dest].push_back(e);}
            }
            row+=part.length;
        }
        if(sort)for(auto& line:result)std::stable_sort(line.begin(),line.end(),
            [](auto& a,auto& b){return a.startTick()<b.startTick();});
        return result;
    }
};
}
