// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Source/Pattern.h"
#include <vector>
int main() {
    using namespace loimi;
    std::vector<Note> a,b,held;
    playPattern(0,false,[&](Note n){ a.push_back(n); });
    playPattern(0,true,[&](Note n){ b.push_back(n); });
    playPattern(1,false,[&](Note n){ held.push_back(n); });
    if(a.size()!=8 || b.size()!=8 || held.size()!=1) return 1;
    for(int i=0;i<8;i++){
        if(a[i].row!=4*i+1 || b[i].row!=a[i].row || a[i].pitch!=b[i].pitch
           || a[i].duration!=3 || b[i].duration!=1 || a[i].row+a[i].duration>rows) return 2;
    }
    if(held[0].row>=16 || held[0].row+held[0].duration<=16) return 3;
    if(localRow(1,16)!=16 || localRow(0,16)!=0) return 4;
    for(int i=0;i<100000;++i) if(localRow(0,i*16)!=0 || localRow(1,i*32)!=0) return 5;
    return 0;
}
