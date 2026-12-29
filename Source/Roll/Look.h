// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace loimi::roll {
using namespace juce;
inline String tr(const char* s){return String::fromUTF8(s);}
namespace colour {
    // Same palette as the tracker.
    const Colour ink(0xff141e24),paper(0xfff1ecda),muted(0xff9cb0b9),mint(0xff83ddbb),amber(0xfff5bc76),
        panel(0xff213037),button(0xff2b3c44),rowLight(0xff26363e),rowDark(0xff1c292f),
        line(0xff31434b),beatLine(0xff465b65),barLine(0xff71868f);
}
enum class Tool{select,draw,erase,copy};
constexpr std::array<Tool,4> tools{Tool::select,Tool::draw,Tool::erase,Tool::copy};
inline String toolName(Tool t){
    constexpr const char* names[]{"Valinta","Kynä","Kumi","Kopio"};
    return tr(names[int(t)]);
}
// Drawn in a 24 x 24 box.
inline Path toolIcon(Tool t){
    Path p;
    switch(t){
        case Tool::select:
            p.startNewSubPath(6,2);p.lineTo(6,20);p.lineTo(10.5f,16);p.lineTo(13.5f,22);
            p.lineTo(16.3f,20.6f);p.lineTo(13.4f,14.8f);p.lineTo(19,14.2f);p.closeSubPath();break;
        case Tool::draw:
            p.startNewSubPath(2,22);p.lineTo(4,15.5f);p.lineTo(8.5f,20);p.closeSubPath();
            p.startNewSubPath(5.2f,14.2f);p.lineTo(15,4.4f);p.lineTo(19.6f,9);p.lineTo(9.8f,18.8f);p.closeSubPath();
            p.startNewSubPath(16.2f,3.2f);p.lineTo(18,1.6f);p.lineTo(22.4f,6);p.lineTo(20.8f,7.8f);p.closeSubPath();break;
        case Tool::erase:
            p.startNewSubPath(9.2f,7.4f);p.lineTo(14.4f,2.2f);p.lineTo(22,9.8f);p.lineTo(16.8f,15);p.closeSubPath();
            p.startNewSubPath(8,8.6f);p.lineTo(15.6f,16.2f);p.lineTo(11.8f,20);p.lineTo(7,20);p.lineTo(2.2f,14.4f);p.closeSubPath();
            p.addRectangle(2.f,21.4f,20.f,1.6f);break;
        case Tool::copy:
            p.addRoundedRectangle(2.f,4.f,13.f,6.f,1.5f);p.addRoundedRectangle(9.f,14.f,13.f,6.f,1.5f);
            p.addRectangle(4.5f,12.f,1.6f,6.f);p.addRectangle(4.5f,16.4f,3.f,1.6f);break;
    }
    return p;
}
inline void drawIcon(Graphics& g,Tool t,juce::Rectangle<float> box,Colour c){
    g.setColour(c);
    g.fillPath(toolIcon(t),AffineTransform::scale(box.getWidth()/24.f).translated(box.getX(),box.getY()));
}
inline MouseCursor toolCursor(Tool t){
    if(t==Tool::select)return MouseCursor::NormalCursor;
    static std::array<MouseCursor,4> made;
    static std::array<bool,4> ready{};
    const auto i=size_t(t);
    if(!ready[i]){
        constexpr float scale=2.f;
        Image image(Image::ARGB,56,56,true);
        Graphics g(image);
        auto shape=toolIcon(t);
        shape.applyTransform(AffineTransform::scale(scale).translated(4,4));
        g.setColour(Colours::black);g.strokePath(shape,PathStrokeType(5.f));
        g.setColour(colour::paper);g.fillPath(shape);
        const Point<int> tip=t==Tool::draw?Point<int>{4,24}:t==Tool::erase?Point<int>{4,18}:Point<int>{5,8};
        made[i]=MouseCursor(ScaledImage(image,scale),tip);
        ready[i]=true;
    }
    return made[i];
}
struct FlatButton final:Button {
    std::optional<Tool> icon;
    bool on=false;
    FlatButton(const String& text,std::function<void()> action,std::optional<Tool> i={}):Button(text),icon(i){
        onClick=std::move(action);setWantsKeyboardFocus(false);setMouseClickGrabsKeyboardFocus(false);
    }
    void paintButton(Graphics& g,bool over,bool down)override{
        auto fill=on?colour::mint:colour::button;
        if(isEnabled()&&(over||down))fill=fill.brighter(down?.25f:.12f);
        g.setColour(fill);g.fillRect(getLocalBounds());
        const auto text=on?colour::ink:isEnabled()?colour::paper:colour::muted.withAlpha(.45f);
        auto area=getLocalBounds();
        if(icon){
            drawIcon(g,*icon,area.removeFromLeft(34).withSizeKeepingCentre(20,20).toFloat(),text);
            area.removeFromRight(6);
        }
        g.setColour(text);g.setFont(FontOptions(15.f,Font::bold));
        g.drawText(getName(),area,icon?Justification::centredLeft:Justification::centred,true);
    }
};
}
