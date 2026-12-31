// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Arrangement.h"
#include <iostream>
#include "../Source/TimelineEdit.h"
#include "../Source/PhraseInfo.h"
using namespace loimi::tracker;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    {
        Grid a;
        a.labels[0]={"Basso #1",3,false};a.order[0].label={"Väliosa",2,false};
        a.move(0,0);a.put({60});a.commit();a.cycle(0,16);
        auto p=std::make_shared<Phrase>(a.source(0));
        p->name="Yö \"C\"";p->star=true;p->data[0][0].extra={{64},{67},{71}};
        a.bank[0][0]=p;a.readPart();
        REQUIRE(PhraseInfo(*p,16).chords=="Cmaj7");
        REQUIRE(PhraseInfo(*p,16).count==4);
        for(int i=0;i<80;i++)a.bank[0].push_back(p);
        a.applyPlan(a.plan(0,0,1));REQUIRE(a.id(0)==81&&a.timeline(0).size()==32);
        a.placement({1,0}).muted=true;REQUIRE(a.timeline(0).size()==16);
        auto data=storeGrid(a);REQUIRE(data.starts_with("L8 "));
        auto b=readGrid(data);REQUIRE(b.labels[0]==a.labels[0]&&storeGrid(b)==data);
        REQUIRE(b.source(0).star&&b.source(0).name==p->name);
        b.applyPlan(b.plan(0,1,1));REQUIRE(b.order.size()==4&&b.part==2&&b.linked(0)==1);
        b.applyPlan(b.plan(2,3,3));REQUIRE(b.part==1&&b.order[2].places[0].muted);
        b.undo();REQUIRE(b.part==2);
        b.undo();REQUIRE(b.order.size()==2);
        Envelope e{{{0,0},{16*rowTicks,1},{64*rowTicks,0},{80*rowTicks,.6f}}};
        auto out=SpanMap(b,b.plan(0,0,1)).map(e);
        REQUIRE(out.at(80*rowTicks)==1&&out.at(144*rowTicks)==.6f);
        auto moved=SpanMap(b,b.plan(1,1,3)).map(e);
        REQUIRE(moved.at(16*rowTicks)==.6f&&moved.at(80*rowTicks)==1);
        p->data[0][0].instrument=2;
        REQUIRE(forTarget(*p,true)->data[0][0].instrument==-1&&p->data[0][0].instrument==2);
    }

    Grid copy;
    copy.put({61});copy.cycle(0,16);copy.placement({0,0}).semitones=3;
    REQUIRE(copy.insertPart(false,true));
    REQUIRE(copy.linked(0)==1&&copy.id(0)==1&&copy.loopLength(0)==16);
    REQUIRE(copy.placement({1,0}).semitones==3);
    copy.put({74});copy.commit();copy.selectPart(0);
    REQUIRE(copy.song.data[0][0].note==61);
    REQUIRE(copy.copyPhrase(0,1)&&copy.song.data[0][0].note==74);
    for(int i=0;i<80;i++)REQUIRE(copy.copyPhrase(0,copy.adjacentPhrase(0,1)));
    REQUIRE(copy.bank[0].size()==3);
    copy.move(0,0);copy.put({70});copy.commit();
    auto restoredCopy=readGrid(storeGrid(copy));
    restoredCopy.selectPart(1);REQUIRE(restoredCopy.song.data[0][0].note==74);
    copy.undo();REQUIRE(copy.song.data[0][0].note==74);
    Grid g;
    g.length(128);
    for(int t=0;t<3;t++){g.move(voices*t,0);g.put({48+t});}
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
    g.move(voices,0);g.put({77});g.commit();
    REQUIRE(g.timeline(1)[0].note==77);
    REQUIRE(g.fork(1,false));g.move(voices,0);g.put({66});g.commit();
    REQUIRE(g.timeline(1)[0].note==77&&g.timeline(1).back().note==66);
    g.movePart(-1);REQUIRE(g.sectionAt(31)==0&&g.sectionAt(32)==1);
    g.removePart();REQUIRE(g.total()==128);
    g.undo();REQUIRE(g.total()==160);
    auto s=storeGrid(g);auto loaded=readGrid(s);
    REQUIRE(storeGrid(loaded)==s);
    for(int t=0;t<tracks;t++)REQUIRE(g.timeline(t)==loaded.timeline(t));
    std::string old="L1 32 102 4 5 60 48";
    for(int i=1;i<capacity*tracks*2;i++)old+=" -1 48";
    auto legacy=readGrid(old);REQUIRE(legacy.timeline(0)[0].duration==32&&legacy.step==4);
    for(auto invalid:{s.substr(0,s.size()/2),std::string("L2 120 4 4 4 2"),old+" 0"}){
        try{readGrid(invalid);return 2;}catch(const std::runtime_error&){}
    }
    g.selectPart(1);g.move(0,17);g.put({70});REQUIRE(g.song.data[0][1].note==70);
    g.selectAll();g.transpose(1);REQUIRE(g.song.data[0][1].note==71);
    std::string legacy2="L2 120 1 4 0 1 64 0 0 0 0";
    for(int t=0;t<4;++t){
        legacy2+=" 1 0 60 48";
        for(int j=1;j<2*capacity;++j)legacy2+=" -1 48";
    }
    REQUIRE(readGrid(legacy2).timeline(2).front().ticks==64*rowTicks);
    REQUIRE(readGrid("L3 4 "+legacy2.substr(3)).timeline(2).front().note==60);
    Grid flow;flow.columns[0]=4;flow.move(3,3);flow.put({60});flow.cycle(0,16);
    flow.insertPart(false);flow.commit();auto chronological=[&]{auto events=flow.timeline(0);std::sort(events.begin(),events.end(),[](auto& a,auto& b){return a.row<b.row;});return events;};auto base=chronological();
    REQUIRE(flow.expandLoop(0)&&chronological()==base&&flow.id(0)==1);
    flow.move(3,35);flow.put({71});flow.commit();
    REQUIRE(chronological()[5].note==60&&chronological()[6].note==71);
    flow.undo();flow.undo();flow.commit();REQUIRE(chronological()==base&&flow.id(0)==0);
    REQUIRE(readGrid(storeGrid(flow)).columns[0]==4);
    std::string l4="L4 1 120 1 4 0 1 64 0 1 0";
    for(int j=0;j<2*capacity;++j)l4+=j==128?" 60 48 17 200 91 0":" -1 48";
    auto prev=readGrid(l4);REQUIRE(prev.columns[0]==2&&prev.timeline(0)[0].delay==17);
    REQUIRE(flow.detachPart()&&flow.linked(0)==1&&flow.linked(3)==1);
    flow.undo();REQUIRE(flow.linked(0)==2&&flow.linked(3)==2);
    Grid mix;
    mix.resizeTracks();mix.move(4*voices,3);mix.put({73});mix.insertPart(false);
    mix.fork(4,false);mix.move(4*voices,3);mix.put({61});mix.commit();
    auto melody=mix.timeline(4);
    mix.resizeTracks(2);
    REQUIRE(mix.count()==4&&mix.timeline(3)==melody&&mix.cursor.x==3*voices&&mix.past.empty());
    while(mix.count()<maxTracks)mix.resizeTracks();
    mix.resizeTracks();REQUIRE(mix.count()==maxTracks);
    mix.move(1000,0);REQUIRE(mix.cursor.x==maxTracks*voices-1);
    REQUIRE(readGrid(storeGrid(mix)).timeline(3)==melody);
    while(mix.count()>1)mix.resizeTracks(0);
    mix.resizeTracks(0);mix.selectAll();
    REQUIRE(mix.count()==1&&mix.cursor.x==0&&readGrid(storeGrid(mix)).width()==voices);
    std::cout<<"Arrangement OK\n";
}
