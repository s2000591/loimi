// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../Source/Bench.h"
#include <fstream>
namespace loimi {
inline void validateWav(const File& f,std::ostream& log) {
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(f));
    check(reader!=nullptr,"WAV open");
    log<<"frames "<<reader->lengthInSamples<<" rate "<<reader->sampleRate
       <<" channels "<<reader->numChannels<<" bits "<<reader->bitsPerSample<<std::endl;
    check(reader->numChannels==2 && reader->sampleRate==48000 && reader->bitsPerSample==32
          && reader->usesFloatingPointData && std::abs(reader->lengthInSamples-480000)<=512,"WAV format");
    juce::AudioBuffer<float> data(2,int(reader->lengthInSamples));
    check(reader->read(&data,0,data.getNumSamples(),0,true,true),"WAV read");
    for(int c=0;c<2;++c){
        int first=-1;
        for(int i=0;i<data.getNumSamples();++i) {
            auto v=data.getSample(c,i);
            check(std::isfinite(v) && std::abs(v)<1.f,"Non-finite or clipped");
            if(first<0 && std::abs(v)>1.e-5f) first=i;
        }
        log<<"channel "<<c<<" onset "<<first<<" peak "<<data.getMagnitude(c,0,data.getNumSamples())
           <<" tail "<<data.getMagnitude(c,470000,9000)<<std::endl;
        check(first>=11999 && first<12300,"Unexpected onset");
        check(data.getMagnitude(c,48000,288000)>.005f,"Silence");
        check(data.getMagnitude(c,470000,9000)<.001f,"Tail");
    }
}
inline void test(te::Engine& engine,const File& vst,const File& folder,bool reload,std::ostream& log){
    Bench bench(engine);
    const auto session=folder.getChildFile("test.tracktionedit");
    if(!reload) {
        log<<"Opening "<<vst.getFullPathName()<<std::endl;
        bench.start(vst,folder.getChildFile("temp.tracktionedit"));
        auto* instance=bench.synth[0]->getAudioPluginInstance();
        for(int n=0;n<10;++n) {
            std::unique_ptr<juce::AudioProcessorEditor> editor(instance->createEditorIfNeeded());
            check(editor!=nullptr,"Editor open");
            editor->setVisible(true);
            editor->setVisible(false);
            instance->editorBeingDeleted(editor.get());
        }
        log<<"Opened editor x10"<<std::endl;
        auto* glow=instance->getParameters()[0];
        check(glow->getName(64).containsIgnoreCase("Hehku"),"Expected Muuntaja");
        glow->beginChangeGesture();
        glow->setValueNotifyingHost(.7f);
        glow->endChangeGesture();
        bench.swapPattern();
        bench.save(session);
        log<<"Saved B + Hehku 70%"<<std::endl;
    } else {
        bench.inspect(vst);
        bench.restore(session);
        auto val=bench.synth[0]->getAudioPluginInstance()->getParameters()[0]->getValue();
        log<<"Restored Hehku "<<val<<std::endl;
        check(bench.alternate && std::abs(val-.7f)<.002f,"State recall");
        auto wav=folder.getChildFile("bench.wav");
        bench.render(wav);
        validateWav(wav,log);
    }
}
}
