// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Arrangement.h"
#include "../Source/RollDocument.h"
#include <iostream>
using namespace loimi::tracker;
using namespace loimi::roll;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    Grid g;g.cycle(0,16);g.insertPart(false);
    RollDocument d(g,0);
    int edits=0;d.changed=[&]{++edits;};
    Note a{d.nextId(),257,513,60,91};
    d.apply({"draw",{},{a}});
    REQUIRE(d.notes()==Notes{a}&&edits==1);
    auto events=g.timeline(0);
    REQUIRE(events.size()==8);
    for(int k=0;k<8;++k){
        REQUIRE(events[k].startTick()==k*3840+257&&events[k].ticks==513&&events[k].velocity==91);
    }
    auto moved=moveNotes({a},240,0,d.length(),128);
    d.apply({"move",{a},moved});
    REQUIRE(d.notes()==moved&&g.song.data[0][2].delay==17);
    d.undo();REQUIRE(g.timeline(0)==events);d.redo();
    REQUIRE(g.timeline(0).front().startTick()==497);
    g.move(0,2);g.shift(true,false);g.commit();
    REQUIRE(g.timeline(0).front().startTick()==737&&g.timeline(0).front().ticks==513);
    g.undo();g.commit();
    auto restored=readGrid(storeGrid(g));
    REQUIRE(restored.timeline(0)==g.timeline(0));
    RollDocument piano(restored,0);
    auto b=piano.notes()[0];
    REQUIRE(b.start==497&&b.length==513&&b.velocity==91);
    Notes chord;
    for(int pitch:{64,67,72,127})chord.push_back({piano.nextId(),497,374,pitch,1});
    piano.apply({"chord",{},chord});
    REQUIRE(piano.notes().size()==5&&restored.timeline(0).size()==40);
    REQUIRE(readGrid(storeGrid(restored)).timeline(0)==restored.timeline(0));
    piano.apply({"erase",{b,chord[1]},{}});
    REQUIRE(piano.notes().size()==3);
    piano.undo();REQUIRE(piano.notes().size()==5);
    piano.undo();REQUIRE(piano.notes().size()==1&&!piano.canUndo());
    Grid grid;grid.move(0,0);grid.put({60});grid.move(0,8);grid.put({65});grid.commit();
    auto original=storeGrid(grid);
    RollDocument r(grid,0);
    REQUIRE(storeGrid(grid)==original&&r.notes().front().length==1920);
    auto later=r.notes().back();
    r.apply({"later",{later},moveNotes({later},240,0,r.length(),128)});
    REQUIRE(r.notes().front().length==1920);
    r.undo();REQUIRE(storeGrid(grid)==original);
    Grid edge;edge.cycle(0,4);RollDocument e(edge,0);
    e.apply({"edge",{},{{e.nextId(),950,513,72,127}}});
    REQUIRE(edge.timeline(0).front().ticks==10&&e.notes().front().length==513);
    std::cout<<"Roll precision, chords, loops and undo OK\n";
}
