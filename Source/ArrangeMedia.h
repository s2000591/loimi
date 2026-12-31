// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
#include "TimelineEdit.h"
namespace loimi::tracker {
struct MediaChange {
    struct Clip {
        File path;
        double start,offset,len,in,out;
        float gain;
        bool operator==(const Clip& c)const{
            auto almostEqual=[](double a,double b){return std::abs(a-b)<.00001;};
            return path==c.path&&almostEqual(start,c.start)&&almostEqual(offset,c.offset)&&almostEqual(len,c.len)
                &&almostEqual(in,c.in)&&almostEqual(out,c.out)&&almostEqual(gain,c.gain);
        }
    };
    using Clips=std::vector<Clip>;
    static Clips capture(Session& s,int t){
        Clips list;
        for(auto* w:s.audio(t)){
            auto p=w->getPosition();
            list.push_back({w->getOriginalFile(),p.getStart().inSeconds(),p.offset.inSeconds(),p.time.getLength().inSeconds(),
                w->getFadeIn().inSeconds(),w->getFadeOut().inSeconds(),w->getGainDB()});
        }
        return list;
    }
    struct AudioEdit {int track;Clips oldList,newList;};
    struct CurveEdit {ValueTree owner;String id;Envelope oldCurve,newCurve;};
    std::vector<AudioEdit> audio;
    std::vector<CurveEdit> curves;
    MediaChange(Session& s,const SpanMap& map){
        auto seconds=[&](int row){return s.grid.song.seconds(row);};
        for(int i=0;i<s.grid.count();++i){
            auto oldList=capture(s,i);Clips next;
            for(auto span:map.spans)for(auto c:oldList){
                const double a=std::max(c.start,seconds(span.from)),b=std::min(c.start+c.len,seconds(span.to));
                if(b-a<1.e-8)continue;
                check(b-a>=.001,"WAV: alle 1 ms rajapala. Siirrä klipin rajaa ensin.");
                double left=a-c.start,right=c.start+c.len-b;
                check(!(left>1.e-7&&left<c.in-1.e-7)&&!(right>1.e-7&&right<c.out-1.e-7)
                    &&!(left<1.e-7&&c.in>b-a+1.e-7)&&!(right<1.e-7&&c.out>b-a+1.e-7),
                    "Osaraja leikkaa WAV-häivytyksen. Muokkaa häivytystä ensin.");
                if(left>1.e-7)c.in=0;
                if(right>1.e-7)c.out=0;
                c.start=seconds(span.at)+(a-seconds(span.from));c.offset+=left;c.len=b-a;
                next.push_back(c);
            }
            if(next!=oldList)audio.push_back({i,oldList,next});
        }
        s.visitAutomation([&](Parameter& p){
            auto e=readEnvelope(p,s.grid.song.bpm),out=map.map(e);
            if(e!=out)curves.push_back({p.getPlugin()->state,p.paramID,e,out});
        });
    }
    void apply(Session& s,bool forward){
        std::vector<Parameter*> targets;
        for(auto& c:curves){
            Parameter* target=nullptr;
            s.visitAutomation([&](Parameter& p){
                if(p.getPlugin()->state==c.owner&&p.paramID==c.id)target=&p;
            });
            check(target!=nullptr,"Automaatio on vaihtunut.");
            auto current=readEnvelope(*target,s.grid.song.bpm);
            auto& expected=forward?c.oldCurve:c.newCurve;
            check(current.points.size()==expected.points.size()&&current.bypass==expected.bypass&&
                std::equal(current.points.begin(),current.points.end(),expected.points.begin(),[](auto a,auto b){
                    return a.tick==b.tick&&std::abs(a.level-b.level)<.0001f;
                }),"Automaatiota muokattu myöhemmin. Kumoa käyrän muutokset ensin.");
            targets.push_back(target);
        }
        std::vector<Wave*> old,added;
        for(auto& a:audio){
            check(capture(s,a.track)==(forward?a.oldList:a.newList),"WAV-raitaa muokattu myöhemmin. Kumoa sen muutokset ensin.");
            for(auto* w:s.audio(a.track))old.push_back(w);
        }
        s.transport().stop(false,false);
        try{
            for(auto& a:audio)for(auto& c:(forward?a.newList:a.oldList)){
                auto* w=addWave(s.track(a.track),c.path,c.start,c.offset,c.len);
                added.push_back(w);w->setGainDB(c.gain);
                w->setFadeIn(duration(c.in));w->setFadeOut(duration(c.out));
            }
        }catch(...){for(auto* w:added)w->removeFromParent();throw;}
        for(auto* w:old)w->removeFromParent();
        for(size_t i=0;i<targets.size();++i)
            writeEnvelope(*targets[i],forward?curves[i].newCurve:curves[i].oldCurve,s.grid.song.bpm);
    }
};
inline bool editSections(Session& s,int a,int b,int action,int from=-1){
    auto& g=s.grid;
    auto p=g.plan(a,b,action);
    if(p.source.empty())return false;
    if(from>=0)p.source[p.target]=from;
    auto media=std::make_shared<MediaChange>(s,SpanMap(g,p));
    if(!media->audio.empty()||!media->curves.empty()){
        media->apply(s,true);
        g.applyPlan(p);
        g.past.back().mediaEdge=[media,&s](bool redo){media->apply(s,redo);};
    }else g.applyPlan(p);
    return true;
}
}
