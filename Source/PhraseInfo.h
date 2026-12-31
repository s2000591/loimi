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
    static bool routed(const Tone& n,int tracksAvailable){
        return n.instrument>=-1&&n.instrument<tracksAvailable;
    }
    static int shifted(const Tone& n,int semitones){
        return std::clamp(n.note+semitones,0,127);
    }
    static PhraseInfo clip(const State& grid,int part,int track){
        auto& section=grid.order[part];
        auto& phrase=*grid.bank[track][section.ids[track]];
        int rows=grid.clipRows(part,track);
        return PhraseInfo(phrase,phrase.loop?std::min(rows,phrase.loop):rows,
                          section.places[track].semitones,grid.count(),!grid.labels[track].drums);
    }
    explicit PhraseInfo(const Phrase& p,int rows,int semitones=0,int tracksAvailable=0,bool melodic=true){
        unsigned all=0;
        std::array<unsigned,capacity> masks{};
        std::array<int,capacity> lows;
        lows.fill(128);
        auto add=[&](const Tone& n,int row){
            if(n.note<0)return;
            int pitchNumber=shifted(n,semitones);
            ++count;
            hi=std::max(hi,pitchNumber);lo=std::min(lo,pitchNumber);
            lows[row]=std::min(lows[row],pitchNumber);
            masks[row]|=1u<<(pitchNumber%12);
        };
        for(auto& lane:p.data){
            if(tracksAvailable){
                visitLane(lane,rows,[&](const Tone& n,int row,int,int,int){
                    if(routed(n,tracksAvailable))add(n,row);
                });
            }else{
                // The phrase browser also lists notes that can be rerouted on import.
                for(int r=0;r<rows;++r){
                    add(lane[r],r);
                    for(auto& extra:lane[r].extra)add(extra,r);
                }
            }
        }
        if(!melodic)return;
        std::string last;
        for(int r=0;r<rows;++r){
            auto mask=masks[r];
            int low=lows[r];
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
