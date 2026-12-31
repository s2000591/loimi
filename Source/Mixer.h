// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
#include "EffectPicker.h"
#include <map>

namespace loimi::tracker {
using namespace juce;

inline const Colour muteLight(0xffff635b),soloLight(0xffffd633);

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
    struct FaderLook final:LookAndFeel_V4 {
        int getSliderThumbRadius(Slider&)override{return 11;}
        void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,
                              Slider::SliderStyle,Slider& slider)override{
            const float cx=x+w*.5f;
            auto tint=slider.findColour(Slider::thumbColourId);
            g.setColour(Colour(0xff0f191e));g.fillRoundedRectangle(cx-5,float(y),10,float(h),4);
            g.setColour(tint.darker(.5f));g.fillRoundedRectangle(cx-4,pos,8,float(y+h)-pos,3);
            g.setColour(Colour(0xff0c151b));g.fillRoundedRectangle(cx-31,pos-10,62,23,4);
            g.setColour(tint);g.fillRoundedRectangle(cx-30,pos-10,60,20,4);
            g.setColour(Colour(0xff22323a));g.fillRect(cx-28,pos-1,56.f,2.f);
        }
    } faderLook;
    Slider volume,pan;
    std::function<void(int,int,float,float,bool)> recordChange;
    bool dragging=false,continuation=false;
    void change(int control,float old,float value){
        if(recordChange&&old!=value){
            recordChange(index,control,old,value,dragging&&continuation);
            continuation=dragging;
        }
    }
    TextButton output;
    std::function<void(int)> reroute;
    TextButton mute{"Mute"},solo{"Solo"},add{"+ FX"};
    StereoMeter meter;
    std::map<te::ExternalPlugin*,std::unique_ptr<EditorWindow>>& editors;
    struct Quick { TextButton name; } quick[2];
    struct EffectRow final:Component {
        ValueTree state;
        Label title;
        TextButton power,open{"Avaa"},up{String::fromUTF8("↑")},down{String::fromUTF8("↓")},remove{String::fromUTF8("×")};
        EffectRow(){
            addAndMakeVisible(title);
            title.setFont(Font(FontOptions(13,Font::bold)));
            title.setBorderSize(BorderSize<int>(0,4,0,2));
            for(auto* b:{&power,&open,&up,&down,&remove}){
                addAndMakeVisible(b);
                b->setMouseClickGrabsKeyboardFocus(false);
                b->setColour(TextButton::buttonColourId,Colour(0xff30434d));
            }
            open.setColour(TextButton::buttonColourId,Colour(0xff285e68));
            remove.setColour(TextButton::textColourOffId,Colour(0xffffada3));
            up.setTooltip(String::fromUTF8("Siirrä ylemmäs"));
            down.setTooltip(String::fromUTF8("Siirrä alemmas"));
            remove.setTooltip(String::fromUTF8("Poista efekti. Mikserin kumous ei palauta sitä."));
        }
        void resized()override{
            title.setBounds(0,0,getWidth(),19);
            auto area=getLocalBounds().withTrimmedTop(19).withHeight(24);
            power.setBounds(area.removeFromLeft(33).reduced(1,0));
            remove.setBounds(area.removeFromRight(22).reduced(1,0));
            down.setBounds(area.removeFromRight(22).reduced(1,0));
            up.setBounds(area.removeFromRight(22).reduced(1,0));
            open.setBounds(area.reduced(1,0));
        }
        void paint(Graphics& g)override{
            g.fillAll(Colour(0xff162329));
        }
        void bind(te::ExternalPlugin& p,int j,int count){
            state=p.state;
            auto tag=state.getProperty("loimiQuick").toString();
            auto name=String(j+1)+"  "+(tag.isEmpty()?String():tag+" / ")+p.getName();
            title.setText(name,dontSendNotification);
            title.setTooltip(name);
            title.setColour(Label::textColourId,Colour(!p.isEnabled()?0xff98a6aa:tag.isEmpty()?0xffedf5f5:0xffffc57b));
            open.setTooltip("Avaa "+name);
            power.setButtonText(p.isEnabled()?"On":"Ohi");
            power.setTooltip(p.isEnabled()?"Ohita efekti":"Palauta efekti");
            power.setColour(TextButton::buttonColourId,Colour(p.isEnabled()?0xff367863:0xff49393a));
            up.setEnabled(j>0);down.setEnabled(j+1<count);
        }
    };
    Component fxBody;
    Viewport fxViewport;
    Label emptyChain;
    std::vector<std::unique_ptr<EffectRow>> rows;
    static constexpr int rowHeight=46;
    int countFX=0,meterTop=0;
    std::function<void(int,ValueTree,ValueTree)> recordOrder;
    static String role(int k){return k==0?"EQ":"Comp";}
    te::ExternalPlugin* assigned(int k){
        for(auto* p:s.effects(index))if(p->state.getProperty("loimiQuick").toString()==role(k))return p;
        return nullptr;
    }
    void loadQuick(int k,const File& path,const PluginDescription* desc=nullptr){
        auto* old=assigned(k);
        auto fx=s.effects(index);
        auto* before=old;
        if(!before)for(auto* p:fx){
            if(k==0||p->state.getProperty("loimiQuick").toString()!="EQ"){before=p;break;}
        }
        auto* p=s.install(index,path,false,desc,before);
        p->state.setProperty("loimiQuick",role(k),nullptr);
        if(old){
            p->setEnabled(old->isEnabled());
            editors.erase(old);old->deleteFromParent();s.edit().restartPlayback();
        }
        dirty=true;
    }
    void pick(int k){
        EffectPicker picker;
        DialogWindow::LaunchOptions options;
        options.content.setNonOwned(&picker);
        options.dialogTitle="Loimi / "+role(k);
        options.dialogBackgroundColour=Colour(0xff162329);
        options.resizable=false;
        int result=options.runModal();picker.stopScan();
        if(result==1)loadQuick(k,File(picker.choice.fileOrIdentifier),&picker.choice);
        if(result==2){
            FileChooser chooser("VST3",File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
            if(chooser.browseForFileToOpen())loadQuick(k,chooser.getResult());
        }
    }
    void quickMenu(int k){
        auto folder=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Loimi");
        PluginTags tags;tags.merge(folder.getChildFile("plugin-tags.xml"));
        EffectPicker::Entry cache;
        if(auto db=XmlDocument::parse(folder.getChildFile("plugins-v2.xml")))
            for(auto* item:db->getChildIterator())EffectPicker::read(*item,cache);
        PopupMenu options,others;
        int shown=0;
        for(int pass=0;pass<2;++pass)for(int j=0;j<int(cache.effects.size());++j){
            auto& d=cache.effects[j];
            if(d.isInstrument)continue;
            auto& data=tags.rows[PluginTags::key(d)];
            bool tagged=data.labels.contains(role(k),true);
            bool match=tagged||d.name.containsIgnoreCase(role(k))||
                (k==0?PluginTags::categories(d).contains("EQ",true):d.category.containsIgnoreCase("Dynamics"));
            if(!match||pass!=int(!tagged&&!data.star))continue;
            auto label=(data.star?String("* "):String())+d.name+"  /  "+d.manufacturerName;
            if(shown++<10)options.addItem(100+j,label);
            else others.addItem(100+j,label);
        }
        if(others.getNumItems())options.addSubMenu("Muut",others);
        options.addItem(1,"Kaikki VST3-efektit...");
        if(auto* p=assigned(k)){
            options.addSeparator();
            options.addItem(2,"Ohita",true,!p->isEnabled());
            options.addItem(3,String::fromUTF8("Vaihda EQ ja Comp keskenään"),assigned(1-k)!=nullptr);
            options.addItem(4,"Poista efekti");
        }
        int id=options.showMenu(PopupMenu::Options().withTargetComponent(&quick[k].name));
        if(id>=100){
            auto& d=cache.effects.at(id-100);
            loadQuick(k,File(d.fileOrIdentifier),&d);
        }else if(id==1)pick(k);
        else if(id>1){
            auto* p=assigned(k);if(!p)return;
            if(id==2)p->setEnabled(!p->isEnabled());
            if(id==3){
                auto fx=s.effects(index);
                auto a=std::find(fx.begin(),fx.end(),p),b=std::find(fx.begin(),fx.end(),assigned(1-k));
                if(a==fx.end()||b==fx.end())return;
                int x=int(a-fx.begin()),y=int(b-fx.begin());
                s.swapEffects(index,x,y);
                if(std::abs(x-y)>1)s.swapEffects(index,y+(x<y?-1:1),x);
            }
            if(id==4){editors.erase(p);p->deleteFromParent();s.edit().restartPlayback();}
            dirty=true;
        }
    }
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
        for(int k=0;k<2;++k){
            auto& b=quick[k].name;
            button(b,k?52:6,48,k?58:44);
            b.setButtonText(role(k)+String::fromUTF8(" ▾"));
            b.setTooltip(String::fromUTF8("Valitse tai vaihda pikapaikan efekti / ")+role(k));
            b.onClick=[this,k]{attempt([&]{quickMenu(k);});};
        }
        button(add,112,48,48);
        add.setTooltip(String::fromUTF8("Lisää VST3-efekti"));
        addAndMakeVisible(fxViewport);
        fxViewport.setViewedComponent(&fxBody,false);
        fxViewport.setScrollBarsShown(true,false);
        fxViewport.setScrollBarThickness(10);
        fxBody.addAndMakeVisible(emptyChain);
        emptyChain.setText(String::fromUTF8("Ei efektejä"),dontSendNotification);
        emptyChain.setJustificationType(Justification::centred);
        emptyChain.setColour(Label::textColourId,Colour(0xff94a9ad));
        add.onClick=[this]{
            EffectPicker picker;
            DialogWindow::LaunchOptions options;
            options.content.setNonOwned(&picker);
            options.dialogTitle="Loimi / VST3 FX";
            options.dialogBackgroundColour=Colour(0xff162329);
            options.resizable=false;
            const int result=options.runModal();
            picker.stopScan();
            if(result==1){
                attempt([&]{s.install(index,File(picker.choice.fileOrIdentifier),false,&picker.choice);dirty=true;});
                return;
            }
            if(result!=2)return;
            FileChooser chooser(String::fromUTF8("Lisää VST3-efekti"),File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
            if(chooser.browseForFileToOpen())insert(chooser.getResult());
        };
        if(i>=0){
            button(output,10,183,146);
            output.onClick=[this]{if(reroute)reroute(index);};
            button(mute,10,416,70);button(solo,86,416,70);
            mute.setColour(TextButton::buttonOnColourId,muteLight);
            solo.setColour(TextButton::buttonOnColourId,soloLight);
            for(auto* b:{&mute,&solo})b->setColour(TextButton::textColourOnId,Colour(0xff100f10));
            mute.setClickingTogglesState(true);solo.setClickingTogglesState(true);
            mute.setToggleState(s.track(i).isMuted(false),dontSendNotification);
            solo.setToggleState(s.track(i).isSolo(false),dontSendNotification);
            mute.onClick=[this]{change(2,s.track(index).isMuted(false),mute.getToggleState());s.track(index).setMute(mute.getToggleState());dirty=true;};
            solo.onClick=[this]{change(3,s.track(index).isSolo(false),solo.getToggleState());s.track(index).setSolo(solo.getToggleState());dirty=true;};
        }
        for(auto* slider:{&pan,&volume}){
            slider->onDragStart=[this]{dragging=true;continuation=false;};
            slider->onDragEnd=[this]{dragging=continuation=false;};
            addAndMakeVisible(*slider);
            slider->setColour(Slider::thumbColourId,accent);
            slider->setColour(Slider::trackColourId,accent.darker(.5f));
            slider->setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
            slider->setTextBoxStyle(Slider::TextBoxBelow,true,100,21);
        }
        pan.setRange(-100,100,1);
        pan.textFromValueFunction=[](double v){return v==0?String("C"):String(v<0?"L ":"R ")+String(int(std::abs(v)));};
        pan.setDoubleClickReturnValue(true,0);
        pan.setValue(f->getPan()*100,dontSendNotification);
        pan.updateText();
        pan.onValueChange=[this,f]{change(1,f->getPan(),float(pan.getValue()/100));f->setPan(float(pan.getValue()/100));dirty=true;};
        volume.setLookAndFeel(&faderLook);volume.setSliderStyle(Slider::LinearVertical);
        volume.setRange(0,1,.0001);
        volume.setValue(f->getSliderPos(),dontSendNotification);
        volume.textFromValueFunction=[](double v){
            return v<=0?String("-inf dB"):String(te::volumeFaderPositionToDB(float(v)),1)+" dB";
        };
        volume.updateText();
        volume.setDoubleClickReturnValue(true,te::decibelsToVolumeFaderPosition(0));
        volume.onValueChange=[this,f]{change(0,f->getSliderPos(),float(volume.getValue()));f->setSliderPos(float(volume.getValue()));dirty=true;};
        refresh();resized();startTimerHz(30);
    }
    ~Strip()override{fxViewport.setViewedComponent(nullptr,false);volume.setLookAndFeel(nullptr);}
    void resized()override{
        const int base=getHeight()-40;
        const int listH=std::clamp(getHeight()-343,rowHeight,6*rowHeight);
        fxViewport.setBounds(6,81,154,listH);
        layoutChain();
        pan.setBounds(12,82+listH,142,46);
        if(index>=0)output.setBounds(10,130+listH,146,30);
        meterTop=165+listH;
        volume.setBounds(1,meterTop-4,109,base-meterTop+1);
        mute.setTopLeftPosition(10,base);solo.setTopLeftPosition(86,base);
    }
    void refresh(){
        if(index>=0){
            int d=s.destination(index);
            output.setButtonText("Out > "+(d<0?String("Master"):s.track(d).getName()));
        }
        auto fx=s.effects(index);
        for(int k=0;k<2;++k)
            quick[k].name.setColour(TextButton::buttonColourId,Colour(assigned(k)?0xff625039:0xff30434d));
        countFX=int(fx.size());
        emptyChain.setVisible(countFX==0);
        // Keep controls alive across callbacks, including removal of the last row.
        while(int(rows.size())<countFX){
            int j=int(rows.size());
            auto& r=*rows.emplace_back(std::make_unique<EffectRow>());
            fxBody.addAndMakeVisible(r);
            r.open.onClick=[this,j]{act(j,Action::open);};
            r.up.onClick=[this,j]{act(j,Action::up);};
            r.down.onClick=[this,j]{act(j,Action::down);};
            r.power.onClick=[this,j]{act(j,Action::bypass);};
            r.remove.onClick=[this,j]{act(j,Action::remove);};
        }
        for(int j=0;j<int(rows.size());++j){
            rows[j]->setVisible(j<countFX);
            if(j<countFX)rows[j]->bind(*fx[j],j,countFX);
            else rows[j]->state=ValueTree();
        }
        layoutChain();
    }
    void layoutChain(){
        int h=countFX*rowHeight;
        int w=fxViewport.getWidth()-(h>fxViewport.getHeight()?10:0);
        fxBody.setSize(w,std::max(h,fxViewport.getHeight()));
        emptyChain.setBounds(0,0,w,rowHeight);
        for(int j=0;j<countFX;++j)rows[j]->setBounds(0,j*rowHeight,w,rowHeight);
    }
    enum class Action {open,up,down,bypass,remove};
    void act(int j,Action action){
        attempt([&]{
            auto fx=s.effects(index);
            if(j>=int(fx.size())||rows[j]->state!=fx[j]->state)return;
            auto* p=fx[j];
            if(action==Action::open){openEditor(p);return;}
            if(action==Action::bypass)p->setEnabled(!p->isEnabled());
            else if(action==Action::remove){
                editors.erase(p);p->deleteFromParent();s.edit().restartPlayback();
            }else{
                int target=j+(action==Action::up?-1:1);
                if(target<0||target>=int(fx.size()))return;
                auto a=p->state,b=fx[target]->state;
                s.swapEffects(index,j,target);
                if(recordOrder)recordOrder(index,a,b);
                int y=std::clamp(fxViewport.getViewPositionY(),(target+1)*rowHeight-fxViewport.getHeight(),target*rowHeight);
                fxViewport.setViewPosition(0,y);
            }
            dirty=true;
        });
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
    void openEditor(te::ExternalPlugin* p){
        auto* instance=p->getAudioPluginInstance();
        if(!instance)return;
        auto& w=editors[p];
        if(!w)w=std::make_unique<EditorWindow>(*instance);
        w->setVisible(true);w->toFront(true);
    }
    void openSlot(int slot){
        attempt([&]{
            auto fx=s.effects(index);
            if(slot>=0&&slot<int(fx.size()))openEditor(fx[slot]);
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
        meter.attach(source);meter.poll();repaint(88,meterTop-10,76,getHeight()-meterTop-29);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(index<0?0xff2b3337:0xff202e36));
        g.setColour(index>=0&&index<s.grid.count()?trackColour(s.grid.labels[index],accent):accent);g.fillRect(0,0,getWidth(),3);
        g.setFont(FontOptions(16,Font::bold));
        const bool extra=index>=s.grid.count();
        g.drawText(index<0?String("MASTER"):extra?s.track(index).getName():!s.grid.labels[index].name.empty()?String::fromUTF8(s.grid.labels[index].name.c_str()):String("RAITA ")+String(index+1),10,6,146,22,Justification::centredLeft);
        g.setFont(14.f);g.setColour(Colour(0xffdde6e3));
        g.drawText(index<0?String("Stereo"):extra?(s.kind(index)=="bus"?String("BUS"):String("VST3 OUT")):s.plugins[index]?s.plugins[index]->getName():!s.audio(index).empty()?String("WAV"):String::fromUTF8("—"),10,26,146,21,Justification::centredLeft);
        if(index<0)g.drawText("STEREO OUT",0,getHeight()-40,getWidth(),30,Justification::centred);
        int bottom=getHeight()-71;
        auto y=[this,bottom](float d){return bottom-int(std::clamp((d+60)/63.f,0.f,1.f)*(bottom-meterTop));};
        g.setFont(12.f);
        for(int d:{0,-6,-12,-24,-36,-48,-60})
            g.drawText(String(d),85,y(float(d))-7,28,14,Justification::centredRight);
        for(int ch=0;ch<2;++ch){
            int x=119+ch*16;
            g.setColour(Colour(0xff10191f));g.fillRect(x,meterTop,12,bottom-meterTop);
            int py=y(meter.db[ch]);
            for(auto band:{-60,-6,0}){
                g.setColour(Colour(band==0?0xffff695e:band==-6?0xffffc57b:0xff83ddbb));
                if(py<y(float(band)))g.fillRect(x,py,12,y(float(band))-py);
            }
            g.setColour(Colours::white);g.drawText(ch?"R":"L",x,bottom+1,12,20,Justification::centred);
        }
    }
};

struct Mixer final:DocumentWindow {
    std::map<te::ExternalPlugin*,std::unique_ptr<EditorWindow>> editors;
    struct Body final:Component {
        std::function<void()> widthChanged;
        void resized()override{if(widthChanged)widthChanged();}
    } body;
    TextButton prev{"<"},next{">"},bus{"+ Bussi"};
    Label caption;
    std::vector<std::unique_ptr<Strip>> strips;
    Session& session;
    bool& dirty;
    int page=0,channels=4;
    struct Change {int channel,control;float before,after;std::vector<int> group{};ValueTree fxA{},fxB{};};
    std::deque<Change> past,future;
    TextButton back{"Kumoa"},forward{"Uudelleen"};
    void buttons(){back.setEnabled(!past.empty());forward.setEnabled(!future.empty());}
    std::function<void()> trackSwitchChanged;
    void record(int channel,int control,float a,float b,bool same,std::vector<int> group={}){
        if(same&&!past.empty()&&past.back().channel==channel&&past.back().control==control)
            past.back().after=b;
        else{
            if(past.size()>=128)past.pop_front();
            past.push_back({channel,control,a,b,std::move(group)});
        }
        future.clear();buttons();
        if((control==2||control==3)&&trackSwitchChanged)trackSwitchChanged();
    }
    void history(bool redo){
        for(auto& strip:strips)if(strip->dragging)return;
        auto& from=redo?future:past;
        if(from.empty())return;
        auto a=from.back();
        float value=redo?a.after:a.before;
        if(a.control==0)session.fader(a.channel)->setSliderPos(value);
        if(a.control==1)session.fader(a.channel)->setPan(value);
        if(a.control==2||a.control==3){
            auto apply=[&](int i){
                if(a.control==2)session.track(i).setMute(value!=0);
                else session.track(i).setSolo(value!=0);
            };
            if(a.group.empty())apply(a.channel);
            else for(int i:a.group)apply(i);
        }
        if(a.control==4){
            auto fx=session.effects(a.channel);
            int x=-1,y=-1;
            for(int j=0;j<int(fx.size());++j){
                if(fx[j]->state==a.fxA)x=j;
                if(fx[j]->state==a.fxB)y=j;
            }
            if(x<0||y<0||std::abs(x-y)!=1){from.pop_back();buttons();return;}
            session.swapEffects(a.channel,x,y);
        }
        (redo?past:future).push_back(a);from.pop_back();
        if(a.channel>=0)page=a.channel/channels;
        dirty=true;buttons();refresh();
        if((a.control==2||a.control==3)&&trackSwitchChanged)trackSwitchChanged();
    }
    Mixer(Session& s,bool& modified,int active):DocumentWindow("Loimi  /  Mikseri",Colour(0xff121c22),closeButton),
        session(s),dirty(modified),page(active/4){
        setUsingNativeTitleBar(true);
        body.setSize(872,680);setContentNonOwned(&body,true);
        body.addAndMakeVisible(prev);body.addAndMakeVisible(next);body.addAndMakeVisible(caption);body.addAndMakeVisible(bus);
        prev.setBounds(10,8,42,30);next.setBounds(58,8,42,30);bus.setBounds(108,8,85,30);
        body.addAndMakeVisible(back);body.addAndMakeVisible(forward);
        back.setBounds(198,8,66,30);forward.setBounds(268,8,88,30);
        back.onClick=[this]{history(false);};forward.onClick=[this]{history(true);};buttons();
        bus.onClick=[this]{modify([this]{return session.addBus();});};
        prev.onClick=[this]{--page;refresh();};next.onClick=[this]{++page;refresh();};
        setResizable(true,true);
        setResizeLimits(380,435,188+171*maxTracks,1800);
        body.widthChanged=[this]{
            caption.setBounds(362,8,std::max(0,body.getWidth()-371),30);
            for(auto& strip:strips)strip->setSize(166,body.getHeight()-57);
            int nextCount=std::clamp((body.getWidth()-188)/171,1,int(maxTracks));
            if(nextCount==channels)return;
            page=page*channels/nextCount;
            channels=nextCount;
            refresh();
        };
        body.widthChanged();refresh();centreWithSize(getWidth(),getHeight());
    }
    template<typename Fn>void modify(Fn action){
        try{
            past.clear();future.clear();buttons();
            int target=action();dirty=true;
            page=std::max(0,target)/channels;
        }catch(const std::exception& e){
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Loimi",String::fromUTF8(e.what()));
        }
        refresh();
    }
    void routing(int i){
        if(i<0||i>=session.mixCount())return;
        PopupMenu options;
        auto current=session.destination(i);
        options.addItem(1,"Master",true,current<0);
        for(int j=session.grid.count();j<session.mixCount();++j)
            if(session.kind(j)=="bus")
                options.addItem(100+j,session.track(j).getName(),session.canRoute(i,j),current==j);
        options.addSeparator();
        if(i<session.grid.count()&&session.plugins[i]){
            if(session.rack(i))options.addItem(3,String::fromUTF8("Sulje lisälähdöt..."));
            else options.addItem(2,String::fromUTF8("Avaa VST3-lisälähdöt"));
        }
        if(session.kind(i)=="bus")options.addItem(4,String::fromUTF8("Poista tyhjä bussi"));
        const int choice=options.showMenu(PopupMenu::Options());
        if(!choice)return;
        if(choice==3&&!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi",
            String::fromUTF8("Lisälähtöjen kanavat ja niiden miksaus poistetaan. Jatketaanko?"),"Sulje","Peru"))return;
        modify([&]{
            if(choice==2){int start=session.mixCount();session.splitOutputs(i);return start;}
            if(choice==3)session.joinOutputs(i);
            else if(choice==4)session.deleteBus(i);
            else session.route(i,choice==1?-1:choice-100);
            return i;
        });
    }
    void refresh(){
        strips.clear();
        int n=session.mixCount();
        page=std::clamp(page,0,(n-1)/channels);
        int end=std::min(n,page*channels+channels);
        prev.setEnabled(page>0);next.setEnabled(end<n);
        caption.setText("KANAVAT   "+String(page*channels+1)+String::fromUTF8(" – ")+String(end)+"   /   "+String(n)
            +String::fromUTF8("        Pudota efekti kanavalle     •     Kaksoisnapsautus palauttaa 0 dB tai keskikohdan"),dontSendNotification);
        auto add=[&](int i,int x){
            auto& strip=strips.emplace_back(std::make_unique<Strip>(session,i,dirty,editors));
            body.addAndMakeVisible(*strip);strip->setBounds(x,47,166,body.getHeight()-57);
            strip->recordChange=[this](int channel,int control,float a,float b,bool same){
                record(channel,control,a,b,same);
            };
            strip->recordOrder=[this](int channel,ValueTree a,ValueTree b){
                record(channel,4,0,0,false);
                past.back().fxA=a;past.back().fxB=b;
            };
            strip->reroute=[this](int source){
                Component::SafePointer<Mixer> safe(this);
                MessageManager::callAsync([safe,source]{if(safe!=nullptr)safe->routing(source);});
            };
        };
        for(int i=page*channels;i<end;++i)add(i,10+(i%channels)*171);
        add(-1,12+171*channels);
    }
    std::function<bool(const KeyPress&)> transportKey;
    bool keyPressed(const KeyPress& key)override{
        const int code=key.getKeyCode();
        if(!key.getModifiers().isAnyModifierKeyDown()&&(code=='E'||(code>='1'&&code<='9'))){
            for(auto& strip:strips)if(strip->isMouseOver(true)){
                strip->openSlot(code=='E'?0:code-'1');
                return true;
            }
        }
        if(key.getModifiers().isCtrlDown()&&(key.getKeyCode()=='Z'||key.getKeyCode()=='Y')){
            history(key.getKeyCode()=='Y'||key.getModifiers().isShiftDown());return true;
        }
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
