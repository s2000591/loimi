// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
namespace loimi::tracker {
using namespace juce;
struct AutomationView final:Component,private Timer {
    Session& s;
    int track;
    bool& dirty;
    // Keep an identity, never a borrowed processor pointer across UI events.
    struct Target { ValueTree owner; String id,name; bool active; };
    Target target;
    EnvelopeHistory history;
    std::optional<Envelope> draft;
    int moving=-1,selected=-1;
    bool whole=false;
    int snapStep=rowTicks;
    double position=-1;
    String hint;
    TextButton choose,learn,back,forward,range,snap,undoButton,redoButton,bypass,clear;
    std::function<void(int)> selectPart;
    std::function<void()> lastTouched;

    AutomationView(Session& session,int index,bool& modified):s(session),track(index),dirty(modified){
        setWantsKeyboardFocus(true);
        auto button=[&](TextButton& b,String label,auto fn){
            addAndMakeVisible(b);b.setButtonText(label);b.onClick=fn;
            b.setColour(TextButton::buttonColourId,Colour(0xff30434d));
            b.setColour(TextButton::buttonOnColourId,Colour(0xffa14337));
            b.setMouseClickGrabsKeyboardFocus(false);
        };
        button(choose,"Parametri",[this]{menu();});
        button(learn,"Viimeisin",[this]{if(lastTouched)lastTouched();});
        button(back,"<",[this]{part(-1);});button(forward,">",[this]{part(1);});
        button(range,"Kappale",[this]{whole=!whole;refresh();});
        button(snap,"1/16",[this]{
            PopupMenu m;
            const int steps[]={ppq,rowTicks,60,1};
            const char* names[]={"1/4","1/16","1/64","Vapaa"};
            for(int i=0;i<4;i++)m.addItem(i+1,names[i],true,steps[i]==snapStep);
            int k=m.showMenu(PopupMenu::Options().withTargetComponent(&snap));
            if(k>0){snapStep=steps[k-1];snap.setButtonText(names[k-1]);}
        });
        button(undoButton,"Kumoa",[this]{undo(false);});
        button(redoButton,"Uudelleen",[this]{undo(true);});
        button(bypass,"Ohita",[this]{
            auto e=history.current;e.bypass=!e.bypass;commit(std::move(e));
        });
        button(clear,String::fromUTF8("Tyhjennä"),[this]{
            if(AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi",
                String::fromUTF8("Poistetaanko koko kappaleen käyrä? ")+target.name,"Poista","Peru"))
                commit({});
        });
        auto all=targets();
        auto it=std::find_if(all.begin(),all.end(),[](auto& t){return t.active;});
        if(!all.empty())select(it==all.end()?all.front():*it);
        startTimerHz(30);
    }
    void resized()override{
        int w=getWidth();
        choose.setBounds(16,6,w-562,34);
        learn.setBounds(w-540,6,96,34);back.setBounds(w-436,6,36,34);
        range.setBounds(w-396,6,145,34);forward.setBounds(w-247,6,36,34);
        snap.setBounds(w-204,6,80,34);bypass.setBounds(w-117,6,101,34);
        undoButton.setBounds(w-322,getHeight()-46,86,32);
        redoButton.setBounds(w-232,getHeight()-46,106,32);
        clear.setBounds(w-116,getHeight()-46,100,32);
    }
    template<class F> void visit(F fn){
        if(auto* p=s.plugins[track])fn(*p,p->getName());
        for(int i:{track,-1}){
            String name=i<0?"Master":"Raita "+String(i+1);
            fn(*s.fader(i),name);
            int j=0;
            for(auto* p:s.effects(i))fn(*p,name+" FX "+String(++j)+"  "+p->getName());
        }
    }
    std::vector<Target> targets(){
        std::vector<Target> out;
        visit([&](te::Plugin& plugin,String title){
            auto add=[&](Parameter& p,String name){
                out.push_back({plugin.state,p.paramID,title+"   /   "+name,p.hasAutomationPoints()});
            };
            if(auto* f=dynamic_cast<te::VolumeAndPanPlugin*>(&plugin)){
                add(*f->volParam,"Voimakkuus");add(*f->panParam,"Panorointi");
            }else if(auto* ext=dynamic_cast<te::ExternalPlugin*>(&plugin)){
                for(auto* p:plugin.getAutomatableParameters())
                    if(p!=ext->dryGain.get()&&p!=ext->wetGain.get())add(*p,p->getParameterName());
                add(*ext->dryGain,"Dry");add(*ext->wetGain,"Wet");
            }
        });
        return out;
    }
    Parameter* resolve(const Target& t){
        Parameter* result=nullptr;
        visit([&](te::Plugin& p,String){
            if(p.state==t.owner)result=p.getAutomatableParameterByID(t.id).get();
        });
        return result;
    }
    bool useGesture(te::ExternalPlugin& plugin,int index){
        for(auto& t:targets())if(t.owner==plugin.state&&t.id==String(index)){
            select(t);return true;
        }
        return false;
    }
    void menu(){
        auto all=targets();
        PopupMenu m,group;
        String groupName;
        int n=0;
        for(auto& t:all){
            auto name=t.name.upToFirstOccurrenceOf("   /   ",false,false);
            if(name!=groupName){
                if(groupName.isNotEmpty())m.addSubMenu(groupName,group);
                group=PopupMenu{};groupName=name;
            }
            group.addItem(++n,(t.active?String::fromUTF8("●  "):String())
                +t.name.fromFirstOccurrenceOf("   /   ",false,false),true,t.owner==target.owner&&t.id==target.id);
        }
        if(groupName.isNotEmpty())m.addSubMenu(groupName,group);
        int k=m.showMenu(PopupMenu::Options().withTargetComponent(&choose));
        if(k>0)select(all[k-1]);
    }
    void select(Target t){
        if(auto* p=resolve(t)){
            hint={};
            if(target.owner!=t.owner||target.id!=t.id){
                history={};history.current=readEnvelope(*p,s.grid.song.bpm);
            }
            target=std::move(t);choose.setButtonText(target.name+String::fromUTF8("   ▾"));
            refresh();
        }
    }
    void part(int d){
        if(selectPart)selectPart(std::clamp(s.grid.part+d,0,int(s.grid.order.size())-1));
        whole=false;refresh();
    }
    int beginTick()const{return whole?0:s.grid.offset(s.grid.part)*rowTicks;}
    int endTick()const{return whole?s.grid.midiEnd()*rowTicks:beginTick()+s.grid.song.length*rowTicks;}
    void refresh(){
        draft.reset();moving=selected=-1;
        undoButton.setEnabled(!history.past.empty());redoButton.setEnabled(!history.future.empty());
        clear.setEnabled(!history.current.points.empty());bypass.setEnabled(clear.isEnabled());
        bypass.setToggleState(history.current.bypass,dontSendNotification);
        back.setEnabled(s.grid.part>0);forward.setEnabled(s.grid.part+1<int(s.grid.order.size()));
        range.setButtonText(whole?"Koko kappale":"Osa "+String(s.grid.part+1)+" / "+String(int(s.grid.order.size())));
        repaint();
    }
    void write(){
        if(auto* p=resolve(target)){
            writeEnvelope(*p,history.current,s.grid.song.bpm);dirty=true;
        }
        refresh();
    }
    void commit(Envelope e){
        if(e.points.empty())e.bypass=false;
        if(resolve(target)&&history.commit(std::move(e)))write();
        else refresh();
    }
    void undo(bool redo){
        if(resolve(target)&&history.undo(redo))write();
    }
    void remove(int i){
        auto e=history.current;
        if(i>=0&&i<int(e.points.size())){e.points.erase(e.points.begin()+i);commit(std::move(e));}
    }
    juce::Rectangle<float> area()const{return {68,92,float(getWidth()-100),float(getHeight()-174)};}
    float x(double tick)const{return area().getX()+float((tick-beginTick())/(endTick()-beginTick()))*area().getWidth();}
    float y(float v)const{return area().getBottom()-v*area().getHeight();}
    int nearest(juce::Point<float> pt)const{
        int result=-1,i=0;
        float best=11;
        for(auto k:history.current.points){
            auto dist=pt.getDistanceFrom({x(k.tick),y(k.level)});
            if(dist<best&&k.tick>=beginTick()&&k.tick<=endTick()){result=i;best=dist;}
            ++i;
        }
        return result;
    }
    void mouseDown(const MouseEvent& e)override{
        grabKeyboardFocus();hint={};selected=-1;
        if(!area().expanded(10).contains(e.position)||!resolve(target))return;
        int i=nearest(e.position);
        if(e.mods.isRightButtonDown()){remove(i);return;}
        moving=selected=i;
        if(i<0)mouseDrag(e);
        repaint();
    }
    void mouseDrag(const MouseEvent& e)override{
        if(!area().expanded(10).contains(e.getMouseDownPosition().toFloat())||
           !e.mods.isLeftButtonDown()||!resolve(target))return;
        auto r=area();
        double t=beginTick()+(e.position.x-r.getX())/r.getWidth()*(endTick()-beginTick());
        Knot k{Envelope::snap(t,e.mods.isShiftDown()?1:snapStep,beginTick(),endTick()),
               std::clamp((r.getBottom()-e.position.y)/r.getHeight(),0.f,1.f)};
        draft=history.current;
        if(moving>=0)draft->points.erase(draft->points.begin()+moving);
        selected=draft->put(k);repaint();
    }
    void mouseUp(const MouseEvent&)override{
        int keep=selected;
        if(draft)commit(std::move(*draft));
        moving=-1;selected=keep;repaint();
    }
    void timerCallback()override{
        auto& t=s.transport();
        double now=t.isPlaying()?t.getPosition().inSeconds()*s.grid.song.bpm*ppq/60.:-1.;
        if(now!=position||!resolve(target)){position=now;repaint();}
    }
    void paint(Graphics& g)override;
};
}

