// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "WaveCapture.h"
namespace loimi::tracker {
using namespace juce;
struct WaveView final:Component,private ChangeListener {
    Session& s;
    const int track;
    bool& dirty;
    AudioFormatManager formats;
    AudioThumbnailCache cache{8};
    AudioThumbnail thumb{256,formats,cache};
    Wave* current=nullptr;
    String hint,inputID;
    double a=0,b=0,cursor=0;
    bool capturing=false;
    std::function<void()> browse,settings,record;
    std::array<TextButton,14> controls;
    static String utf(const char* x){return String::fromUTF8(x);}
    WaveView(Session& session,int i,bool& modified):s(session),track(i),dirty(modified){
        formats.registerBasicFormats();thumb.addChangeListener(this);
        const char* names[]={"+ WAV","Klippi","Tulo","Laitteet","REC","Kuuntele","Kohdista","Rajaa",
                             "Palauta","Kopioi","-1 dB","+1 dB","Häivytys","Poista"};
        for(int j=0;j<int(controls.size());++j){
            auto& btn=controls[j];btn.setButtonText(utf(names[j]));
            btn.setColour(TextButton::buttonColourId,Colour(j==4?0xff963a41:0xff30434d));
            btn.setMouseClickGrabsKeyboardFocus(false);addAndMakeVisible(btn);
            btn.onClick=[this,j]{
                try{action(j);}catch(const std::exception& e){hint=utf(e.what());}
                repaint();
            };
        }
        cursor=s.grid.song.seconds(s.grid.offset(s.grid.part)+s.grid.cursor.y);
        auto list=s.audio(track);
        select(list.empty()?nullptr:list.front());
    }
    ~WaveView()override{thumb.removeChangeListener(this);}
    void changeListenerCallback(ChangeBroadcaster*)override{repaint();}
    void resized()override{
        int width=(getWidth()-32)/7;
        for(int j=0;j<14;++j)controls[j].setBounds(16+j%7*width,8+j/7*39,width-5,34);
    }
    void select(Wave* w){
        current=w;a=b=0;thumb.clear();
        for(int j=5;j<14;++j)controls[j].setEnabled(w!=nullptr);
        hint=utf("Napsauta aikajanaa asettaaksesi kohdan. Vedä alue aaltomuodosta ja paina Rajaa.");
        if(!w){hint=utf("Pudota WAV tähän tai valitse äänitulo ja paina REC. Kuuntele tuloa äänikortilta.");return;}
        auto f=w->getOriginalFile();
        if(f.existsAsFile())thumb.setSource(new FileInputSource(f));
        else hint="WAV puuttuu / "+f.getFullPathName();
        repaint();
    }
    void add(const File& file){
        s.transport().stop(false,false);
        auto* clip=addWave(s.track(track),file,cursor);
        future.clear();dirty=true;select(clip);
    }
    void chooseInput(){
        auto& dm=s.host.engine.getDeviceManager();
        auto inputs=dm.getWaveInputDevices();
        PopupMenu menu;int i=0;
        for(auto* in:inputs)menu.addItem(++i,in->getName(),true,in->getDeviceID()==inputID);
        menu.addSeparator();menu.addItem(10001,"Mono");menu.addItem(10002,"Stereo");
        int id=menu.showMenu(PopupMenu::Options().withTargetComponent(&controls[2]));
        if(!id)return;
        if(id>=10001){
            dm.setAllWaveInputsToNumChannels(id-10000);
            inputID.clear();controls[2].setButtonText("Tulo");
            hint=utf("Valitse Tulo-valikosta kanava. Jos tuloja ei näy, tarkista Laitteet.");return;
        }
        auto* in=inputs.at(id-1);
        inputID=in->getDeviceID();controls[2].setButtonText(in->getName());
        in->setMonitorMode(te::InputDevice::MonitorMode::off);
        in->setEnabled(true);
        hint=utf("REC aloittaa merkistä. F8 lopettaa. Kuuntele tuloa äänikortilta.");
    }
    struct Snapshot {
        Wave* clip;
        std::decay_t<decltype(std::declval<Wave&>().getPosition())> position;
        float gain;
        double fadeIn,fadeOut;
        explicit Snapshot(Wave& w):clip(&w),position(w.getPosition()),gain(w.getGainDB()),
            fadeIn(w.getFadeIn().inSeconds()),fadeOut(w.getFadeOut().inSeconds()){}
    };
    std::deque<Snapshot> past,future;
    void history(bool redo){
        auto& from=redo?future:past;
        if(from.empty()||capturing)return;
        auto state=from.back();
        auto clips=s.audio(track);
        if(std::find(clips.begin(),clips.end(),state.clip)==clips.end()){past.clear();future.clear();return;}
        s.transport().stop(false,false);
        auto& w=*state.clip;
        (redo?past:future).emplace_back(w);from.pop_back();
        w.setPosition(state.position);w.setGainDB(state.gain);
        w.setFadeIn(duration(state.fadeIn));w.setFadeOut(duration(state.fadeOut));
        select(&w);dirty=true;s.edit().restartPlayback();
        hint=redo?"Tehty uudelleen   /   Ctrl+Z":"Kumottu   /   Ctrl+Y";repaint();
    }
    void action(int j){
        if(capturing)return;
        if(j==0){browse();return;}
        if(j==1){
            auto list=s.audio(track);PopupMenu items;int id=0;
            for(auto* w:list)items.addItem(++id,String(w->getPosition().getStart().inSeconds(),3)+" s   "+w->getName(),true,w==current);
            if(list.empty())return;
            int k=items.showMenu(PopupMenu::Options().withTargetComponent(&controls[1]));
            if(k)select(list.at(k-1));
            return;
        }
        if(j==2){chooseInput();return;}
        if(j==3){settings();inputID.clear();controls[2].setButtonText("Tulo");return;}
        if(j==4){record();return;}
        if(!current)return;
        auto& w=*current;
        auto p=w.getPosition();auto& t=s.transport();
        t.stop(false,false);
        if(j==5){
            auto range=p.time;
            if(a!=b)range={p.getStart()+duration(std::min(a,b)),p.getStart()+duration(std::max(a,b))};
            if(range.getLength().inSeconds()<.05)range=p.time;
            t.setLoopRange(range);t.looping=true;t.setPosition(range.getStart());t.play(false);
            hint="F8   Stop";return;
        }
        Snapshot before(w);
        if(j==6)w.setStart(timeAt(cursor),false,true);
        if(j==7){crop(w,std::min(a,b),std::max(a,b));a=b=0;}
        if(j==8){
            auto length=te::AudioFile(s.host.engine,w.getOriginalFile()).getLength();
            check(length>0,"WAV puuttuu");
            auto start=std::max(0.,p.getStart().inSeconds()-p.offset.inSeconds());
            w.setPosition({.time={timeAt(start),timeAt(start+length)},.offset=duration(0)});
            a=b=0;
        }
        if(j==9){
            auto* copy=addWave(s.track(track),w.getOriginalFile(),cursor,p.offset.inSeconds(),p.time.getLength().inSeconds());
            copy->setGainDB(w.getGainDB());copy->setFadeIn(w.getFadeIn());copy->setFadeOut(w.getFadeOut());
            select(copy);
        }
        if(j==10||j==11)w.setGainDB(std::clamp(w.getGainDB()+(j==10?-1.f:1.f),-60.f,6.f));
        if(j==12){
            PopupMenu menu;int id=0;
            for(int ms:{0,5,20,100,500,1000})menu.addItem(++id,String(ms)+" ms");
            int k=menu.showMenu(PopupMenu::Options().withTargetComponent(&controls[12]));
            if(!k)return;
            const double times[]={0,.005,.02,.1,.5,1};
            auto fade=duration(std::min(times[k-1],p.time.getLength().inSeconds()*.5));
            w.setFadeIn(fade);w.setFadeOut(fade);
        }
        if(j==13){
            if(!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi",
                utf("Poista klippi raidalta? WAV-tiedosto jää levylle."),"Poista","Peru"))return;
            select(nullptr);w.removeFromParent();auto list=s.audio(track);
            if(!list.empty())select(list.front());
        }
        if(j==13)past.clear();
        else if(j!=9){
            if(past.size()>=128)past.pop_front();
            past.push_back(before);
        }
        future.clear();
        dirty=true;s.edit().restartPlayback();
    }
    juce::Rectangle<int> timeline()const{return {20,127,getWidth()-40,60};}
    juce::Rectangle<int> waveBox()const{return {20,238,getWidth()-40,std::max(44,getHeight()-314)};}
    double extent(){return std::max(s.songEnd(),cursor);}
    double fraction(int x){return std::clamp(double(x-20)/timeline().getWidth(),0.,1.);}
    void mouseDown(const MouseEvent& e)override{
        if(capturing)return;
        if(timeline().contains(e.getPosition())){
            cursor=fraction(e.x)*extent();
            if(!e.mods.isShiftDown())cursor=std::round(cursor/s.grid.song.seconds(1))*s.grid.song.seconds(1);
            for(auto* w:s.audio(track))if(w->getPosition().time.contains(timeAt(cursor))){select(w);break;}
        }else if(current&&waveBox().contains(e.getPosition()))
            a=b=fraction(e.x)*current->getPosition().time.getLength().inSeconds();
        repaint();
    }
    void mouseDrag(const MouseEvent& e)override{
        if(!capturing&&current&&waveBox().contains(e.getMouseDownPosition())){
            b=fraction(e.x)*current->getPosition().time.getLength().inSeconds();repaint();
        }
    }
    void paint(Graphics& g)override{
        const Colour mint(0xff83ddbb),paper(0xfff1ecda),amber(0xfff5bc76),bg(0xff223139);
        g.fillAll(Colour(0xff141e24));g.setFont(16.f);
        auto line=[&](int y,String text,Colour col){
            g.setColour(col);g.drawText(text,20,y,getWidth()-40,26,Justification::centredLeft);
        };
        auto area=timeline(),box=waveBox();
        double end=extent();
        auto x=[&](double sec){return area.getX()+int(area.getWidth()*sec/end);};
        auto& t=s.transport();double pos=t.getPosition().inSeconds();
        line(91,"Raita "+String(track+1)+"     /     Merkki "+String(cursor,3)+" s     /     "+String(end,2)+" s     /     "+String(int(s.audio(track).size()))+utf(" klippiä     /     Shift + napsautus ilman riviruudukkoa"),paper);
        g.setColour(bg);g.fillRect(area);g.fillRect(box);
        g.setColour(Colour(0xff45616a));
        for(int row=0;row<s.grid.total();row+=16)g.drawVerticalLine(x(s.grid.song.seconds(row)),127,187);
        for(auto* w:s.audio(track)){
            auto p=w->getPosition();int l=x(p.getStart().inSeconds()),r=x(p.getEnd().inSeconds());
            g.setColour(current==w?mint:Colour(0xff557786));g.fillRect(l,137,std::max(2,r-l),40);
            g.setColour(Colours::black);if(r-l>26)g.drawText(w->getName(),l+6,137,r-l-12,40,Justification::centredLeft);
        }
        g.setColour(amber);g.fillRect(x(cursor),124,2,66);
        if(t.isPlaying()){g.setColour(paper);g.fillRect(x(pos),124,2,66);}
        if(current){
            auto p=current->getPosition();double len=p.time.getLength().inSeconds(),off=p.offset.inSeconds();
            line(200,current->getName()+"    /    "+String(p.getStart().inSeconds(),3)+" s    /    "+String(len,3)+" s    /    "+String(current->getGainDB(),1)+" dB    /    Fade "+String(current->getFadeIn().inSeconds()*1000,1)+" ms",paper);
            g.setColour(mint);thumb.drawChannels(g,box,off,off+len,1.f);
            auto px=[&](double v){return box.getX()+int(box.getWidth()*v/std::max(.000001,len));};
            g.setColour(amber.withAlpha(.3f));g.fillRect(px(std::min(a,b)),box.getY(),std::abs(px(b)-px(a)),box.getHeight());
            if(t.isPlaying()&&p.time.contains(timeAt(pos))){
                g.setColour(paper);g.fillRect(px(pos-p.getStart().inSeconds()),box.getY(),2,box.getHeight());
            }
        }else line(248,"+ WAV    /    REC",mint);
        line(getHeight()-66,capturing?"REC    "+String(pos,2)+" s    /    F8 Stop    /    Esc Peru":hint,amber);
        line(getHeight()-36,utf("Kohdista siirtää klipin alun merkkiin. Palauta avaa koko lähteen. F2 tracker    F4 automaatio    Ctrl+M mikseri"),paper);
    }
};
}
