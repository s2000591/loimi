// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
#include "MidiTake.h"
namespace loimi::tracker {
using MidiPort=std::shared_ptr<te::PhysicalMidiInputDevice>;
inline std::vector<MidiPort> physicalPorts(te::Engine& engine){
    std::vector<MidiPort> result;
    for(auto& dev:engine.getDeviceManager().getMidiInDevices())
        if(auto port=std::dynamic_pointer_cast<te::PhysicalMidiInputDevice>(dev))
            result.push_back(port);
    return result;
}

// Tracktion serialises the callbacks for a physical input. Only one port
// writes this ring. Drain and edit the grid exclusively on the UI thread.
struct MidiInbox final:te::PhysicalMidiInputDevice::Listener {
    struct Packet {double streamTime;int status,key,value;};
    static constexpr int capacity=4096;
    std::array<Packet,capacity> data{};
    juce::AbstractFifo fifo{capacity};
    std::atomic<bool> overflow{false};
    MidiPort device;
    void listen(MidiPort p){
        detach();device=std::move(p);
        device->addListener(this);
    }
    void detach(){
        if(device){device->removeListener(this);device.reset();}
    }
    ~MidiInbox()override{detach();}
    void handleIncomingMidiMessage(const juce::MidiMessage& msg)override{
        if(msg.getRawDataSize()<3)return;
        if(!msg.isNoteOnOrOff()&&!(msg.isController()&&
              (msg.getControllerNumber()==64||msg.getControllerNumber()>=120)))return;
        if(!device||!device->isChannelAllowed(msg.getChannel()))return;
        if(msg.isNoteOnOrOff()){
            const auto range=device->getNoteFilterRange();
            if(msg.getNoteNumber()<range.startNote||msg.getNoteNumber()>=range.endNote)return;
        }
        // Match Tracktion's wall-clock -> stream time conversion without
        // dereferencing a playback context on a device callback thread.
        double time=juce::Time::getMillisecondCounterHiRes()*.001+device->getAdjustSecs();
        auto raw=msg.getRawData();
        push({time,raw[0],raw[1],raw[2]});
    }
    void push(Packet packet){
        auto slot=fifo.write(1);
        if(slot.blockSize1)data[slot.startIndex1]=packet;
        else overflow.store(true);
    }
    template<class Convert> void drain(MidiTake& take,Convert toTick){
        auto pending=fifo.read(fifo.getNumReady());
        pending.forEach([&](int i){
            const auto& p=data[i];
            take.input(toTick(p.streamTime),p.status,p.key,p.value);
        });
    }
};

struct MidiRecording {
    Session& s;
    const int track;
    const int bpm;
    MidiTake take;
    MidiInbox inbox;
    const double start;
    const bool oldClick,oldOnly;
    bool closed=false;
    int progress=0;
    MidiRecording(Session& session,int index,MidiPort port,bool lead,bool click)
        :s(session),track(index),bpm(s.grid.song.bpm),take(std::min(s.grid.loopLength(index),s.grid.clipRows(s.grid.part,index))*rowTicks),
         start(s.grid.song.seconds(s.grid.startRow(s.grid.part,index)+(lead?std::min(s.grid.loopLength(index),s.grid.clipRows(s.grid.part,index)):0))),
         oldClick(s.edit().clickTrackEnabled.get()),oldOnly(s.edit().clickTrackRecordingOnly.get()){
        s.sync();
        auto& transport=s.transport();
        auto time=[&](int rows){return te::TimePosition::fromSeconds(s.grid.song.seconds(rows));};
        int first=s.grid.startRow(s.grid.part,index);
        transport.setLoopRange({time(first),time(first+take.length/rowTicks)});
        transport.looping=true;
        transport.setPosition(time(first));
        s.edit().clickTrackRecordingOnly=false;
        s.edit().clickTrackEnabled=click;
        progress=lead?-take.length:0;
        inbox.listen(std::move(port));
        transport.play(false);
    }
    bool pump(){
        auto* ctx=s.transport().getCurrentPlaybackContext();
        if(!ctx||!s.transport().isPlaying())return false;
        auto ticks=[&](te::TimePosition t){return MidiTake::tick(t.inSeconds(),start,bpm);};
        inbox.drain(take,[&](double stream){return ticks(ctx->globalStreamTimeToEditTimeUnlooped(stream));});
        progress=std::max(progress,ticks(ctx->getUnloopedPosition()));
        return progress<take.length&&!inbox.overflow.load();
    }
    void close(){
        if(closed)return;
        closed=true;
        inbox.detach();
        pump();
        take.finish(progress);
        s.transport().stop(false,false);
        s.edit().clickTrackEnabled=oldClick;
        s.edit().clickTrackRecordingOnly=oldOnly;
        s.setLoop();
        if(auto* plugin=s.plugins[track])plugin->midiPanic();
    }
    ~MidiRecording(){close();}
};
}
