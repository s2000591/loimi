// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Arrangement.h"
#include "../Source/MidiTake.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    for(int bpm:{30,120,143,300})
        REQUIRE(MidiTake::tick(8.+257.*60/(bpm*ppq),8.,bpm)==257);
    MidiTake t(3840);
    t.input(-20,144,72,100);
    t.input(257,144,60,91);t.input(257,144,64,127);t.input(257,145,67,1);
    t.input(280,176,64,127);
    t.input(300,144,60,0);t.input(300,128,64,0);t.input(300,129,67,0);
    t.input(400,144,64,64);t.input(770,176,64,0);
    t.input(810,176,123,0);
    t.input(3839,144,72,99);t.input(3840,144,74,98);
    t.finish(4000);
    REQUIRE(t.notes.size()==5&&t.started==5);
    REQUIRE(t.notes[0].length==513&&t.notes[0].velocity==91);
    REQUIRE(t.notes[1].length==143&&t.notes[2].length==43&&t.notes[2].velocity==1);
    REQUIRE(t.notes[3].length==410&&t.notes[4].length==1);
    Grid g;g.cycle(0,16);g.insertPart(false);
    g.move(0,0);g.put({44});g.commit();
    auto old=storeGrid(g);
    std::string err;
    REQUIRE(t.insert(g,0,err));g.commit();
    REQUIRE(g.timeline(0).size()==48);
    REQUIRE(readGrid(storeGrid(g)).timeline(0)==g.timeline(0));
    g.undo();g.commit();REQUIRE(storeGrid(g)==old);
    g.undo(true);g.commit();REQUIRE(g.timeline(0).size()==48);
    Grid blocked;
    blocked.song.data[0][1].note=off;blocked.song.data[1][1].note=cut;
    blocked.commit();auto original=storeGrid(blocked);
    REQUIRE(!t.insert(blocked,0,err)&&!err.empty()&&original==storeGrid(blocked));
    MidiTake partial(960);partial.input(30,144,55,80);partial.finish(400);
    REQUIRE(partial.notes.front().length==370);
    std::cout<<"MIDI take timing, pedal, chord, retrigger, linked pattern and undo OK\n";
}
