// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../Source/TrackerView.h"
namespace loimi::tracker {
inline void waveTest(te::Engine& engine,const File& dir,std::ostream& log){
    const auto source=dir.getChildFile("precision.wav");
    const auto dest=dir.getChildFile("wave-project").getChildFile("wave.loimi");
    check(dest.getParentDirectory().createDirectory().wasOk(),"WAV test folder");
    {
        View view(engine);
        view.setSize(930,640);
        view.filesDropped(StringArray{source.getFullPathName()},80,150);
        check(view.wave&&view.wave->current&&view.dirty,"drop WAV");
        auto& panel=*view.wave;
        auto& s=*view.session;
        panel.a=.05;panel.b=.65;panel.action(7);
        panel.cursor=8.25;panel.action(6);
        panel.action(10);
        check(std::abs(panel.current->getGainDB()+1)<.01,"clip gain");
        panel.current->setFadeIn(duration(.005));
        panel.current->setFadeOut(duration(.005));
        s.grid.song.bpm=90;s.sync();
        check(std::abs(panel.current->getPosition().getStart().inSeconds()-8.25)<.0001,"absolute time");
        s.grid.song.bpm=120;s.sync();
        for(int wait=0;wait<200&&!panel.thumb.isFullyLoaded();++wait)juce::Thread::sleep(10);
        auto shot=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(dir.getChildFile("Audio.png"));
        check(stream.openedOk()&&PNGImageFormat().writeImageToStream(shot,stream),"audio snapshot");
        view.closeWave();
        s.save(dest);
    }
    Session s(engine);s.restore(dest);
    auto list=s.audio(0);
    check(list.size()==1&&list[0]->getOriginalFile()==source,"WAV reference after Save As");
    auto p=list[0]->getPosition();
    check(std::abs(p.offset.inSeconds()-.05)<.0001&&std::abs(s.songEnd()-8.85)<.0001,"WAV trim recall");
    auto wav=dir.getChildFile("audio-export.wav");
    s.render(wav);
    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(wav.createInputStream().release(),true));
    check(reader&&std::abs(reader->lengthInSamples-520800)<=512,"WAV tail length");
    juce::AudioBuffer<float> data(2,24000);
    check(reader->read(&data,0,24000,396000,true,true),"WAV read");
    int onset=0;
    while(onset<24000&&std::abs(data.getSample(0,onset))<1.e-5f)++onset;
    log<<"Audio clip onset after trim "<<onset<<" samples, frames "<<reader->lengthInSamples<<std::endl;
    check(onset>=4023&&onset<4326&&data.getMagnitude(0,24000)>.001f,"WAV offset and late clip");
    s.track(0).setMute(true);
    auto silent=dir.getChildFile("audio-muted.wav");s.render(silent);
    reader.reset(format.createReaderFor(silent.createInputStream().release(),true));
    check(reader&&reader->read(&data,0,24000,396000,true,true)&&data.getMagnitude(0,24000)<.00001f,"WAV mute");
    log<<"Audio clip recall, timeline, mixer mute and export OK"<<std::endl;
}
}
