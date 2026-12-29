// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
namespace loimi::tracker {
struct WorkspaceBar {
    enum Item {file,save,song,loop,stop,tracker,roll,arrange,automation,audio,mixer,device,count};
    static constexpr int height=42,tracks=height+32,phrases=tracks+26,headings=phrases+22,
                         grid=headings+18,footer=32,row=21;
    static constexpr int rows(int h){return std::max(1,(h-grid-footer)/row);}
    struct Slot {int x,w;};
    std::array<Slot,count> buttons{};
    std::array<Slot,12> controls{};
    explicit WorkspaceBar(int width){
        // Identical geometry for painting and hit testing, including gaps between groups.
        int x=78;
        constexpr int widths[]={67,70,65,61,55,72,61,69,87,63,61,54};
        int extra=std::clamp((width-930)/count,0,20);
        for(int i=0;i<count;++i){
            if(i==song||i==tracker||i==mixer)x+=7;
            buttons[i]={x,widths[i]+extra};
            x+=buttons[i].w+3;
        }
        x=8;
        constexpr int sizes[]={105,105,90,96,75,78,54,51,30,99,30,49};
        for(int i=0;i<12;++i){
            if(i==4||i==8)x+=7;
            controls[i]={x,sizes[i]+extra};
            x+=controls[i].w+3;
        }
    }
    template<class Slots> static int hit(const Slots& slots,int x){
        for(int i=0;i<int(slots.size());++i)if(x>=slots[i].x&&x<slots[i].x+slots[i].w)return i;
        return -1;
    }
};
}
