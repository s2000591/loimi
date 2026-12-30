// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
#include <map>

namespace loimi::tracker {
using namespace juce;

struct StereoMeter {
    te::LevelMeasurer::Client client;
    WeakReference<te::LevelMeasurer> source;
    float db[2]{-100,-100};
    ~StereoMeter(){attach(nullptr);}
    void attach(te::LevelMeasurer* next){
        if(source.get()==next)return;
        if(auto* old=source.get())old->removeClient(client);
        source=next;
        if(next)next->addClient(client);
    }
    void poll(){
        for(int ch=0;ch<2;++ch)
            db[ch]=std::max(db[ch]-1.8f,client.getAndClearAudioLevel(ch).dB);
    }
};

struct Strip final:Component,FileDragAndDropTarget,private Timer {
    Session& s;
    int index;
    bool& dirty;
    Slider volume,pan;
    TextButton mute{"Mute"},solo{"Solo"},add{"+ VST3 FX"},chain;
    StereoMeter meter;
    std::map<te::ExternalPlugin*,std::unique_ptr<EditorWindow>>& editors;
    Colour accent;
    Strip(Session& session,int i,bool& modified,decltype(editors) windows)
        :s(session),index(i),dirty(modified),editors(windows),accent(i<0?0xffffc57b:0xff83ddbb){
        setSize(166,462);
        auto* f=s.fader(i);
        auto button=[&](TextButton& b,int x,int y,int w){
            addAndMakeVisible(b);b.setBounds(x,y,w,30);
            b.setColour(TextButton::buttonColourId,Colour(0xff30434d));
            b.setColour(TextButton::buttonOnColourId,Colour(0xffa14337));
            b.setMouseClickGrabsKeyboardFocus(false);
        };
        button(add,10,52,146);button(chain,10,86,146);refresh();
        add.onClick=[this]{
            FileChooser chooser(String::fromUTF8("Lisää VST3-efekti"),File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
            if(chooser.browseForFileToOpen())insert(chooser.getResult());
        };
        chain.onClick=[this]{menu();};
        if(i>=0){
            button(mute,10,416,70);button(solo,86,416,70);
            mute.setClickingTogglesState(true);solo.setClickingTogglesState(true);
            mute.setToggleState(s.track(i).isMuted(false),dontSendNotification);
            solo.setToggleState(s.track(i).isSolo(false),dontSendNotification);
            mute.onClick=[this]{s.track(index).setMute(mute.getToggleState());dirty=true;};
            solo.onClick=[this]{s.track(index).setSolo(solo.getToggleState());dirty=true;};
        }
        for(auto* slider:{&pan,&volume}){
            addAndMakeVisible(*slider);
            slider->setColour(Slider::thumbColourId,accent);
            slider->setColour(Slider::trackColourId,accent.darker(.5f));
            slider->setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
            slider->setTextBoxStyle(Slider::TextBoxBelow,true,100,21);
        }
        pan.setBounds(12,124,142,48);pan.setRange(-100,100,1);
        pan.textFromValueFunction=[](double v){return v==0?String("C"):String(v<0?"L ":"R ")+String(int(std::abs(v)));};
        pan.setDoubleClickReturnValue(true,0);
        pan.setValue(f->getPan()*100,dontSendNotification);
        pan.updateText();
        pan.onValueChange=[this,f]{f->setPan(float(pan.getValue()/100));dirty=true;};
        volume.setBounds(8,181,96,226);volume.setSliderStyle(Slider::LinearVertical);
        volume.setRange(0,1,.0001);
        volume.setValue(f->getSliderPos(),dontSendNotification);
        volume.textFromValueFunction=[](double v){
            return v<=0?String("-inf dB"):String(te::volumeFaderPositionToDB(float(v)),1)+" dB";
        };
        volume.updateText();
        volume.setDoubleClickReturnValue(true,te::decibelsToVolumeFaderPosition(0));
        volume.onValueChange=[this,f]{f->setSliderPos(float(volume.getValue()));dirty=true;};
        startTimerHz(30);
    }
    void refresh(){
        auto fx=s.effects(index);
        chain.setEnabled(!fx.empty());
        chain.setButtonText(fx.empty()?String::fromUTF8("Ei efektejä"):String(int(fx.size()))+"   /   "+fx.front()->getName());
    }
    template<typename Fn>void attempt(Fn fn){
        try{fn();refresh();}
        catch(const std::exception& e){AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Loimi FX",String::fromUTF8(e.what()));}
    }
    bool isInterestedInFileDrag(const StringArray& files)override{
        return files.size()==1&&files[0].endsWithIgnoreCase(".vst3");
    }
    void filesDropped(const StringArray& files,int,int)override{insert(File(files[0]));}
    void insert(File path){
        auto bundle=path.getParentDirectory().getParentDirectory().getParentDirectory();
        if(bundle.hasFileExtension("vst3"))path=bundle;
        attempt([&]{s.install(index,path,false);dirty=true;});
    }
    void menu(){
        auto fx=s.effects(index);
        PopupMenu options;
        for(int j=0;j<int(fx.size());++j){
            PopupMenu sub;
            int id=j*10;
            sub.addItem(id+1,"Avaa");
            sub.addItem(id+2,"Ohita",true,!fx[j]->isEnabled());
            sub.addItem(id+3,String::fromUTF8("Siirrä ylemmäs"),j>0);
            sub.addItem(id+4,String::fromUTF8("Siirrä alemmas"),j+1<int(fx.size()));
            sub.addSeparator();sub.addItem(id+5,"Poista");
            options.addSubMenu(String(j+1)+"   "+fx[j]->getName()+(fx[j]->isEnabled()?"":"   (ohitettu)"),sub);
        }
        int id=options.showMenu(PopupMenu::Options().withTargetComponent(&chain));
        if(id<=0)return;
        attempt([&]{
            int j=id/10;
            auto* p=fx.at(j);
            switch(id%10){
                case 1:{
                    auto& w=editors[p];
                    if(!w)w=std::make_unique<EditorWindow>(*p->getAudioPluginInstance());
                    w->setVisible(true);w->toFront(true);break;
                }
                case 2:p->setEnabled(!p->isEnabled());break;
                case 3:case 4:s.swapEffects(index,j,j+(id%10==3?-1:1));break;
                case 5:editors.erase(p);p->deleteFromParent();s.edit().restartPlayback();break;
            }
            dirty=true;
        });
    }
    void timerCallback()override{
        if(!isShowing()){meter.attach(nullptr);return;}
        auto* f=s.fader(index);
        if(!volume.isMouseButtonDown()&&f->volParam->hasAutomationPoints())
            volume.setValue(f->getSliderPos(),dontSendNotification);
        if(!pan.isMouseButtonDown()&&f->panParam->hasAutomationPoints())
            pan.setValue(f->getPan()*100,dontSendNotification);
        te::LevelMeasurer* source=nullptr;
        if(index<0){
            if(auto* context=s.transport().getCurrentPlaybackContext())source=&context->masterLevels;
        }else if(auto* plugin=s.track(index).getLevelMeterPlugin())source=&plugin->measurer;
        meter.attach(source);meter.poll();repaint(84,176,77,228);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(index<0?0xff2b3337:0xff202e36));
        g.setColour(accent);g.fillRect(0,0,getWidth(),3);
        g.setFont(FontOptions(16,Font::bold));
        g.drawText(index<0?String("MASTER"):String("RAITA ")+String(index+1),10,6,146,22,Justification::centredLeft);
        g.setFont(14.f);g.setColour(Colour(0xffdde6e3));
        g.drawText(index<0?String("Stereo"):s.plugins[index]?s.plugins[index]->getName():!s.audio(index).empty()?String("WAV"):String::fromUTF8("—"),10,26,146,21,Justification::centredLeft);
        if(index<0)g.drawText("STEREO OUT",0,416,getWidth(),30,Justification::centred);
        auto y=[](float d){return 380-int(std::clamp((d+60)/63.f,0.f,1.f)*196);};
        g.setFont(12.f);
        for(int d:{0,-6,-12,-24,-36,-48,-60})
            g.drawText(String(d),85,y(float(d))-7,28,14,Justification::centredRight);
        for(int ch=0;ch<2;++ch){
            int x=119+ch*16;
            g.setColour(Colour(0xff10191f));g.fillRect(x,184,12,196);
            int py=y(meter.db[ch]);
            for(auto band:{-60,-6,0}){
                g.setColour(Colour(band==0?0xffff695e:band==-6?0xffffc57b:0xff83ddbb));
                if(py<y(float(band)))g.fillRect(x,py,12,y(float(band))-py);
            }
            g.setColour(Colours::white);g.drawText(ch?"R":"L",x,384,12,20,Justification::centred);
        }
    }
};

struct Mixer final:DocumentWindow {
    std::map<te::ExternalPlugin*,std::unique_ptr<EditorWindow>> editors;
    struct Body final:Component {
        std::function<void()> widthChanged;
        void resized()override{if(widthChanged)widthChanged();}
    } body;
    TextButton prev{"<"},next{">"};
    Label caption;
    std::vector<std::unique_ptr<Strip>> strips;
    Session& session;
    bool& dirty;
    int page=0,channels=4;
    Mixer(Session& s,bool& modified,int active):DocumentWindow("Loimi  /  Mikseri",Colour(0xff121c22),closeButton),
        session(s),dirty(modified),page(active/4){
        setUsingNativeTitleBar(true);
        body.setSize(872,520);setContentNonOwned(&body,true);
        body.addAndMakeVisible(prev);body.addAndMakeVisible(next);body.addAndMakeVisible(caption);
        prev.setBounds(10,8,42,30);next.setBounds(58,8,42,30);caption.setBounds(113,8,730,30);
        prev.onClick=[this]{--page;refresh();};next.onClick=[this]{++page;refresh();};
        setResizable(true,true);
        setResizeLimits(872,520,188+171*maxTracks,520);
        body.widthChanged=[this]{
            int nextCount=std::clamp((body.getWidth()-188)/171,4,int(maxTracks));
            if(nextCount==channels)return;
            page=page*channels/nextCount;
            channels=nextCount;
            refresh();
        };
        refresh();centreWithSize(getWidth(),getHeight());
    }
    void refresh(){
        strips.clear();
        int n=session.grid.count(),end=std::min(n,page*channels+channels);
        prev.setEnabled(page>0);next.setEnabled(end<n);
        caption.setText("RAIDAT   "+String(page*channels+1)+String::fromUTF8(" – ")+String(end)+"   /   "+String(n)
            +String::fromUTF8("        Pudota efekti kanavalle     •     Kaksoisnapsautus palauttaa 0 dB tai keskikohdan"),dontSendNotification);
        auto add=[&](int i,int x){
            auto& strip=strips.emplace_back(std::make_unique<Strip>(session,i,dirty,editors));
            body.addAndMakeVisible(*strip);strip->setTopLeftPosition(x,47);
        };
        for(int i=page*channels;i<end;++i)add(i,10+(i%channels)*171);
        add(-1,12+171*channels);
    }
    std::function<bool(const KeyPress&)> transportKey;
    bool keyPressed(const KeyPress& key)override{
        if(key==KeyPress::escapeKey||(key.getModifiers().isCtrlDown()&&key.getKeyCode()=='M')){
            closeButtonPressed();return true;
        }
        if(transportKey&&(key==KeyPress::F5Key||key==KeyPress::F6Key||key==KeyPress::F7Key
            ||key==KeyPress::F8Key||key==KeyPress::spaceKey||key==KeyPress::F11Key||(key.getModifiers().isCtrlDown()&&key.getKeyCode()=='S')))
            return transportKey(key);
        return DocumentWindow::keyPressed(key);
    }
    ~Mixer()override{body.widthChanged=nullptr;clearContentComponent();}
    void closeButtonPressed()override{setVisible(false);}
};
}
