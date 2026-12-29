// SPDX-License-Identifier: GPL-3.0-or-later
// Playhead and preview requests of docs/14, against a host that only writes down the calls.
#pragma once
#include "../Source/PianoRoll.h"
#include "Mouse.h"

namespace loimi::roll {
struct FakeHost {
    StringArray calls;
    int open=0,worst=0;
    void connect(RollView& v){
        v.onPreviewStart=[this](int pitch,int velocity){calls.add("+"+String(pitch)+":"+String(velocity));worst=std::max(worst,++open);};
        v.onPreviewStop=[this]{calls.add("-");--open;};
    }
    String take(){auto s=calls.joinIntoString(" ");calls.clear();return s;}
};
template<class Preview,class Check,class Picture> void playbackTest(Check check,Picture picture){
    FakeHost host;                          // outlives the editor, as a real host must
    Preview preview;preview.setSize(1480,760);
    auto& e=preview.editor;auto& v=e.view;auto& doc=preview.doc;
    v.fit();host.connect(v);
    Mouse m{&v,{},{}};
    auto at=[&](double t,int pitch){return Point<float>(float(v.xOf(t)),float(v.yOf(pitch)+v.rowHeight/2));};
    auto key=[&](int pitch){return Point<float>(20.f,at(0,pitch).y);};
    auto heard=[&](const String& expected,const String& what){
        const auto got=host.take();
        check(got==expected&&host.open==0,what+"  ["+got+"]");
    };
    const auto before=doc.notes();
    auto untouched=[&]{return doc.notes()==before&&!doc.canUndo()&&!doc.canRedo();};

    // Playhead: loop, stop and following change only the picture.
    v.selection={before[0].id};
    const auto chosen=v.selection;
    for(int loop=0;loop<3;++loop)for(double t=0;t<doc.length();t+=111.5)e.setPlayhead(t);
    check(untouched()&&v.selection==chosen&&v.getPlayhead().has_value(),"playhead changes no data");
    check(doc.notes()[1]==before[1]&&std::any_of(before.begin(),before.end(),[](const Note& n){return n.start==257&&n.length==513;}),"257 / 513 remain");
    v.selection.clear();
    v.beatWidth=400;v.left=0;v.resized();
    e.setPlayhead(0.);check(v.left==0,"following starts at the beginning");
    e.setPlayhead(9.*beat);
    check(v.left>0&&v.xOf(9*beat)>=v.roll.getX()&&v.xOf(9*beat)<v.roll.getRight(),"following turns the page");
    e.setPlayhead(10.);check(v.left==0,"loop returns to the beginning");
    v.setFollow(false);e.setPlayhead(9.*beat);check(v.left==0,"no following, no scrolling");
    e.setPlayhead(10.);v.setFollow(true);
    m.down(at(beat,69));m.move(at(beat+400,66));e.setPlayhead(9.*beat);
    check(v.left==0,"no scrolling during a drag");
    m.up();e.setPlayhead(9.*beat+1);check(v.left>0,"following continues after the drag");
    e.setPlayhead({});check(!v.getPlayhead(),"stop hides the playhead");
    preview.setPlaying(true);check(v.getPlayhead().has_value(),"test transport starts");
    preview.setPlaying(false);check(!v.getPlayhead(),"test transport stops");
    check(untouched(),"playback leaves nothing to undo");
    v.fit();heard("","playback and marquee are silent");

    // Keys, also dragging over them and letting go far outside the window.
    m.click(key(60));heard("+60:100 -","key press");
    m.down(key(60));m.move(key(62));m.up();heard("+60:100 - +61:100 - +62:100 -","dragging over keys");
    m.down(key(60));m.move({-900.f,key(60).y});m.up();heard("+60:100 -","release outside the window");

    // Drawing and moving.
    v.setTool(Tool::draw);
    m.drag(at(8*beat+10,68),at(10*beat,68));heard("+68:100 -","drawing sounds once");
    v.setTool(Tool::select);
    m.drag(at(9*beat,68),at(10*beat,68));heard("+68:100 -","sideways move sounds once");
    m.drag(at(10*beat,68),at(10*beat,70));heard("+68:100 - +69:100 - +70:100 -","pitch change ends the old note first");
    m.click(at(10*beat,70));heard("","selecting is silent");
    v.tuning.tapPreview=1;m.click(at(10*beat,70));heard("+70:100 -","tap is heard when asked for");v.tuning.tapPreview=0;
    v.selection.clear();
    for(auto& n:doc.notes())if(n.start==0)v.selection.insert(n.id);
    m.drag(at(beat,64),at(beat,65));heard("+64:84 - +65:84 -","only the grabbed note of a group");
    v.setTool(Tool::copy);m.drag(at(beat,65),at(2*beat,65));heard("+65:84 -","copying");
    v.undo();v.undo();

    // Everything else is silent.
    v.setTool(Tool::select);
    m.drag(at(3*beat+beat/2-4,67),at(3*beat,67));
    v.setTool(Tool::erase);m.drag(at(beat,69),at(beat,55));
    m.down(at(beat,66),ModifierKeys::rightButtonModifier);m.up();e.palette.close();
    m.down(at(beat,66),ModifierKeys::middleButtonModifier);m.move(at(2*beat,60));m.up();
    m.drag({float(v.xOf(beat)),float(v.ruler.getCentreY())},{float(v.xOf(2*beat)),float(v.ruler.getCentreY()+20)});
    m.drag({float(v.xOf(0)+4),float(v.lane.getY()+40)},{float(v.xOf(0)+4),float(v.lane.getY()+80)});
    v.zoomTime(1.5,500);v.zoomPitch(1.2,300);v.fit();
    heard("","stretch, eraser, palette, pan, zoom and velocity are silent");

    // Interruptions: the sound ends at once, an unfinished drag leaves no edit.
    v.setTool(Tool::select);
    while(doc.canUndo())v.undo();
    check(doc.notes()==before,"back to the start");
    auto interrupted=[&](const String& what,bool dropsDrag,auto action){
        const bool redo=doc.canRedo();
        m.down(at(beat,64));m.move(at(beat,65));
        check(host.open==1,"sounding before "+what);
        action();check(host.open==0,"silent after "+what);
        m.move(at(beat,66));check(host.open==0,"stays silent after "+what);
        m.up();heard("+64:84 - +65:84 -",what);
        if(dropsDrag)check(doc.notes()==before&&!doc.canUndo()&&doc.canRedo()==redo&&v.drag==RollView::Drag::none,what+" leaves no edit");
        else{v.undo();check(doc.notes()==before,what+" keeps the drag as one edit");}
    };
    interrupted("host cancel",true,[&]{e.cancel();});
    interrupted("Esc",true,[&]{v.keyPressed(KeyPress(KeyPress::escapeKey));});
    interrupted("lost focus",false,[&]{v.focusLost(Component::focusChangedDirectly);});
    // Hiding is noticed only on the screen, so these need a real window.
    preview.addToDesktop(0);preview.setVisible(true);
    check(v.isShowing(),"editor is on the screen");
    interrupted("hidden parent",true,[&]{preview.setVisible(false);});
    preview.setVisible(true);
    interrupted("hidden editor",true,[&]{e.setVisible(false);});
    e.setVisible(true);
    interrupted("removed from its parent",true,[&]{preview.removeChildComponent(&e);});
    preview.addAndMakeVisible(e);preview.resized();
    preview.removeFromDesktop();
    m.down(at(beat,64));m.move(at(beat,65));m.down(at(beat,64));m.up();
    heard("+64:84 - +65:84 -","a lost release does not leave a note on");

    check(host.worst==1,"never two notes at once");
    {
        FakeHost last;MemoryDocument d;
        {
            PianoRoll closing(d);closing.setSize(1120,500);last.connect(closing.view);
            Mouse k{&closing.view,{},{}};k.down({20.f,200.f});
            check(last.open==1,"sounding before closing");
        }
        check(last.open==0,"closing the editor ends the note");
    }

    v.fit();v.setGrid(beat/4);
    e.toBack();
    e.setPlayhead(5.*beat+300);picture(preview,"soittokohta.png");
    preview.setSize(1120,500);v.fit();e.setPlayhead(5.*beat+300);
    check(v.roll.getHeight()>=200&&v.rowHeight>=14&&e.getLocalBounds().contains(v.getBounds()),"1120 x 500 leaves room for notes");
    picture(preview,"pianorulla-1120x500.png");
}
}
