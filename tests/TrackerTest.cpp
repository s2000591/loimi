// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Tracker.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    Grid g;g.columns[0]=2;g.columns[1]=4;g.step=4;
    for(char c:std::string_view("BQEQ"))g.put({g.pitch(c)});
    REQUIRE(g.cursor.y==16 && g.song.data[0][4].note==60 && g.song.data[0][8].note==64);
    g.move(0,4);g.erase();REQUIRE(g.song.data[0][4].note==empty && g.song.data[0][8].note==64);
    g.undo();g.move(0,0);g.move(0,15,true);g.copy();g.move(1,16);g.paste();
    REQUIRE(g.song.data[1][16].note==55&&g.song.data[1][28].note==60);
    g.undo();REQUIRE(g.song.data[1][16].note==empty);g.undo(true);
    g.move(0,0);g.move(1,31,true);g.copy(true);REQUIRE(g.song.data[1][16].note==empty);
    g.paste();REQUIRE(g.song.data[1][16].note==55);
    g.move(0,0);g.shift(true,false);REQUIRE(g.song.data[0][1].note==55);
    g.shift(false,false);g.transpose(1);REQUIRE(g.song.data[0][0].note==56);
    g.move(0,2);g.put({off});int duration=0;
    g.song.events(0,[&](int,int row,int count,int){if(row==0)duration=count;});
    REQUIRE(duration==2);
    g.move(0,0);g.digit(6);g.digit(4);REQUIRE(g.song.data[0][0].volume==64);
    g.columns[0]=2;g.step=0;g.move(0,63);g.put({60});REQUIRE(g.cursor.x==1&&g.cursor.y==63);
    g.length(16);REQUIRE(g.cursor.y==15);g.length(64);REQUIRE(g.song.data[0][63].note==60);
    g.move(7,63);g.paste();REQUIRE(g.song.data[7][63].note==55);
    g.undo();g.move(7,63);g.put({119});g.move(7,63);g.transpose(1);REQUIRE(g.song.data[7][63].note==120);
    g.selectAll();g.erase();g.undo();REQUIRE(g.song.data[7][63].note==120);
    REQUIRE(g.song.seconds(64)==8.0);
    std::cout<<"Grid OK\n";
}
