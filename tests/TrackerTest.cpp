// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Tracker.h"
#include "../Source/PhraseInfo.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    {
        Grid grid;
        auto phrase=std::make_shared<Phrase>();
        phrase->data[0][0]=60;
        phrase->data[0][0].extra={{64},{67}};
        phrase->data[1][1]={61,0};
        phrase->data[1][2]=66;phrase->data[1][2].instrument=-2;
        phrase->data[0][4]=71;
        grid.bank[0][0]=phrase;
        auto& place=grid.order[0].places[0];
        place.semitones=2;place.length=4;
        auto info=PhraseInfo::clip(grid,0,0);
        REQUIRE(info.notes=="D F# A"&&info.chords=="D"&&info.lo==62&&info.hi==69);
        place.length=16;phrase->loop=4;
        REQUIRE(PhraseInfo::clip(grid,0,0).notes=="D F# A");
        grid.labels[0].drums=true;
        auto drum=PhraseInfo::clip(grid,0,0);
        REQUIRE(drum.notes.empty()&&drum.chords.empty()&&drum.count==3);
    }
    {
        Grid fields;
        fields.columns[0]=2;
        fields.song.data[0][3]={60};fields.song.data[1][3]={62};fields.song.data[voices][3]={64};
        fields.move(0,3);fields.startBlock(fields.cursor);fields.move(1,3);
        fields.eraseField();
        REQUIRE(fields.song.data[0][3].note==60&&fields.song.data[1][3].note==empty&&fields.song.data[voices][3].note==64);
        REQUIRE(fields.anchor&&fields.box().right==0);
        fields.move(voices,3);fields.eraseField();
        REQUIRE(fields.song.data[0][3].note==60&&fields.song.data[voices][3].note==empty);
        fields.undo();REQUIRE(fields.song.data[voices][3].note==64);
        fields.cycle(0,4);fields.move(0,7);fields.eraseField();
        REQUIRE(fields.song.data[0][3].note==empty);
    }
    {
        Grid g;
        g.columns[0]=2;g.step=4;
        g.song.data[0][3]={60};g.song.data[1][3]={62};g.song.data[1][4]={64};
        g.move(0,3);g.startBlock(g.cursor);g.move(1,4,true);
        REQUIRE(g.erasePreviousField());
        REQUIRE(g.cursor.x==1&&g.cursor.y==3&&g.anchor&&g.box().bottom==4);
        REQUIRE(g.song.data[0][3].note==60&&g.song.data[1][3].note==empty&&g.song.data[1][4].note==64);
        REQUIRE(g.past.size()==1);
        g.undo();REQUIRE(g.cursor.y==4&&g.song.data[1][3].note==62);
        g.undo(true);REQUIRE(g.cursor.y==3&&g.song.data[1][3].note==empty);
        REQUIRE(!g.erasePreviousField()&&g.cursor.y==2&&g.past.size()==1);
        g.move(0,0);g.song.data[0][0]={72};
        REQUIRE(!g.erasePreviousField()&&g.cursor.y==0&&g.song.data[0][0].note==72);
        g.cycle(0,4);g.move(0,7);g.volume=true;g.volumeDigit=3;
        g.song.data[0][2]={67,32};g.song.data[0][2].exactVelocity=65;
        REQUIRE(g.erasePreviousField()&&g.cursor.y==6&&g.volumeDigit==-1);
        REQUIRE(g.song.data[0][2]==Cell(67,48));
        g.undo();REQUIRE(g.song.data[0][2].exactVelocity==65&&g.cursor.y==7);
    }
    Grid b;
    b.song.data[0][2]={60};b.song.data[voices][4]={72};b.song.data[voices][5]={50};
    b.move(0,2);b.move(voices,4,true);b.move(voices*2,16);
    b.transpose(1);
    REQUIRE(b.song.data[0][2].note==61&&b.song.data[voices][4].note==73);
    REQUIRE(b.song.data[voices][5].note==50&&b.cursor.y==16);
    b.move(0,40);b.transpose(-1);REQUIRE(b.song.data[0][2].note==60);
    b.copy();b.paste();REQUIRE(b.song.data[0][40].note==60);
    b.move(0,10,true);b.clearBlock();REQUIRE(b.box().top==10&&b.box().bottom==10);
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
