// SPDX-License-Identifier: GPL-3.0-or-later
// The right button tool palette. It opens around the pointer, so every tool is equally near.
#pragma once
#include "Look.h"
#include "Tuning.h"

namespace loimi::roll {
// Covers the whole editor while open: a press anywhere outside the tools closes it.
struct Palette final:Component {
    std::function<void(Tool)> onPick;
    std::function<void(Point<int>)> onReopen;
    Tool current=Tool::select;
    std::optional<Tool> hot;
    Palette(){setVisible(false);setWantsKeyboardFocus(false);setMouseClickGrabsKeyboardFocus(false);}

    void open(Point<int> at,Tool tool,const Tuning& t){
        current=tool;hot.reset();cell=t.paletteCell;byDrag=t.paletteDrag!=0;opened=at;
        columns=t.paletteShape==0?2:t.paletteShape==1?4:1;
        const int rows=4/columns;
        box=juce::Rectangle<int>(columns*cell,rows*cell).withCentre(at);
        box=box.constrainedWithin(getLocalBounds().reduced(margin+2));
        setVisible(true);toFront(false);repaint();
    }
    void close(){setVisible(false);hot.reset();}
    juce::Rectangle<int> bounds()const{return box.expanded(margin);}
    juce::Rectangle<int> cellBounds(Tool t)const{
        return {box.getX()+int(t)%columns*cell,box.getY()+int(t)/columns*cell,cell,cell};
    }
    std::optional<Tool> toolAt(Point<int> p)const{
        for(auto t:tools)if(cellBounds(t).contains(p))return t;
        return {};
    }
    void hover(Point<int> p){
        const auto next=farEnough(p)?toolAt(p):std::nullopt;
        if(next!=hot){hot=next;repaint();}
    }
    // The right button that opened the palette was let go.
    void released(Point<int> p){
        if(byDrag&&farEnough(p)){if(auto t=toolAt(p))pick(*t);}
    }
    void mouseMove(const MouseEvent& e)override{hover(e.getPosition());}
    void mouseDown(const MouseEvent& e)override{
        if(auto t=toolAt(e.getPosition()))pick(*t);
        else if(!bounds().contains(e.getPosition())){
            close();
            if(e.mods.isRightButtonDown()&&onReopen)onReopen(e.getPosition());
        }
    }
    void mouseDrag(const MouseEvent& e)override{if(isVisible())hover(e.getPosition());}
    void mouseUp(const MouseEvent& e)override{if(isVisible())released(e.getPosition());}
    void mouseWheelMove(const MouseEvent&,const MouseWheelDetails&)override{close();}
    void paint(Graphics& g)override{
        g.setColour(Colours::black.withAlpha(.35f));g.fillRect(bounds().translated(3,4));
        g.setColour(colour::panel);g.fillRect(bounds());
        g.setColour(colour::barLine);g.drawRect(bounds());
        for(auto t:tools){
            const auto r=cellBounds(t);
            const bool active=t==current,over=hot==t;
            if(active||over){g.setColour(active?colour::mint:colour::button.brighter(.3f));g.fillRect(r.reduced(1));}
            if(over){g.setColour(colour::paper);g.drawRect(r.reduced(1),2);}
            drawIcon(g,t,r.toFloat().withSizeKeepingCentre(cell*.6f,cell*.6f),active?colour::ink:colour::paper);
        }
    }
private:
    static constexpr int margin=3;
    juce::Rectangle<int> box;
    Point<int> opened;
    int cell=40,columns=2;
    bool byDrag=true;
    bool farEnough(Point<int> p)const{return p.getDistanceFrom(opened)>=6;}
    void pick(Tool t){close();if(onPick)onPick(t);}
};
}