namespace loimi::tracker {
inline void AutomationView::paint(Graphics& g){
    const Colour ink(0xff141e24),paper(0xfff1ecda),muted(0xff9cb0b9),mint(0xff83ddbb),amber(0xffffc57b);
    g.fillAll(ink);
    g.setFont(15.f);
    auto* p=resolve(target);
    if(!p){
        g.setColour(amber);g.drawText(String::fromUTF8("Kohde poistettu. Valitse uusi parametri."),getLocalBounds(),Justification::centred);return;
    }
    const auto& env=draft?*draft:history.current;
    auto r=area();
    g.setColour(Colour(0xff1e2c34));g.fillRect(r);
    int start=beginTick(),end=endTick();
    int stride=rowTicks;
    while(x(start+stride)-x(start)<13)stride*=2;
    for(int tick=start;tick<=end;tick+=stride){
        bool major=(tick-start)%(stride*4)==0;
        g.setColour(Colour(major?0xff42555c:0xff293a42));
        g.drawVerticalLine(int(x(tick)),r.getY(),r.getBottom());
        if(major){
            g.setColour(muted);
            g.drawText(String((tick-start)/rowTicks),int(x(tick))-30,66,60,22,Justification::centred);
        }
    }
    if(whole)for(int j=0;j<int(s.grid.order.size());++j){
        auto at=x(s.grid.offset(j)*rowTicks);
        g.setColour(amber.withAlpha(.6f));g.drawVerticalLine(int(at),r.getY(),r.getBottom());
        if(x(s.grid.offset(j+1)*rowTicks)-at>60)
            g.drawText("Osa "+String(j+1),int(at),44,76,21,Justification::centredLeft);
    }
    for(int i=0;i<=4;++i){
        float v=i*.25f;
        g.setColour(Colour(0xff43545b));g.drawHorizontalLine(int(y(v)),r.getX(),r.getRight());
        g.setColour(muted);g.drawText(String(i*25)+" %",2,int(y(v))-10,56,20,Justification::centredRight);
    }
    float base=p->getCurrentNormalisedValue();
    Colour line=env.bypass?muted:mint;
    Path path;
    path.startNewSubPath(x(start),y(env.at(start,base)));
    for(auto k:env.points)if(k.tick>start&&k.tick<end)path.lineTo(x(k.tick),y(k.level));
    path.lineTo(x(end),y(env.at(end,base)));
    auto fill=path;fill.lineTo(x(end),r.getBottom());fill.lineTo(x(start),r.getBottom());fill.closeSubPath();
    g.setColour(line.withAlpha(.11f));g.fillPath(fill);
    g.setColour(env.points.empty()?muted:line);g.strokePath(path,PathStrokeType(2.f));
    for(int i=0;i<int(env.points.size());++i){
        auto k=env.points[i];if(k.tick<start||k.tick>end)continue;
        float radius=i==selected?7:5;
        g.setColour(i==selected?amber:line);g.fillEllipse(x(k.tick)-radius,y(k.level)-radius,2*radius,2*radius);
    }
    if(position>=start&&position<=end){
        g.setColour(amber);g.drawVerticalLine(int(x(position)),r.getY(),r.getBottom());
        float v=env.at(int(position),base);
        g.fillEllipse(x(position)-4,y(v)-4,8,8);
    }
    String status=String::fromUTF8("Lisää napsauttamalla    /    Siirrä vetämällä    /    Oikea poistaa    /    Shift vapauttaa ruudukosta");
    if(selected>=0&&selected<int(env.points.size())){
        auto k=env.points[selected];
        status="Rivi "+String((k.tick-start)/rowTicks)+"  +"+String(k.tick%rowTicks)+"    /    "+
            String(k.level*100,1)+" %    /    "+p->valueToString(p->valueRange.convertFrom0to1(k.level));
    }
    if(hint.isNotEmpty())status=hint;
    g.setColour(paper);g.drawText(status,18,getHeight()-71,getWidth()-36,22,Justification::centredLeft);
    g.setColour(env.bypass?amber:muted);
    g.drawText((env.bypass?String("OHITETTU    /    "):String())+String(int(env.points.size()))+
        String::fromUTF8(" pistettä koko kappaleessa     •     Aika riveinä     •     1/4 = 4 riviä"),
        18,getHeight()-46,getWidth()-350,32,Justification::centredLeft);
}
}
