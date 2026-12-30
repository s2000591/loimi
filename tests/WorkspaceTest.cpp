// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/WorkspaceBar.h"
#include <iostream>
using B=loimi::tracker::WorkspaceBar;
static_assert(B::rows(760)==28);
static_assert(B::rows(580)>=18);
int main(){
    for(int w=930;w<=5000;++w){
        B bar(w);
        auto verify=[&](const auto& slots){
            int id=0;
            for(auto [x,width]:slots){
                if(x+width>w||B::hit(slots,x)!=id||B::hit(slots,x+width-1)!=id||B::hit(slots,x-1)!=-1){
                    std::cerr<<w<<" px, item "<<id<<" ends at "<<x+width<<'\n';return 1;
                }
                ++id;
            }
            return 0;
        };
        if(verify(bar.buttons)||verify(bar.controls))return 1;
    }
    std::cout<<"Workspace hit tests 930-5000 px and laptop row count OK\n";
}
