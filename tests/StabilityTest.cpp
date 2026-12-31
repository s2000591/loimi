// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/TimelineCache.h"
#include "../Source/SectionCommand.h"
#include "../Source/Arrangement.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"Stability line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    Grid g;TimelineCache cache;
    using Kind=SectionCommand::Kind;
    SectionCommand bad{Kind::repeat,0,0,1},good{Kind::repeat,0,0,0};
    REQUIRE(bad.prepare(g).source.empty()&&good.prepare(g).source.size()==2);
    auto same=[&]{g.commit();return cache.build(g)==g.timelines();};
    REQUIRE(same()&&same()&&!cache.rebuilt);
    g.put({60});REQUIRE(same()&&cache.rebuilt==1);
    g.insertPart(false);g.song.data[0][0].instrument=1;
    REQUIRE(same()&&cache.rebuilt==5);
    g.undo();REQUIRE(g.order.size()==1&&same());
    g.undo(true);REQUIRE(g.order.size()==2&&same());
    g.resizeTracks();REQUIRE(same());
    g.resizeTracks(1);REQUIRE(same());
    for(int i=0;i<2000;++i){
        int t=i%g.count();
        g.move(t*voices,i%32);
        Cell c(36+i%48);if(i%3==0)c.instrument=(t+1)%g.count();
        if(i%11==0)c.extra.push_back({88});
        g.put(c);
        if(i%7==0)g.order[0].places[t].muted=!g.order[0].places[t].muted;
        if(i%13==0)g.order[1].places[t].start=i%87;
        if(i%17==0)g.cycle(t,8+i%16);
        if(i%29==0)g.length(32+i%32);
        if(i%31==0)g.selectPart(1-g.part);
        REQUIRE(same());
    }
    REQUIRE(g.past.size()==128);
    auto saved=storeGrid(g);
    for(int i=0;i<128;++i){g.undo();REQUIRE(same());}
    for(int i=0;i<128;++i){g.undo(true);REQUIRE(same());}
    REQUIRE(storeGrid(g)==saved);
    g.past.back().mediaEdge=[](bool){throw std::runtime_error("changed media");};
    try{g.undo();return 1;}catch(const std::runtime_error&){}
    REQUIRE(g.past.size()==128&&g.future.empty()&&storeGrid(g)==saved);
    std::cout<<"History and cached playback OK\n";
}
