// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
#include <sstream>
#include <iomanip>
#include <stdexcept>
namespace loimi::tracker {
inline std::string storeGrid(Grid& g){
    g.commit();
    std::ostringstream s;
    bool pitched=false;
    for(const auto& part:g.order)for(auto a:part.places)if(a.semitones)pitched=true;
    bool rich=false;
    for(auto& l:g.labels)rich|=l!=LabelData{};
    for(auto& part:g.order){
        rich|=part.label!=LabelData{};
        for(auto& a:part.places)rich|=a.muted;
    }
    for(auto& row:g.bank){
        rich|=row.size()>maxParts;
        for(auto& p:row)rich|=p->star||!p->name.empty();
    }
    const bool metered=std::any_of(g.order.begin(),g.order.end(),[](auto& p){return !p.meter.groups.empty();});
    rich|=metered;
    pitched|=rich;
    auto label=[&](const LabelData& l){s<<' '<<std::quoted(l.name)<<' '<<l.colour<<' '<<l.drums;};
    s<<(metered?"L9 ":rich?"L8 ":pitched?"L7 ":"L6 ")<<g.count()<<' '<<g.song.bpm<<' '<<g.step<<' '<<g.octave<<' '<<g.part<<' '<<g.order.size();
    for(int n:g.columns)s<<' '<<n;
    if(rich)for(auto& l:g.labels)label(l);
    for(const auto& section:g.order){
        if(rich)label(section.label);
        s<<' '<<section.length;
        if(metered){
            s<<' '<<section.meter.groups.size();
            for(int n:section.meter.groups)s<<' '<<n;
        }
        for(int id:section.ids)s<<' '<<id;
        for(auto a:section.places){
            s<<' '<<a.start<<' '<<a.group<<' '<<a.length;
            if(pitched)s<<' '<<a.semitones;
            if(rich)s<<' '<<a.muted;
        }
    }
    for(const auto& row:g.bank){
        s<<' '<<row.size();
        for(const auto& ptr:row){
            if(rich)s<<' '<<std::quoted(ptr->name)<<' '<<ptr->star;
            s<<' '<<ptr->loop;
            for(const auto& lane:ptr->data)
                for(const auto& c:lane){
                    s<<' '<<c.note<<' '<<c.volume;
                    if(c.note<0)continue;
                    auto timing=[&](const Tone& n){s<<' '<<n.delay<<' '<<n.gate<<' '<<n.exactVelocity<<' '<<n.instrument;};
                    timing(c);s<<' '<<c.extra.size();
                    for(const auto& n:c.extra){s<<' '<<n.note<<' '<<n.volume;timing(n);}
                }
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
    std::string version;input>>version;
    auto name=[&](){std::string n;if(!(input>>std::quoted(n))||n.size()>1024)throw std::runtime_error("Invalid name");return n;};
    auto label=[&](LabelData& l){l.name=name();l.colour=value(0,7);l.drums=value(0,1)!=0;};
    const bool metered=version=="L9",rich=metered||version=="L8",pitched=rich||version=="L7",freeClips=pitched||version=="L6",wide=freeClips||version=="L5",precise=wide||version=="L4";
    auto cell=[&]{
        Cell c{value(cut,precise?127:119),value(0,64)};
        if(precise&&c.note>=0){
            auto timing=[&](Tone& n){
                n.delay=value(0,rowTicks-1);n.gate=value(0,maxTicks);n.exactVelocity=value(0,127);if(freeClips)n.instrument=value(-2,g.count()-1);
            };
            timing(c);
            const int count=value(0,4096);
            for(int j=0;j<count;++j){
                Tone n{value(0,127),value(0,64)};timing(n);c.extra.push_back(n);
            }
        }
        return c;
    };
    if(version=="L1")g.song.length=value(1,capacity);
    else if(precise||version=="L3"){
        int n=value(1,maxTracks);
        g.labels.resize(n);g.bank.resize(n);g.columns.resize(n,1);
        g.song.data.resize(g.width());
    }
    else if(version!="L2")throw std::runtime_error("Unknown Loimi version");
    g.song.bpm=value(30,300);g.step=value(0,9);g.octave=value(0,7);
    if(version=="L1"){
        for(int t=0;t<tracks;++t)for(int v=0;v<2;++v)for(auto& c:g.song.data[t*voices+v])c=cell();
        g.commit();
    }else{
        g.part=value(0,maxParts-1);
        g.order.resize(value(g.part+1,maxParts));
        if(wide)for(auto& n:g.columns)n=value(1,voices);
        if(rich)for(auto& l:g.labels)label(l);
        for(auto& section:g.order){
            if(rich)label(section.label);
            section.ids.resize(g.count());section.places.resize(g.count());
            section.length=value(1,capacity);
            if(metered){
                std::vector<int> rows(size_t(value(0,Meter::maxBeats)));
                for(int& n:rows)n=value(1,Meter::maxBar);
                auto meter=Meter::make(std::move(rows));
                if(!meter)throw std::runtime_error("Invalid meter");
                section.meter=*meter;
            }
            for(auto& id:section.ids)id=value(0,rich?2147483646:maxParts-1);
            if(freeClips)for(auto& a:section.places){
                a.start=value(-1,maxRow);a.group=value(0,maxParts*maxTracks);a.length=value(0,capacity);
                if(pitched)a.semitones=value(-48,48);
                if(rich)a.muted=value(0,1)!=0;
            }
        }
        for(int t=0;t<g.count();t++){
            auto& row=g.bank[t];
            int size=value(1,rich?2147483646:maxParts);
            row.clear();
            for(int i=0;i<size;++i){
                Phrase p;if(rich){p.name=name();p.star=value(0,1)!=0;}p.loop=value(0,capacity);
                for(int v=0;v<(wide?voices:2);++v)for(auto& c:p.data[v])c=cell();
                row.push_back(std::make_shared<const Phrase>(std::move(p)));
            }
            for(const auto& section:g.order)
                if(section.ids[t]>=int(row.size()))throw std::runtime_error("Missing track pattern");
        }
        g.cleanGroups();g.readPart();
        for(int t=0;t<g.count();++t)g.columns[t]=std::max(g.columns[t],g.needed(t));
    }
    input>>std::ws;
    if(!input.eof())throw std::runtime_error("Unexpected Loimi pattern data");
    return g;
}
}
