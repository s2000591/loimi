// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Arrangement.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    Grid g;
    g.length(128);
    for(int t=0;t<3;t++){g.move(2*t,0);g.put({48+t});}
    g.cycle(0,16);g.cycle(1,48);g.commit();
    REQUIRE(g.timeline(0).size()==8&&g.timeline(1).size()==3);
    REQUIRE(g.timeline(1).back().duration==32&&g.timeline(2)[0].duration==128);
    auto first=g.timeline(2);
    REQUIRE(g.fork(0,true));g.move(0,4);g.put({60});g.commit();
    REQUIRE(g.timeline(2)==first);
    g.choose(0,0);REQUIRE(g.timeline(0).size()==8);
    REQUIRE(g.insertPart(false));
    REQUIRE(g.linked(1)==2);
    g.length(32);g.choose(0,1);
    REQUIRE(g.offset(1)==128&&g.total()==160&&g.timeline(0).back().row==132);
    g.move(2,0);g.put({77});g.commit();
    REQUIRE(g.timeline(1)[0].note==77);
    REQUIRE(g.fork(1,false));g.move(2,0);g.put({66});g.commit();
    REQUIRE(g.timeline(1)[0].note==77&&g.timeline(1).back().note==66);
    g.movePart(-1);REQUIRE(g.sectionAt(31)==0&&g.sectionAt(32)==1);
    g.removePart();REQUIRE(g.total()==128);
    g.undo();REQUIRE(g.total()==160);
    auto s=storeGrid(g);auto loaded=readGrid(s);
    REQUIRE(storeGrid(loaded)==s);
    for(int t=0;t<tracks;t++)REQUIRE(g.timeline(t)==loaded.timeline(t));
    std::string old="L1 32 102 4 5 60 48";
    for(int i=1;i<capacity*lanes;i++)old+=" -1 48";
    auto legacy=readGrid(old);REQUIRE(legacy.timeline(0)[0].duration==32&&legacy.step==4);
    for(auto invalid:{s.substr(0,s.size()/2),std::string("L2 120 4 4 4 2"),old+" 0"}){
        try{readGrid(invalid);return 2;}catch(const std::runtime_error&){}
    }
    g.selectPart(1);g.move(0,17);g.put({70});REQUIRE(g.song.data[0][1].note==70);
    g.selectAll();g.transpose(1);REQUIRE(g.song.data[0][1].note==71);
    std::string legacy2="L2 120 1 4 0 1 64 0 0 0 0";
    for(int t=0;t<4;++t){
        legacy2+=" 1 0 60 48";
        for(int j=1;j<voices*capacity;++j)legacy2+=" -1 48";
    }
    REQUIRE(readGrid(legacy2).timeline(2).front().ticks==64*rowTicks);
    REQUIRE(readGrid("L3 4 "+legacy2.substr(3)).timeline(2).front().note==60);
    Grid mix;
    mix.resizeTracks();mix.move(8,3);mix.put({73});mix.insertPart(false);
    mix.fork(4,false);mix.move(8,3);mix.put({61});mix.commit();
    auto melody=mix.timeline(4);
    mix.resizeTracks(2);
    REQUIRE(mix.count()==4&&mix.timeline(3)==melody&&mix.cursor.x==6&&mix.past.empty());
    while(mix.count()<maxTracks)mix.resizeTracks();
    mix.resizeTracks();REQUIRE(mix.count()==maxTracks);
    mix.move(1000,0);REQUIRE(mix.cursor.x==maxTracks*voices-1);
    REQUIRE(readGrid(storeGrid(mix)).timeline(3)==melody);
    while(mix.count()>1)mix.resizeTracks(0);
    mix.resizeTracks(0);mix.selectAll();
    REQUIRE(mix.count()==1&&mix.cursor.x==1&&readGrid(storeGrid(mix)).width()==2);
    std::cout<<"Arrangement OK\n";
}
