// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
#include <bit>
namespace loimi::tracker {
struct PhraseInfo {
    int count=0,lo=128,hi=-1;
    std::string notes,chords;
    static std::string pitch(int n){
        static const char* names[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
        return names[n%12];
    }
    static std::string chord(unsigned mask,int bottom){
        struct Shape{unsigned bits;const char* suffix;};
        constexpr Shape shapes[]={{145,""},{137,"m"},{2193,"maj7"},{1169,"7"},{1161,"m7"},{73,"dim"},{161,"sus4"},{133,"sus2"}};
        for(int i=0;i<12;++i){
            int root=(bottom+i)%12;
            unsigned shape=((mask|(mask<<12))>>root)&4095u;
            for(auto s:shapes)if(shape==s.bits)return pitch(root)+s.suffix;
        }
        return {};
    }
    explicit PhraseInfo(const Phrase& p,int rows){
        unsigned all=0;
        std::string last;
        for(int r=0;r<rows;++r){
            unsigned mask=0;int low=128;
            auto add=[&](const Tone& n){
                if(n.note<0)return;
                ++count;low=std::min(low,n.note);hi=std::max(hi,n.note);lo=std::min(lo,n.note);
                mask|=1u<<(n.note%12);
            };
            for(auto& lane:p.data){add(lane[r]);for(auto& n:lane[r].extra)add(n);}
            all|=mask;
            if(std::popcount(mask)>=3){
                auto c=chord(mask,low);
                if(!c.empty()&&c!=last){if(!chords.empty())chords+="  ";chords+=c;last=c;}
            }
        }
        for(int i=0;i<12;++i)if(all&(1u<<i)){if(!notes.empty())notes+=" ";notes+=pitch(i);}
    }
};
inline std::shared_ptr<const Phrase> forTarget(const Phrase& p,bool reroute){
    auto copy=std::make_shared<Phrase>(p);
    copy->star=false;
    if(reroute)for(auto& lane:copy->data)for(auto& c:lane){
        c.instrument=-1;
        for(auto& n:c.extra)n.instrument=-1;
    }
    return copy;
}
}
