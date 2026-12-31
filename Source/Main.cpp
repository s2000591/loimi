// SPDX-License-Identifier: GPL-3.0-or-later
#include "Bench.h"
#include "EditorHost.h"
#include "../tests/RenderCheck.h"
namespace loimi {
using namespace juce;

struct EditorWindow : DocumentWindow, private AudioProcessorListener {
    std::atomic<bool> edited{false};
    inline static std::atomic<unsigned> gestureSerial{0};
    std::atomic<unsigned> gesture{0};
    std::atomic<int> touched{-1};
    void audioProcessorParameterChangeGestureBegin(AudioProcessor*,int index) override {
        touched.store(index);
        gesture.store(++gestureSerial);
    }
    void audioProcessorParameterChanged(AudioProcessor*,int,float) override {edited.store(true);}
    void audioProcessorChanged(AudioProcessor*,const ChangeDetails& c) override {
        if(c.programChanged||c.nonParameterStateChanged)edited.store(true);
    }
    AudioPluginInstance& processor;
    EditorWindow(AudioPluginInstance& p): DocumentWindow(p.getName(),Colours::black,closeButton),processor(p) {
        setUsingNativeTitleBar(true);
        auto* host=new EditorHost(processor);
        setContentOwned(host,false);
        setResizable(true,true);
        host->zoom.onChange=[this,host]{host->apply(*this,true);};
        host->apply(*this,false);
        centreWithSize(getWidth(),getHeight());
        processor.addListener(this);
    }
    void closeButtonPressed() override {setVisible(false);}
    ~EditorWindow() override {
        processor.removeListener(this);
        clearContentComponent();
    }
};

}
#include "TrackerView.h"
#include "../tests/EditorTest.h"
namespace loimi {
struct Desk final : Component, FileDragAndDropTarget, private Timer {
    te::Engine& engine;
    File folder,session;
    std::unique_ptr<Bench> bench;
    std::array<std::unique_ptr<EditorWindow>,2> windows;
    TextButton load{"Avaa VST3"}, audio{String::fromUTF8("Äänilaite")}, play{"Soita  F6"}, stop{"Stop  F8"},
        save{"Tallenna"}, restore{"Palauta"}, exportWav{"Vie WAV"}, change{"Vaihda A / B"},
        show1{"Soitin 1"},show2{"Soitin 2"},files{"Kansio"};
    Label status;
    double position=0;
    explicit Desk(te::Engine& e): engine(e),
        folder(File::getSpecialLocation(File::userMusicDirectory).getChildFile("Loimi-koepenkki")),
        session(folder.getChildFile("Koepenkki.tracktionedit")) {
        folder.createDirectory();
        setSize(884,412);
        auto add=[this](TextButton& b,int x,int y,int w,auto fn){
            addAndMakeVisible(b);b.setBounds(x,y,w,34);
            b.setColour(TextButton::buttonColourId,Colour(0xff37494c));
            b.onClick=[this,fn]{ attempt(fn); };
        };
        add(load,24,76,124,[this]{
            FileChooser chooser("Valitse VST3-instrumentti",File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
            if(chooser.browseForFileToOpen()) open(chooser.getResult());
        });
        add(audio,157,76,105,[this]{
            DialogWindow::LaunchOptions opt;
            opt.dialogTitle="Loimi / Audio";
            opt.dialogBackgroundColour=Colour(0xff222b31);
            opt.content.setOwned(new AudioDeviceSelectorComponent(engine.getDeviceManager().deviceManager,
                0,0,2,2,false,false,true,true));
            opt.content->setSize(520,420);
            opt.runModal();
            if(bench) bench->connectMidi();
        });
        add(play,277,76,105,[this]{startLoop();});
        add(stop,389,76,96,[this]{halt();});
        add(save,498,76,111,[this]{
            bench->save(session);info("Tallennettu   /   "+session.getFullPathName());
        });
        add(restore,616,76,110,[this]{replace([this](Bench& b){b.restore(session);});});
        add(exportWav,733,76,125,[this]{
            halt();
            auto dest=folder.getNonexistentChildFile("Loimi",".wav",false);
            bench->render(dest);info("WAV   /   "+dest.getFullPathName());
        });
        add(show1,24,155,110,[this]{editor(0);});
        add(show2,24,227,110,[this]{editor(1);});
        add(change,24,303,160,[this]{bench->swapPattern();repaint();});
        add(files,756,303,102,[this]{folder.startAsProcess();});
        addAndMakeVisible(status);status.setBounds(20,357,846,44);
        status.setColour(Label::textColourId,Colour(0xffbecdcc));
        status.setMinimumHorizontalScale(1);
        enable();
        info(String::fromUTF8("Pudota luotettu .vst3 tähän tai valitse Avaa VST3. Molemmat raidat käyttävät samaa soitintyyppiä."));
        setWantsKeyboardFocus(true);
        startTimerHz(24);
    }
    void info(String s){status.setText(s,dontSendNotification);}
    template<class F> void attempt(F fn){
        try{fn();}catch(const std::exception& e){info(String::fromUTF8(e.what()));}
    }
    void enable(){
        for(auto* b:{&play,&stop,&save,&change,&show1,&show2,&exportWav}) b->setEnabled(bool(bench));
    }
    template<class F> void replace(F configure){
        halt();
        auto candidate=std::make_unique<Bench>(engine);
        configure(*candidate);
        windows={};
        bench=std::move(candidate);
        enable();repaint();
        info(bench->synth[0]->getAudioPluginInstance()->getName()+String::fromUTF8("   /   MIDI → 01    •    F6 käynnistää kierron"));
        bench->connectMidi();
    }
    void open(File path){
        // Windows opens a VST3 bundle as a folder. Resolve its inner binary.
        const auto bundle=path.getParentDirectory().getParentDirectory().getParentDirectory();
        if(bundle.hasFileExtension("vst3") && path.getParentDirectory().getParentDirectory().getFileName()=="Contents")
            path=bundle;
        if(!path.hasFileExtension("vst3"))throw std::runtime_error("Valitse .vst3-kansio tai tiedosto.");
        replace([&](Bench& b){ b.start(path,folder.getNonexistentChildFile(String::fromUTF8("Työ"),".tracktionedit",false)); });
    }
    void editor(int i){
        if(!windows[i])windows[i]=std::make_unique<EditorWindow>(*bench->synth[i]->getAudioPluginInstance());
        windows[i]->setVisible(true);windows[i]->toFront(true);
    }
    void halt(){
        if(bench) bench->edit->getTransport().stop(false,false);
    }
    void startLoop(){
        if(!bench)return;
        auto& t=bench->edit->getTransport();
        t.setPosition(te::TimePosition::fromSeconds(0));
        t.play(false);
    }
    bool keyPressed(const KeyPress& key)override{
        if(key==KeyPress::F6Key)startLoop();
        else if(key==KeyPress::F8Key)halt();
        else return false;
        return true;
    }
    bool isInterestedInFileDrag(const StringArray& paths)override{return paths.size()==1 && paths[0].endsWithIgnoreCase(".vst3");}
    void filesDropped(const StringArray& paths,int,int)override{attempt([&]{open(File(paths[0]));});}
    void timerCallback()override{
        if(!bench)return;
        auto next=bench->edit->getTransport().getPosition().inSeconds();
        if(next!=position){position=next;repaint(146,122,720,160);}
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff172326));
        g.setColour(Colour(0xffefebd7));
        g.setFont(FontOptions(28.f,Font::bold));g.drawText("LOIMI",24,15,140,44,Justification::centredLeft);
        g.setFont(16.f);g.drawText("KOEPENKKI    /    0.0.1",144,18,240,40,Justification::centredLeft);
        g.drawText(String::fromUTF8("60 BPM     •     4/4     •     8 s"),490,18,368,40,Justification::centredRight);
        const bool alt=bench && bench->alternate;
        for(int lane=0;lane<2;++lane){
            int y=lane?220:148;
            g.setColour(Colour(0xffc7dad5));
            g.drawText(lane?String::fromUTF8("02    32 riviä"):String::fromUTF8("01    16 × 2"),24,y-25,140,24,Justification::centredLeft);
            for(int i=0;i<32;++i){
                g.setColour(Colour(i%4==0?0xff3d5356:0xff2b393e));
                g.fillRect(153+i*22,y,21,46);
            }
            playPattern(lane,alt,[&](Note n){
                g.setColour(Colour(lane?0xffdfae69:0xff84c9b2));
                g.fillRoundedRectangle(float(153+n.row*22),float(y+4),float(n.duration*22-1),38,3);
                g.setColour(Colour(0xff172326));
                g.drawText(MidiMessage::getMidiNoteName(n.pitch,true,false,3),153+n.row*22,y,n.duration*22,46,Justification::centred);
            });
        }
        g.setColour(Colours::white);
        if(bench)g.drawVerticalLine(153+int(position*88),140,271);
        g.drawText(alt?String::fromUTF8("B   /   Lyhyet sävelet"):String::fromUTF8("A   /   Pitkät sävelet"),198,302,490,34,Justification::centredLeft);
    }
};
struct Window final: DocumentWindow {
    TooltipWindow tooltips{nullptr,550};
    tracker::View* view=nullptr;
    Window(te::Engine& engine,bool bench):DocumentWindow("Loimi",Colours::black,allButtons){
        setUsingNativeTitleBar(true);
        if(bench)setContentOwned(new Desk(engine),true);
        else{
            view=new tracker::View(engine);
            setContentOwned(view,true);
            setResizable(true,true);setResizeLimits(930,580,5000,3000);
        }
        centreWithSize(getWidth(),getHeight());setVisible(true);if(view)view->grabKeyboardFocus();
    }
    void closeButtonPressed()override{JUCEApplication::getInstance()->systemRequestedQuit();}
};
// TE's default UI hook is a no-op. Use the same synchronous loop as
// Renderer::renderToFile(..., useThread=false) for this fixed 10-second test.
struct RenderUI final : te::UIBehaviour {
    void runTaskWithProgressBar(te::ThreadPoolJobWithProgress& task) override {
        while(task.runJob()==ThreadPoolJob::jobNeedsRunningAgain) {}
    }
};
struct App final: JUCEApplication {
    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<Window> win;
    const String getApplicationName()override{return "Loimi";}
    const String getApplicationVersion()override{return "0.16.0";}
    void initialise(const String&)override {
        const auto args=getCommandLineParameterArray();
        if(args.size()==3&&args[0]=="--loimi-scan-vst3"){
            try{if(!tracker::probeEffect(args[1],args[2]))setApplicationReturnValue(1);}
            catch(...){setApplicationReturnValue(1);}
            quit();return;
        }
        const bool testing=args.contains("--editor-test")||args.contains("--check")||args.contains("--reload");
        engine=std::make_unique<te::Engine>(testing?"LoimiCheck":"Loimi",std::make_unique<RenderUI>(),nullptr);
        if(!testing){win=std::make_unique<Window>(*engine,args.contains("--bench"));return;}
        std::ofstream log("test.log",std::ios::app);
        try {
            if(args.contains("--editor-test"))tracker::editorTest(*engine,File(args[1]),File(args[2]),File(args[3]),File::getCurrentWorkingDirectory(),log);
            else test(*engine,File(args[1]),File::getCurrentWorkingDirectory(),args.contains("--reload"),log);
            log<<"OK"<<std::endl;
        }catch(const std::exception& e){log<<e.what()<<std::endl;setApplicationReturnValue(1);}
        quit();
    }
    void systemRequestedQuit()override{if(!win||!win->view||win->view->discard())quit();}
    void shutdown()override{win.reset();engine.reset();}
};
}
START_JUCE_APPLICATION(loimi::App)
