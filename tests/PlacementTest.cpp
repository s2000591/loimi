// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Arrangement.h"
#include "../Source/RollDocument.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"Line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    Grid song;
    song.put({60});song.move(voices,0);song.put({36});song.commit();
    REQUIRE(song.insertPart(false));
    REQUIRE(storeGrid(song).starts_with("L6 "));
    REQUIRE(song.shiftClips({{1,0}},2));
    REQUIRE(song.timeline(0)[0].note==60&&song.timeline(0)[1].note==62);
    REQUIRE(song.timeline(1)[1].note==36&&song.song.data[0][0].note==60);
    auto saved=storeGrid(song);REQUIRE(saved.starts_with("L7 "));
    REQUIRE(readGrid(saved).timelines()==song.timelines());
    song.undo(false);REQUIRE(song.timeline(0)[1].note==60);
    song.undo(true);REQUIRE(song.timeline(0)[1].note==62);
    REQUIRE(song.shiftClips({{1,0},{1,1}},-12));
    REQUIRE(song.timeline(0)[1].note==50&&song.timeline(1)[1].note==24);
    REQUIRE(song.shiftClips({{1,0},{1,1}},0));
    REQUIRE(!song.shiftClips({{1,0}},0)&&storeGrid(song).starts_with("L6 "));
    Grid g;g.move(0,0);g.put({60});g.move(0,4);g.put({61});g.move(0,8);g.put({62});
    g.move(0,4);g.assignInstrument(2);g.commit();
    REQUIRE(g.timeline(0).size()==2&&g.timeline(0)[0].ticks==4*rowTicks);
    REQUIRE(g.timeline(2).size()==1&&g.timeline(2)[0].row==4&&g.timeline(2)[0].ticks==4*rowTicks);
    g.move(voices,1);g.put({74});g.commit();
    g.groupClips({{0,0},{0,1}});g.slide({0,1},75);
    REQUIRE(g.hit(76,0)==0&&g.hit(0,0)==-1&&g.startRow(0,1)==75&&g.midiEnd()==139);
    REQUIRE(g.timeline(2).front().row==79&&g.timeline(1).front().row==76);
    auto back=readGrid(storeGrid(g));REQUIRE(back.timelines()==g.timelines()&&back.members({0,1}).size()==2);
    g.undo();REQUIRE(g.startRow(0,1)==0);g.undo(true);
    g.ungroup({0,1});g.slide({0,0},-100);
    REQUIRE(g.startRow(0,0)==0&&g.startRow(0,1)==75);
    g.order[0].places[0].length=6;
    REQUIRE(g.timeline(2).front().ticks==2*rowTicks&&g.timeline(0).size()==1);
    g.insertPart(false);REQUIRE(g.startRow(1,1)==64&&g.clipRows(1,0)==64);
    REQUIRE(g.timeline(2).size()==2&&g.timeline(2).back().row==68);
    g.selectPart(0);
    RollDocument roll(g,0);auto n=roll.notes()[1];auto moved=n;moved.pitch++;
    roll.apply({"move",{n},{moved}});
    REQUIRE(g.timeline(2).front().note==62&&g.timeline(2).size()==2);
    g.resizeTracks(1);REQUIRE(g.timeline(1).size()==2);
    g.resizeTracks(1);REQUIRE(g.song.data[0][4].instrument==-2&&g.timeline(1).empty());
    auto restored=readGrid(storeGrid(g));REQUIRE(restored.song.data[0][4].instrument==-2);
    Grid chord;auto& c=chord.song.data[0][0];c={60};c.extra.push_back({67});
    chord.assignInstrument(1,1);chord.commit();
    REQUIRE(chord.timeline(0)[0].note==60&&chord.timeline(1)[0].note==67);
    REQUIRE(readGrid(storeGrid(chord)).timelines()==chord.timelines());
    std::string l5="L5 1 120 1 4 0 1 1 64 0 1 0 60 48 0 0 0 0";
    for(int i=1;i<voices*capacity;++i)l5+=" -1 48";
    REQUIRE(readGrid(l5).timeline(0)[0].note==60);
    std::cout<<"Placement, routing, grouping, L5 import and L6 recall OK\n";
}
