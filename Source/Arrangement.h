// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
#include <sstream>
#include <stdexcept>
namespace loimi::tracker {
inline std::string storeGrid(Grid& g){
    g.commit();
    std::ostringstream s;
    s<<"L3 "<<g.count()<<' '<<g.song.bpm<<' '<<g.step<<' '<<g.octave<<' '<<g.part<<' '<<g.order.size();
    for(const auto& section:g.order){
        s<<' '<<section.length;
        for(int id:section.ids)s<<' '<<id;
    }
    for(const auto& row:g.bank){
        s<<' '<<row.size();
        for(const auto& ptr:row){
            s<<' '<<ptr->loop;
            for(const auto& lane:ptr->data)
                for(auto c:lane)s<<' '<<c.note<<' '<<c.volume;
        }
    }
    return s.str();
}
inline Grid readGrid(const std::string& data){
    Grid g;
    std::istringstream input(data);
    auto value=[&](int low,int high){
        int n;
        if(!(input>>n)||n<low||n>high)throw std::runtime_error("Invalid Loimi pattern");
        return n;
    };
    auto cell=[&]{return Cell{value(cut,119),value(0,64)};};
    std::string version;input>>version;
    if(version=="L1")g.song.length=value(1,capacity);
    else if(version=="L3"){
        int n=value(1,maxTracks);
        g.bank.resize(n);
        g.song.data.resize(g.width());
    }
    else if(version!="L2")throw std::runtime_error("Unknown Loimi version");
    g.song.bpm=value(30,300);g.step=value(0,9);g.octave=value(0,7);
    if(version=="L1"){
        for(auto& col:g.song.data)for(auto& c:col)c=cell();
        g.commit();
    }else{
        g.part=value(0,maxParts-1);
        g.order.resize(value(g.part+1,maxParts));
        for(auto& section:g.order){
            section.ids.resize(g.count());
            section.length=value(1,capacity);
            for(auto& id:section.ids)id=value(0,maxParts-1);
        }
        for(int t=0;t<g.count();t++){
            auto& row=g.bank[t];
            row.resize(value(1,maxParts));
            for(auto& ptr:row){
                Phrase p;p.loop=value(0,capacity);
                for(auto& lane:p.data)for(auto& c:lane)c=cell();
                ptr=std::make_shared<const Phrase>(std::move(p));
            }
            for(const auto& section:g.order)
                if(section.ids[t]>=int(row.size()))throw std::runtime_error("Missing track pattern");
        }
        g.readPart();
    }
    input>>std::ws;
    if(!input.eof())throw std::runtime_error("Unexpected Loimi pattern data");
    return g;
}
}
