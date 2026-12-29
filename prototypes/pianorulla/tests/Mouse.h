// SPDX-License-Identifier: GPL-3.0-or-later
// Gives a component the same events as a real mouse.
#pragma once
#include "../Source/Look.h"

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
}
