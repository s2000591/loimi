// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Arrangement.h"
#include "../Source/RollDocument.h"
#include <iostream>
using namespace loimi;
using namespace loimi::tracker;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"Line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    using Row=Meter::Row;
    for(int y=0;y<128;++y)REQUIRE(Meter{}.at(y)==(y%16==0?Row::bar:y%4==0?Row::beat:Row::plain));
    const Meter buleria{{6,6,4,4,4}};
    REQUIRE(buleria.bar()==24&&buleria.shortest()==4&&buleria.name()=="Bulería 12/8");
    for(int y=0;y<72;++y){
        const int r=y%24;
        REQUIRE(buleria.at(y)==(r==0?Row::bar:r==6||r==12||r==16||r==20?Row::beat:Row::plain));
    }
    for(auto& p:Meter::presets()){auto m=Meter::make(p.rows);REQUIRE(m&&m->name()==p.name&&Meter::parse(m->rows())==m);}
    REQUIRE(Meter::parse("4+4+4+4")==Meter{}&&Meter::parse(" 4 + 4 + 6 ")->bar()==14);
    for(const char* bad:{"","+","4+","4++4","4 4","0+4","-4","3/4","abc","129","64+65","99999999999999"})REQUIRE(!Meter::parse(bad));

    Grid g;g.move(0,0);g.put({60});g.commit();
    auto notes=g.timelines();
    REQUIRE(storeGrid(g).starts_with("L6 "));
    REQUIRE(!g.setMeter(0,0,{})&&!g.setMeter(0,1,buleria));
    const auto steps=g.past.size();
    REQUIRE(g.setMeter(0,0,buleria)&&g.past.size()==steps+1);
    REQUIRE(g.timelines()==notes&&g.song.length==64);
    RollDocument roll(g,0);REQUIRE(roll.meter()==buleria);
    auto saved=storeGrid(g);REQUIRE(saved.starts_with("L9 "));
    auto loaded=readGrid(saved);
    REQUIRE(loaded.order[0].meter==buleria&&storeGrid(loaded)==saved&&loaded.timelines()==notes);
    for(size_t n=0;n<80;++n){try{readGrid(saved.substr(0,n));return 2;}catch(const std::runtime_error&){}}
    g.undo();REQUIRE(g.order[0].meter==Meter{}&&storeGrid(g).starts_with("L6 "));
    g.undo(true);REQUIRE(g.order[0].meter==buleria);

    g.length(48);REQUIRE(g.insertPart(false)&&g.order[1].meter==buleria);
    REQUIRE(g.setMeter(1,1,{}));g.length(40);g.commit();
    REQUIRE((g.bars(0)==std::vector<int>{0,24,48,64,80}));
    REQUIRE((g.bars(100)==std::vector<int>{0,24,48,64,80,88}));
    REQUIRE(g.barCount(0,1)==4.5);
    REQUIRE(g.setMeter(0,1,Meter{{4,4,4}})&&g.order[0].meter==g.order[1].meter);
    std::cout<<"Meter OK\n";
}
