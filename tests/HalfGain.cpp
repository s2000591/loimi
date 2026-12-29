// SPDX-License-Identifier: GPL-3.0-or-later
// CI fixture: a known gain lets us check the rendered signal through two inserts.
#include <juce_audio_processors/juce_audio_processors.h>
using namespace juce;
struct HalfGain final:AudioProcessor{
    HalfGain():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true)
                                              .withOutput("Out",AudioChannelSet::stereo(),true)){}
    const String getName()const override{return "HalfGain";}
    void prepareToPlay(double,int)override{}
    void releaseResources()override{}
    void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{b.applyGain(.5f);}
    bool acceptsMidi()const override{return false;}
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
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new HalfGain;}
