// SPDX-License-Identifier: GPL-3.0-or-later
// CI fixture: a silent main bus and a tone on the second stereo bus.
#include <juce_audio_processors/juce_audio_processors.h>
using namespace juce;
struct DualOut final:AudioProcessor{
    DualOut():AudioProcessor(BusesProperties().withOutput("Main",AudioChannelSet::stereo(),true)
                                              .withOutput("Second",AudioChannelSet::stereo(),true)){}
    const String getName()const override{return "DualOut";}
    double phase=0,step=0;
    void prepareToPlay(double sr,int)override{phase=0;step=440.0/sr;}
    void releaseResources()override{}
    void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
        b.clear();
        if(b.getNumChannels()<4)return;
        for(int n=0;n<b.getNumSamples();++n){
            auto v=.15f*float(std::sin(phase*6.28318530718));
            b.setSample(2,n,v);b.setSample(3,n,v);
            phase+=step;if(phase>=1.)phase-=1.;
        }
    }
    bool acceptsMidi()const override{return true;}
    bool producesMidi()const override{return false;}
    bool hasEditor()const override{return false;}
    AudioProcessorEditor* createEditor()override{return nullptr;}
    double getTailLengthSeconds()const override{return 0;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock&)override{}
    void setStateInformation(const void*,int)override{}
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new DualOut;}
