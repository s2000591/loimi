// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Bench.h"
#include "Envelope.h"
namespace loimi::tracker {
using Parameter=te::AutomatableParameter;

// Tracktion stores plugin curves in seconds. Loimi presents musical pulses.
inline Envelope readEnvelope(Parameter& p,int bpm){
    auto& curve=p.getCurve();
    Envelope e;
    e.bypass=bool(curve.bypass.get());
    for(int j=0;j<curve.getNumPoints();++j)
        e.put({Envelope::tickAt(curve.getPointTime(j).inSeconds(),bpm),
               p.valueRange.convertTo0to1(curve.getPointValue(j))});
    return e;
}
inline String nativeId(Parameter& p){
    // This Tracktion version keys hosted VST3 parameters by their JUCE
    // index. Keep the VST3 ID too, so a reordered plug-in cannot play the
    // curve on an unrelated knob without warning.
    if(auto* plugin=dynamic_cast<te::ExternalPlugin*>(p.getPlugin()))
        if(auto* instance=plugin->getAudioPluginInstance()){
            int ix=p.paramID.getIntValue();
            if(p.paramID==String(ix)&&ix>=0&&ix<instance->getParameters().size())
                if(auto* hosted=dynamic_cast<juce::HostedAudioProcessorParameter*>(instance->getParameters()[ix]))
                    return hosted->getParameterID();
        }
    return {};
}
inline void writeEnvelope(Parameter& p,const Envelope& e,int bpm){
    auto& c=p.getCurve();
    c.clear(nullptr);
    for(auto k:e.points){
        auto t=te::TimePosition::fromSeconds(Envelope::seconds(k.tick,bpm));
        c.addPoint(t,p.valueRange.convertFrom0to1(k.level),0.f,nullptr);
    }
    c.bypass=e.bypass&&!e.points.empty();
    if(auto id=nativeId(p);id.isNotEmpty())c.state.setProperty("loimiVstId",id,nullptr);
    p.curveHasChanged();
    p.updateStream();
    p.updateToFollowCurve(p.getEdit().getTransport().getPosition());
}
inline void prepareAutomation(Parameter& p){
    const auto id=p.getCurve().state.getProperty("loimiVstId").toString();
    check(id.isEmpty()||id==nativeId(p),"VST3 parameter ID changed: "+p.getPluginAndParamName());
    p.updateStream();
}
}
