// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
namespace loimi::tracker {
struct WorkspaceBar {
    enum Item {file,save,song,loop,stop,tracker,roll,arrange,automation,audio,mixer,device,spaceMode,follow,write,rack,count};
    static constexpr int height=42,tracks=height+32,phrases=tracks+26,headings=phrases+22,
                         grid=headings+18,footer=32,row=21;
    static constexpr int rows(int h){return std::max(1,(h-grid-footer)/row);}
    struct Slot {int x,w;};
    std::array<Slot,count> buttons{};
    std::array<Slot,11> controls{};
    explicit WorkspaceBar(int width){
        // Identical geometry for painting and hit testing, including gaps between groups.
        int x=78;
        constexpr int widths[]={51,49,35,35,35,54,39,49,59,39,38,38,90,54,54,66};
        int extra=std::clamp((width-930)/int(count),0,28);
        for(int i=0;i<count;++i){
            if(i==song||i==tracker||i==mixer)x+=7;
            buttons[i]={x,widths[i]+extra};
            x+=buttons[i].w+3;
        }
        extra=std::min(extra,20);
        x=8;
        constexpr int sizes[]={104,104,89,95,77,52,49,29,97,29,63};
        for(int i=0;i<11;++i){
            if(i==4||i==7)x+=7;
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
