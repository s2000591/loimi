// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
namespace loimi::tracker {
// Tracktion owns the disk writer, hardware latency compensation and clip creation.
struct WaveCapture {
    Session& s;
    int index;
    std::vector<Wave*> existing;
    bool started=false;
    explicit WaveCapture(Session& session,int i):s(session),index(i),existing(s.audio(i)){}
    void disarm(){
        for(auto* input:s.edit().getAllInputDevices())
            for(auto id:input->getTargets()){
                input->setRecordingEnabled(id,false);
                if(input->getInputDevice().getDeviceType()==te::InputDevice::waveDevice){
                    auto result=input->removeTarget(id,&s.edit().getUndoManager());
                    juce::ignoreUnused(result);
                }
            }
    }
    void start(const String& id,double at){
        auto& t=s.transport();
        t.stop(false,false);s.sync();t.ensureContextAllocated();disarm();
        bool armed=false;
        for(auto* instance:s.edit().getAllInputDevices()){
            auto& in=instance->getInputDevice();
            if(in.getDeviceType()!=te::InputDevice::waveDevice||in.getDeviceID()!=id)continue;
            auto& wave=dynamic_cast<te::WaveInputDevice&>(in);
            wave.setMonitorMode(te::InputDevice::MonitorMode::off);
            wave.setMergeMode(te::WaveInputDevice::getMergeModes()[0]);
            wave.setOutputFormat(juce::WavAudioFormat().getFormatName());
            wave.setFilenameMask("%projectdir%/Loimi-%track%-%date%-%time%-%take%");
            auto trackID=s.track(index).itemID;
            auto target=instance->setTarget(trackID,true,&s.edit().getUndoManager(),0);
            check(bool(target),"Äänitulon reititys epäonnistui.");
            instance->setRecordingEnabled(trackID,true);
            armed=true;break;
        }
        check(armed,"Valitse aktiivinen äänitulo laiteasetuksista.");
        s.edit().restartPlayback();
        t.looping=false;t.setPosition(timeAt(at));
        started=true;t.record(false);
    }
    Wave* finish(bool discard){
        if(!started)return nullptr;
        started=false;s.transport().stop(discard,false);disarm();
        Wave* result=nullptr;
        for(auto* w:s.audio(index))if(std::find(existing.begin(),existing.end(),w)==existing.end()){
            if(discard){w->removeFromParent();continue;}
            prepareWave(*w,w->getOriginalFile());result=w;
        }
        return result;
    }
    ~WaveCapture(){if(started)finish(false);}
};
}
