// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../Source/TrackerView.h"
namespace loimi::tracker {
inline void automationTest(te::Engine& engine,const File& dir,std::ostream& log){
    const auto project=dir.getChildFile("curves.loimi");
    const Envelope sweep{{{0,0.f},{1200,0.f},{2200,1.f},{4000,1.f},{8000,.2f},{12480,.8f}}};
    {
        View view(engine);
        view.session=std::make_unique<Session>(engine);
        view.session->restore(dir.getChildFile("test.loimi"));
        auto key=[&](int k,int mods=0){view.handle(KeyPress(k,ModifierKeys(mods),0));};
        key(KeyPress::F4Key);
        check(view.automation!=nullptr,"F4");
        auto& editor=*view.automation;
        check(editor.useGesture(*view.session->plugins[0],0),"Hehku gesture");
        auto* p=editor.resolve(editor.target);
        check(p&&p->getParameterName().containsIgnoreCase("Hehku"),"Hehku parameter");
        log<<"Automation target "<<p->getParameterName()<<" native ID "<<nativeId(*p)<<std::endl;
        editor.commit(sweep);
        key('Z',ModifierKeys::ctrlModifier);check(!p->hasAutomationPoints(),"curve undo");
        key('Y',ModifierKeys::ctrlModifier);check(p->getCurve().getNumPoints()==6,"curve redo");
        auto shot=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(dir.getChildFile("Automaatio.png"));
        check(stream.openedOk()&&PNGImageFormat().writeImageToStream(shot,stream),"automation snapshot");
        key(KeyPress::F2Key);
        view.grid().song.bpm=83;view.changed();
        check(readEnvelope(*p,83).points[2].tick==2200,"automation tempo remap");
        view.grid().song.bpm=120;view.changed();
        view.session->save(project);
        auto& session=*view.session;
        auto& g=session.grid;
        auto file=dir.getChildFile("precision.wav");
        addWave(session.track(1),file,7.75,0,.5);
        view.arrange(1);
        auto copies=session.audio(1);
        check(g.part==1&&copies.size()==2,"split overlapping WAV around inserted part");
        check(std::abs(copies[1]->getPosition().getStart().inSeconds()-15.75)<.0001&&
              std::abs(copies[0]->getPosition().time.getLength().inSeconds()-.25)<.0001,"wave source offsets");
        check(std::abs(readEnvelope(*p,120).at(64*rowTicks+2200)-1)<.001,"copy automation");
        g.undo();session.sync();
        check(session.audio(1).size()==1&&readEnvelope(*p,120).points.size()==6,"combined undo");
        g.undo(true);session.sync();
        check(session.audio(1).size()==2&&g.order.size()==2,"combined redo");
    }
    Session s(engine);s.restore(project);
    auto p=s.plugins[0]->getAutomatableParameterByID("0");
    check(p&&readEnvelope(*p,120).points.size()==sweep.points.size(),"curve recall");
    check(std::abs(readEnvelope(*p,120).at(1700)-.5f)<.001f,"curve midpoint");
    auto render=[&](String name){
        auto path=dir.getChildFile(name);
        s.render(path);
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(path.createInputStream().release(),true));
        juce::AudioBuffer<float> data(2,100000);
        check(reader&&reader->read(&data,0,100000,0,true,true),"read automation WAV");
        return data;
    };
    auto wet=render("sweep.wav");
    juce::WavAudioFormat format;
    auto baseline=dir.getChildFile("editor.wav");
    std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(baseline.createInputStream().release(),true));
    juce::AudioBuffer<float> dry(2,100000);
    check(reader&&reader->read(&dry,0,100000,0,true,true),"read baseline WAV");
    auto diff=wet;
    diff.addFrom(0,0,dry,0,0,100000,-1.f);
    auto early=diff.getRMSLevel(0,15000,10000),late=diff.getRMSLevel(0,65000,29000);
    log<<"Hehku WAV difference RMS before and after rise "<<early<<" "<<late<<std::endl;
    check(late>1.e-5f&&std::isfinite(late),"Hehku automation had no effect");
    auto& vol=*s.fader(0)->volParam;
    auto level=vol.getCurrentNormalisedValue();
    writeEnvelope(vol,Envelope{{{0,level},{1600,level},{2060,0},{4500,0}}},120);
    auto fade=render("volume.wav");
    float first=fade.getRMSLevel(0,16000,14000),last=fade.getRMSLevel(0,72000,17000);
    log<<"Track fader WAV RMS before and after fade "<<first<<" "<<last<<std::endl;
    check(first>.0001f&&last<first*.01f,"fader automation");
    auto muted=readEnvelope(vol,120);muted.bypass=true;writeEnvelope(vol,muted,120);
    check(readEnvelope(vol,120).bypass,"automation bypass");
}
}
