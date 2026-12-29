// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Core.h"
#include <iostream>
#include <stdexcept>
using namespace loimi::roll;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
int main(){
    try{
        MemoryDocument d;
        d.add(257,513,60);
        const auto original=d.notes()[0];
        // The copy a quarter later keeps the timing that lies between the grid lines.
        auto copy=moveNotes({original},duplicateDistance({original}),0,d.length(),128);
        copy[0].id=d.nextId();
        d.apply({"Kopio",{},copy});
        check(d.notes().size()==2&&d.notes()[1].start==1217&&d.notes()[1].length==513,"off-grid copy");
        d.undo();check(d.notes()==Notes{original}&&!d.canUndo(),"undo copy");
        d.redo();check(d.notes()[1]==copy[0]&&!d.canRedo(),"redo copy");
        d.undo();
        auto row=moveNotes({original},trackerRow,0,d.length(),128);
        check(row[0].start==497&&row[0].length==513,"move one tracker row");
        d.apply({"Siirto",{original},row});check(!d.canRedo(),"a new edit clears redo");
        d.apply({"Tyhjä",row,row});d.undo();check(d.notes()==Notes{original},"empty edits are not remembered");

        // A group stops at the borders without losing its shape.
        const Notes group{{1,100,240,3,100},{2,340,240,7,100}};
        auto low=moveNotes(group,-5000,-50,15360,128);
        check(low[0].start==0&&low[1].start==240&&low[0].pitch==0&&low[1].pitch==4,"group lower border");
        auto high=moveNotes(group,99999,500,15360,128);
        check(high[1].start==15359&&high[0].start==15119&&high[1].pitch==127&&high[0].pitch==123,"group upper border");

        const Notes one{{1,480,480,60,100}};
        check(resizeNotes(one,-240,true,240)[0]==Note{1,240,720,60,100},"left edge keeps the end");
        check(resizeNotes(one,900,true,240)[0]==Note{1,720,240,60,100},"left edge minimum");
        check(resizeNotes(one,-900,false,240)[0]==Note{1,480,240,60,100},"right edge minimum");
        check(resizeNotes(one,-900,true,240)[0]==Note{1,0,960,60,100},"left edge stops at zero");
        const Notes small{{1,0,50,60,100}};
        check(resizeNotes(small,-1,false,240)[0]==small[0],"minimum does not stretch a short note");
        check(floorTo(-1,240)==-240&&roundTo(-119,240)==0&&roundTo(257,240)==240&&roundTo(257,1)==257,"grid");

        Scale nineteen;
        nineteen.names.assign(19,"x");nineteen.dark.assign(19,false);
        check(nineteen.isRoot(38)&&nineteen.name(38)=="x2"&&Scale{}.name(60)=="C-5","scale rows");
    }catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}
    std::cout<<"Core OK\n";
}
