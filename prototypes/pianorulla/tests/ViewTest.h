// SPDX-License-Identifier: GPL-3.0-or-later
// Plays the work flow of docs/10 with mouse events only, then writes pictures of it.
#pragma once
#include "../Source/PianoRoll.h"
#include <iostream>

namespace loimi::roll {
struct Mouse {
    Component* target;
    Point<float> at,pressed;
    int button=ModifierKeys::leftButtonModifier;
    MouseEvent event(bool moved)const{
        const auto now=Time::getCurrentTime();
        return {Desktop::getInstance().getMainMouseSource(),at,ModifierKeys(button),MouseInputSource::defaultPressure,
            MouseInputSource::defaultOrientation,MouseInputSource::defaultRotation,MouseInputSource::defaultTiltX,
            MouseInputSource::defaultTiltY,target,target,now,pressed,now,1,moved};
    }
    void down(Point<float> p,int b=ModifierKeys::leftButtonModifier){button=b;at=pressed=p;target->mouseDown(event(false));}
    void move(Point<float> p){
        const auto start=at;
        for(int i=1;i<=8;++i){at=start+(p-start)*(i/8.f);target->mouseDrag(event(true));}
    }
    void up(){target->mouseUp(event(at!=pressed));}
    void drag(Point<float> a,Point<float> b){down(a);move(b);up();}
    void click(Point<float> p){down(p);up();}
};
template<class Preview> int viewTest(const File& dir){
    dir.createDirectory();
    String log;
    auto check=[&](bool ok,const String& what){
        log<<(ok?"OK      ":"FAILED  ")<<what<<newLine;
        if(!ok)throw std::runtime_error(what.toStdString());
    };
    int result=0;
    try{
        auto picture=[&](Component& c,const String& name){
            auto image=c.createComponentSnapshot(c.getLocalBounds());
            auto f=dir.getChildFile(name);f.deleteFile();
            FileOutputStream out(f);
            check(out.openedOk()&&PNGImageFormat().writeImageToStream(image,out),"picture "+name);
        };
        {
            Preview preview;
            preview.setSize(1480,760);
            auto& e=preview.editor;auto& v=e.view;auto& doc=preview.doc;
            Mouse m{&v,{},{}};
            auto at=[&](double t,int pitch){return Point<float>(float(v.xOf(t)),float(v.yOf(pitch)+v.rowHeight/2));};
            auto find=[&](int start,int pitch)->const Note*{
                for(auto& n:doc.notes())if(n.start==start&&n.pitch==pitch)return &n;
                return nullptr;
            };
            // Right button: opens around the pointer, a click picks, the tool stays.
            auto pick=[&](Tool t,bool byDrag){
                const auto p=v.roll.getCentre();
                m.down(p.toFloat(),ModifierKeys::rightButtonModifier);
                check(e.palette.isVisible(),"palette opens");
                const auto cell=e.palette.cellBounds(t).getCentre();
                if(byDrag)m.move((cell-v.getPosition()).toFloat());
                m.up();
                if(!byDrag){Mouse pm{&e.palette,{},{}};pm.click(cell.toFloat());}
                check(!e.palette.isVisible()&&v.tool==t,"palette picks "+toolName(t));
            };
            for(auto p:{v.roll.getTopLeft(),v.roll.getTopRight().translated(-1,0),v.lane.getBottomLeft().translated(0,-1),v.lane.getBottomRight().translated(-1,-1)}){
                m.down(p.toFloat(),ModifierKeys::rightButtonModifier);m.up();
                check(e.palette.isVisible()&&e.getLocalBounds().contains(e.palette.bounds()),"palette fits in the corner");
                e.palette.close();
            }
            // Zoom, scrolling and the grid never change notes.
            const auto before=doc.notes();
            for(int g:{1,beat,beat/3,beat/8,beat/4}){v.setGrid(g);v.zoomTime(1.7,500);v.zoomPitch(1.2,300);v.zoomTime(.6,900);}
            check(doc.notes()==before&&!doc.canUndo(),"grid and zoom keep timing");
            v.fit();v.setGrid(beat/4);

            // The off-grid note: a click alone does nothing, a copy keeps 513.
            pick(Tool::copy,true);
            m.click(at(257+250,72));check(doc.notes()==before,"a plain click changes nothing");
            m.drag(at(257+250,72),at(257+250+beat+20,72));
            check(find(1217,72)&&find(1217,72)->length==513&&find(257,72),"copy 257 -> 1217, length 513");
            v.undo();check(doc.notes()==before,"copy is one undo step");
            pick(Tool::select,false);
            m.click(at(257+250,72));v.duplicateSelected();
            check(find(1217,72)&&find(1217,72)->length==513,"duplicate 257 -> 1217");
            v.undo();
            m.drag(at(257+250,72),at(257+250+beat/4,73));
            check(find(497,73)&&find(497,73)->length==513,"move 257 -> 497");
            v.undo();

            // Draw a chord, stretch the middle note from both edges, move and copy it all.
            pick(Tool::draw,false);
            v.setGrid(beat/4);
            for(int p:{66,68,70})m.drag(at(8*beat+10,p),at(9*beat,p));
            auto* middle=find(8*beat,68);
            check(middle&&middle->length==beat&&find(8*beat,66)&&find(8*beat,70),"draw three notes to length");
            const auto id=middle->id;
            pick(Tool::select,true);
            m.drag(at(9*beat-3,68),at(9*beat+beat/2,68));
            check(find(8*beat,68)&&find(8*beat,68)->length==beat*3/2,"stretch the right edge");
            m.drag(at(8*beat+4,68),at(7*beat+beat/2,68));
            check(find(7*beat+beat/2,68)&&find(7*beat+beat/2,68)->length==2*beat&&find(7*beat+beat/2,68)->id==id,"stretch the left edge");
            m.drag(at(7*beat+100,71),at(9*beat+beat*3/4,65));
            check(v.selection.size()==3,"marquee selects the chord");
            m.drag(at(8*beat+beat/2,70),at(9*beat+beat/2,72));
            check(find(9*beat,72)&&find(9*beat,68)&&find(8*beat+beat/2,70),"move the chord");
            pick(Tool::copy,true);
            const auto count=doc.notes().size();
            m.drag(at(9*beat+beat/2,72),at(11*beat+beat/2,72));
            check(doc.notes().size()==count+3&&find(11*beat,72)&&find(9*beat,72)&&v.selection.size()==3,"copy the chord without modifier keys");

            // Velocity: a selected group moves together, otherwise one bar.
            pick(Tool::select,false);
            auto barOf=[&](std::uint64_t which){for(auto& b:v.bars())if(b.note.id==which)return b;return v.bars()[0];};
            auto b=barOf(find(11*beat,72)->id);
            const auto old=v.selected();
            m.drag({b.area.getCentreX(),b.area.getY()+3},{b.area.getCentreX(),b.area.getY()+33});
            const auto quiet=v.selected();
            check(quiet[0].velocity<old[0].velocity&&old[0].velocity-quiet[0].velocity==old[2].velocity-quiet[2].velocity,"group velocity");
            v.undo();check(v.selected()==old,"velocity is one undo step");
            v.redo();v.selection.clear();
            b=barOf(find(9*beat,68)->id);
            const int neighbour=find(9*beat,72)->velocity;
            m.drag({b.area.getCentreX(),b.area.getY()+3},{b.area.getCentreX(),float(v.lane.getBottom()-20)});
            check(find(9*beat,68)&&neighbour==find(9*beat,72)->velocity,"one bar of a chord");
            picture(preview,"pianorulla-1480x760.png");

            // Free timing and the eraser.
            v.setGrid(1);pick(Tool::draw,true);
            m.drag(at(13*beat+37,66),at(13*beat+411,66));
            const auto free=v.selected()[0];
            check(free.start%(beat/8)!=0&&std::abs(free.start-13*beat-37)<12,"free timing");
            pick(Tool::erase,true);
            const auto left=doc.notes().size();
            m.drag(at(11*beat+beat/2,73),at(11*beat+beat/2,67));
            check(doc.notes().size()==left-3,"sweep erases the chord");
            v.undo();check(doc.notes().size()==left,"erase is one undo step");
            while(doc.canUndo())v.undo();
            check(doc.notes()==before,"undo all");
            while(doc.canRedo())v.redo();
            check(doc.notes().size()==left-3,"redo all");

            m.down(v.roll.getCentre().toFloat(),ModifierKeys::rightButtonModifier);m.up();
            e.palette.hover(e.palette.cellBounds(Tool::draw).getCentre());
            picture(preview,"paletti.png");e.palette.close();
        }
        {
            Preview wide;wide.setSize(2700,1060);wide.editor.view.fit();
            picture(wide,"pianorulla-2700x1060.png");
            wide.setSize(1480,760);wide.show(true);wide.editor.view.fit();
            picture(wide,"saadot.png");
        }
        {
            Tuning t;t.grip=13;t.paletteShape=1;
            const auto back=Tuning::fromJson(t.toJson());
            check(back.grip==13&&back.paletteShape==1&&Tuning::fromJson("{\"grip\":999}").grip==20,"settings file");
        }
        log<<"View OK"<<newLine;
    }catch(const std::exception& e){log<<e.what()<<newLine;result=1;}
    dir.getChildFile("test.log").replaceWithText(log);
    std::cout<<log<<std::flush;
    return result;
}
}
