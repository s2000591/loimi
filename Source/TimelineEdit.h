// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Envelope.h"
namespace loimi::tracker {
struct SpanMap {
    struct Span {int from,to,at;};
    std::vector<Span> spans;
    int tail=0,end=0;
    SpanMap(const Grid& g,const Grid::Plan& plan){
        tail=g.total();
        for(int k:plan.source){
            int length=g.order[k<0?g.part:k].length;
            if(k>=0){
                int first=g.offset(k);
                if(!spans.empty()&&spans.back().to==first&&spans.back().at+first-spans.back().from==end)
                    spans.back().to+=length;
                else spans.push_back({first,first+length,end});
            }
            end+=length;
        }
        if(!spans.empty()&&spans.back().to==tail&&spans.back().at+tail-spans.back().from==end)
            spans.back().to=2147483647/rowTicks;
        else spans.push_back({tail,2147483647/rowTicks,end});
    }
    Envelope map(const Envelope& src)const{
        if(src.points.empty())return src;
        Envelope out;out.bypass=src.bypass;
        for(auto span:spans){
            int a=span.from*rowTicks,b=span.to*rowTicks,d=span.at*rowTicks;
            if(d>0&&(!out.points.empty()&&out.points.back().tick<d-1))
                out.put({d-1,out.points.back().level});
            out.put({d,src.at(a)});
            for(auto p:src.points)if(p.tick>=a&&p.tick<b)out.put({d+(p.tick-a),p.level});
            if(span.to<2147483647/rowTicks)out.put({d+b-a-1,src.at(b-1)});
        }
        return out;
    }
};
}
