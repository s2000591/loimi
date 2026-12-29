// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Bench.h"

namespace loimi::tracker {
using Wave=te::WaveAudioClip;
inline auto timeAt(double s){return te::TimePosition::fromSeconds(s);}
inline auto duration(double s){return te::TimeDuration::fromSeconds(s);}
inline std::vector<Wave*> waves(te::AudioTrack& track){
    std::vector<Wave*> result;
    for(auto* c:track.getClips())if(auto* w=dynamic_cast<Wave*>(c))result.push_back(w);
    std::stable_sort(result.begin(),result.end(),[](auto* a,auto* b){
        return a->getPosition().getStart()<b->getPosition().getStart();
    });
    return result;
}
inline void prepareWave(Wave& w,const File& source){
    w.setAutoTempo(false);w.setAutoPitch(false);
    w.setSyncType(te::Clip::syncAbsolute);
    // Session::save may write to a different directory from the working edit.
    w.getSourceFileReference().setToFile(source,te::SourceFileReference::PathStyle::alwaysAbsolute,false);
}
inline Wave* addWave(te::AudioTrack& track,const File& f,double start,double offset=0,double length=0){
    juce::WavAudioFormat format;
    check(f.existsAsFile(),"Puuttuva WAV / "+f.getFullPathName());
    auto stream=f.createInputStream();
    check(stream!=nullptr,"WAV-tiedostoa ei voi lukea.");
    std::unique_ptr<juce::AudioFormatReader> r(format.createReaderFor(stream.release(),true));
    check(r&&r->numChannels>0&&r->numChannels<=2&&r->sampleRate>0,"Valitse mono- tai stereo-WAV.");
    double available=r->lengthInSamples/r->sampleRate-offset;
    if(length<=0)length=available;
    check(offset>=0&&start>=0&&length>=.001&&length<=available+.00001,"Virheellinen klipin pituus.");
    auto clip=te::insertWaveClip(track,f.getFileNameWithoutExtension(),f,
        {.time={timeAt(start),timeAt(start+length)},.offset=duration(offset)},te::DeleteExistingClips::no);
    check(clip!=nullptr,"WAV-tuonti epäonnistui.");
    prepareWave(*clip,f);
    clip->setPosition({.time={timeAt(start),timeAt(start+length)},.offset=duration(offset)});
    return clip.get();
}
inline void crop(Wave& w,double a,double b){
    auto p=w.getPosition();
    check(a>=0&&b-a>=.001&&b<=p.time.getLength().inSeconds()+1.e-6,"Valitse alue klipin sisältä.");
    w.setPosition({.time={p.getStart()+duration(a),p.getStart()+duration(b)},.offset=p.offset+duration(a)});
}
}
