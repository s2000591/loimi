// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Envelope.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    Envelope e;
    REQUIRE(e.at(0,.7f)==.7f);
    e.put({1217,1});e.put({257,0});
    REQUIRE(e.at(737)==.5f&&e.at(0)==0&&e.at(2000)==1);
    e.put({257,.5f});REQUIRE(e.points.size()==2&&e.at(737)==.75f);
    e.put({-23,-1});REQUIRE(e.points.front()==(Knot{0,0}));
    e.put({257,2});REQUIRE(e.at(257)==1);
    REQUIRE(Envelope::snap(1002,240,240,1080)==960);
    REQUIRE(Envelope::snap(1080,240,240,1080)==1080);
    REQUIRE(Envelope::snap(257,1,0,1080)==257);
    for(int bpm:{30,59,120,143,300})for(int tick=0;tick<=maxTicks*maxParts;tick+=257)
        REQUIRE(Envelope::tickAt(Envelope::seconds(tick,bpm),bpm)==tick);
    EnvelopeHistory history;
    REQUIRE(history.commit(e)&&!history.commit(e));
    REQUIRE(history.undo()&&history.current.points.empty());
    REQUIRE(history.undo(true)&&history.current==e);
    e.bypass=true;history.commit(e);history.undo();
    REQUIRE(!history.current.bypass);
    history.commit({});REQUIRE(!history.undo(true));
    std::cout<<"Envelope timing, interpolation and undo OK\n";
}
