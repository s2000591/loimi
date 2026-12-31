// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/PlaybackOptions.h"
#include <iostream>
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    PlaybackOptions p;
    Grid g;
    g.mark=16;
    g.move(voices,48);
    REQUIRE(g.mark==16&&g.cursor.y==48);
    auto r=p.request(g.mark,64);
    REQUIRE(r.row==0&&r.repeat&&!r.whole);
    p.mode=p.markLoop;r=p.request(g.mark,64);
    REQUIRE(r.row==16&&r.repeat&&!r.whole);
    REQUIRE(p.request(-1,32).row==0&&p.request(35,32).row==31);
    p.mode=p.markOnce;r=p.request(16,64);
    REQUIRE(r.row==16&&!r.repeat&&!r.whole);
    p.mode=p.wholeSong;r=p.request(16,64);
    REQUIRE(r.row==0&&!r.repeat&&r.whole);
    REQUIRE(!p.locked(true));p.writeDuringPlay=false;
    REQUIRE(p.locked(true)&&!p.locked(false));
    p.writeDuringPlay=true;REQUIRE(!p.locked(true));
    p.input=2;
    for(int t:{0,1,3}){
        g.move(t*voices,t*4);
        Cell c{60+t};p.assign(c);g.put(c);
        REQUIRE(g.song.data[t*voices][t*4].instrument==2&&p.destination(t)==2);
    }
    g.commit();
    REQUIRE(g.timeline(2).size()==3&&g.timeline(0).empty()&&g.timeline(1).empty());
    p.removed(0);REQUIRE(p.input==1);
    p.removed(1);REQUIRE(p.input==-1&&p.destination(3)==3);
    std::cout<<"Playback modes, edit protection, markers and input routing OK\n";
}
