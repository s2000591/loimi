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
        auto initialGain=panel.current->getGainDB();
        panel.action(10);
        panel.history(false);
        check(std::abs(panel.current->getGainDB()-initialGain)<.01,"wave undo");
        panel.history(true);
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
        // Exercise the new screen after saving, leaving the export fixture intact.
        auto& m=s.grid;
        for(int t=1;t<=3;++t){
            m.cycle(t,8<<t);
            for(int y=0;y<m.loopLength(t);y+=2*t){
                m.move(t*voices,y);m.put({48+t+y%7});
            }
        }
        m.columns[3]=3;m.move(3*voices+2,0);m.put({69});
        view.changed();
        auto key=[&](int k,int mods=0){view.handle(KeyPress(k,ModifierKeys(mods),0));};
        constexpr int ctrl=ModifierKeys::ctrlModifier;
        key('G',ctrl);
        check(view.arranger&&view.arranger->partAt(170)==0,"open horizontal arranger");
        key('D',ctrl);
        check(m.part==1&&m.linked(1)==1&&m.id(1)!=m.order[0].ids[1]&&s.audio(0).size()==1,"copy MIDI without duplicating WAV");
        key('Z',ctrl);check(m.part==0&&m.order.size()==1,"undo independent part");
        view.arrange(5);
        check(m.part==1&&m.linked(1)==2&&s.audio(0).size()==1,"repeat patterns only");
        key(KeyPress::upKey);key(KeyPress::upKey);
        check(view.active()==1,"arranger row navigation");
        view.arrangeAction(7);
        check(m.id(1)==1&&m.loopLength(1)==64&&m.linked(2)==2,"expand single track");
        key('Z',ctrl);check(m.id(1)==0&&m.loopLength(1)==16,"arranger undo");
        key('Y',ctrl);check(m.id(1)==1,"arranger redo");
        m.move(voices,50);m.put({72});view.changed();
        key('D',ctrl);key(KeyPress::leftKey);
        view.arranger->marked={{1,1},{1,2}};key('G');
        check(m.members({1,1}).size()==2,"group selection");
        m.order[1].places[1].length=48;m.order[1].places[2].length=48;
        key(KeyPress::rightKey,ModifierKeys::shiftModifier);
        check(m.startRow(1,2)==65,"keyboard group slide");
        m.slide({1,1},7);view.changed();view.setSize(1120,640);
        view.createComponentSnapshot(view.getLocalBounds());
        for(auto& it:view.arranger->thumbs)
            for(int j=0;j<100&&!it.second->isFullyLoaded();++j)juce::Thread::sleep(10);
        auto map=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream png(dir.getChildFile("Sovitus.png"));
        check(png.openedOk()&&PNGImageFormat().writeImageToStream(map,png),"arranger snapshot");
        key(KeyPress::F2Key);
        check(!view.arranger&&m.part==1&&view.active()==1,"tracker return");
        auto layout=view.layout();
        check(view.laneAt(layout.x[1]+1)==voices&&view.laneAt(layout.x[3]+2*layout.width[3]+1)==3*voices+2,"dynamic column hit test");
        log<<"Horizontal arranger, variable columns and WAV overview OK"<<std::endl;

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
