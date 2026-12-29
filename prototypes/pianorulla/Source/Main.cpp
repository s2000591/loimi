// SPDX-License-Identifier: GPL-3.0-or-later
// Thin stand-alone preview: a sample pattern in memory and a panel for trying the settings.
#include "PianoRoll.h"
#include "../tests/ViewTest.h"

namespace loimi::roll {
inline void fillExample(MemoryDocument& d){
    const int chords[][4]={{57,60,64,67},{53,57,60,64},{52,55,60,64},{55,59,62,69}};
    for(int bar=0;bar<4;++bar)
        for(int pitch:chords[bar])d.add(bar*4*beat,3*beat+beat/2,pitch,pitch==chords[bar][0]?110:84);
    d.add(257,513,72,96);   // lies between the grid lines on purpose
}

struct Settings final:Component {
    std::function<void(const Tuning&)> onChange;
    Settings(Tuning start):tuning(start){
        addAndMakeVisible(panel);addAndMakeVisible(reset);addAndMakeVisible(copy);
        build();
    }
    void resized()override{
        auto r=getLocalBounds().reduced(8);
        auto base=r.removeFromBottom(36);r.removeFromBottom(8);
        reset.setBounds(base.removeFromLeft(base.getWidth()/2-3));base.removeFromLeft(6);copy.setBounds(base);
        panel.setBounds(r);
    }
    void paint(Graphics& g)override{g.fillAll(colour::panel);}
private:
    struct Slide final:SliderPropertyComponent {
        Settings& owner;int Tuning::*field;
        Slide(Settings& o,const Tuning::Field& f):SliderPropertyComponent(tr(f.title),f.low,f.high,1),owner(o),field(f.value){setPreferredHeight(34);refresh();}
        void setValue(double v)override{owner.tuning.*field=roundToInt(v);owner.changed();}
        double getValue()const override{return owner.tuning.*field;}
    };
    struct Choice final:ChoicePropertyComponent {
        Settings& owner;int Tuning::*field;
        Choice(Settings& o,const Tuning::Field& f):ChoicePropertyComponent(tr(f.title)),owner(o),field(f.value){
            setPreferredHeight(34);
            for(auto* c:f.choices)choices.add(tr(c));
            refresh();
        }
        void setIndex(int i)override{owner.tuning.*field=i;owner.changed();}
        int getIndex()const override{return owner.tuning.*field;}
    };
    Tuning tuning;
    PropertyPanel panel;
    FlatButton reset{"Oletukset",[this]{tuning={};panel.refreshAll();changed();}},
        copy{tr("Kopioi tekstinä"),[this]{SystemClipboard::copyTextToClipboard(tuning.toJson());}};
    void changed(){if(onChange)onChange(tuning);}
    void build(){
        Array<PropertyComponent*> rows;
        for(auto& f:Tuning::fields())
            if(f.choices.empty())rows.add(new Slide(*this,f));else rows.add(new Choice(*this,f));
        panel.addProperties(rows);
    }
};

struct Preview final:Component,private Timer {
    MemoryDocument doc;
    PianoRoll editor{doc};
    std::unique_ptr<Settings> settings;
    File file;
    FlatButton toggle{tr("Säädöt"),[this]{show(!settings->isVisible());}};
    // Stands in for the transport: 120 BPM around the pattern.
    FlatButton play{"Soita",[this]{setPlaying(!isTimerRunning());}};
    Label heard;
    double startedAt=0;
    void setPlaying(bool on){
        if(on){startedAt=Time::getMillisecondCounterHiRes();startTimerHz(60);timerCallback();}
        else{stopTimer();editor.setPlayhead({});}
        play.on=on;play.setName(on?tr("Pysäytä"):String("Soita"));play.repaint();
    }
    void timerCallback()override{
        editor.setPlayhead(std::fmod((Time::getMillisecondCounterHiRes()-startedAt)*2*beat/1000.,double(doc.length())));
    }
    explicit Preview(File f={}):file(std::move(f)){
        fillExample(doc);
        const auto tuning=file.existsAsFile()?Tuning::fromJson(file.loadFileAsString()):Tuning{};
        settings=std::make_unique<Settings>(tuning);
        settings->onChange=[this](const Tuning& t){
            editor.setTuning(t);
            if(file!=File{}){file.getParentDirectory().createDirectory();file.replaceWithText(t.toJson());}
        };
        addAndMakeVisible(editor);addChildComponent(*settings);addAndMakeVisible(toggle);
        addAndMakeVisible(play);addAndMakeVisible(heard);
        heard.setFont(FontOptions(15.f));heard.setColour(Label::textColourId,colour::mint);
        heard.setInterceptsMouseClicks(false,false);
        editor.view.onPreviewStart=[this](int pitch,int velocity){
            heard.setText("Kuuntelu  "+String(editor.view.scale.name(pitch))+" / "+String(velocity),dontSendNotification);
        };
        editor.view.onPreviewStop=[this]{heard.setText("Kuuntelu  -",dontSendNotification);};
        editor.view.onPreviewStop();
        editor.statusReserve=92+88+160;editor.setTuning(tuning);
        setSize(1480,760);editor.view.fit();
    }
    void show(bool on){settings->setVisible(on);toggle.on=on;resized();repaint();}
    void resized()override{
        auto r=getLocalBounds();
        if(settings->isVisible())settings->setBounds(r.removeFromRight(400));
        editor.setBounds(r);
        auto base=r.removeFromBottom(PianoRoll::statusHeight);
        toggle.setBounds(base.removeFromRight(92));
        play.setBounds(base.removeFromRight(88).withTrimmedRight(4));
        heard.setBounds(base.removeFromRight(160));
    }
};

struct App final:JUCEApplication {
    struct Window final:DocumentWindow {
        explicit Window(File f):DocumentWindow("Loimi / Pianorulla "+String(JUCE_APPLICATION_VERSION_STRING),colour::ink,allButtons){
            setUsingNativeTitleBar(true);setResizable(true,false);
            setContentOwned(new Preview(std::move(f)),true);
            setResizeLimits(760,480,8000,4000);
            const auto screen=Desktop::getInstance().getDisplays().getPrimaryDisplay();
            const auto area=screen?screen->userBounds.toNearestInt():juce::Rectangle<int>(1480,760);
            centreWithSize(std::min(getWidth(),area.getWidth()-20),std::min(getHeight(),area.getHeight()-60));
            setVisible(true);
        }
        void closeButtonPressed()override{JUCEApplication::getInstance()->systemRequestedQuit();}
    };
    std::unique_ptr<Window> window;
    LookAndFeel_V4 look;
    const String getApplicationName()override{return "Pianorulla";}
    const String getApplicationVersion()override{return JUCE_APPLICATION_VERSION_STRING;}
    void initialise(const String&)override{
        look.setColour(PropertyComponent::backgroundColourId,colour::button);
        look.setColour(PropertyComponent::labelTextColourId,colour::paper);
        LookAndFeel::setDefaultLookAndFeel(&look);
        const auto args=getCommandLineParameterArray();
        if(args.size()==2&&args[0]=="--test"){
            setApplicationReturnValue(viewTest<Preview>(File::getCurrentWorkingDirectory().getChildFile(args[1].unquoted())));
            quit();return;
        }
        window=std::make_unique<Window>(File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("Loimi").getChildFile("pianorulla.json"));
    }
    void shutdown()override{window.reset();LookAndFeel::setDefaultLookAndFeel(nullptr);}
};
}
START_JUCE_APPLICATION(loimi::roll::App)
