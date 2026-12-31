// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
#include "PhraseInfo.h"
namespace loimi::tracker {
using namespace juce;
struct PhraseBrowser final:Component,private ListBoxModel,private Timer {
    Session& s;Grid& g;int target;
    State original;
    bool wasPlaying,wasLooping,previewed=false,touched=false;
    double oldPos,oldA,oldB,last=-1;
    int pending=-1,playing=-1,shift=0;
    struct Row {int track,id,rows,uses;bool drums,star;String title,notes,name;};
    std::vector<Row> items;
    std::vector<int> matches;
    ComboBox filter,mode,timing;
    ListBox list{"Kuviot",this};
    TextButton hear{"Kuuntele"},pause{"Seis"},ok{String::fromUTF8("Ota käyttöön")},cancel{"Peru"},
        star{String::fromUTF8("Tähti")},rename{"Nimi"},minus{"-"},plus{"+"},keep{"Tallenna kopio"};
    Label title,status,amount;
    std::vector<std::pair<int,bool>> solos;
    static String utf(const char* x){return String::fromUTF8(x);}
    int selected()const{
        int i=list.getSelectedRow();return i<0||i>=int(matches.size())?-1:matches[i];
    }
    PhraseBrowser(Session& session,int t):s(session),g(s.grid),target(t),original(g){
        auto& tr=s.transport();wasPlaying=tr.isPlaying();wasLooping=tr.looping.get();
        oldPos=tr.getPosition().inSeconds();auto range=tr.getLoopRange();
        oldA=range.getStart().inSeconds();oldB=range.getEnd().inSeconds();
        auto trackName=[&](int i){
            auto& name=g.labels[i].name;
            return String(i+1)+"  "+(!name.empty()?utf(name.c_str()):s.plugins[i]?s.plugins[i]->getName():String("MIDI"));
        };
        for(int i=0;i<g.count();++i){
            for(int j=0;j<int(g.bank[i].size());++j){
                auto& p=*g.bank[i][j];int uses=0,len=0;
                for(auto& a:g.order)if(a.ids[i]==j){++uses;len=std::max(len,a.length);}
                int rows=p.loop?p.loop:len?len:capacity;
                PhraseInfo info(p,rows);if(!info.count)continue;
                bool drum=g.labels[i].drums;
                auto desc=drum?String(info.count)+" iskua":utf((info.chords.empty()?info.notes:info.chords).c_str());
                items.push_back({i,j,rows,uses,drum,p.star,trackName(i)+"   /   "+String(j+1),desc,utf(p.name.c_str())});
            }
        }
        std::stable_sort(items.begin(),items.end(),[&](const Row& a,const Row& b){
            auto rank=[&](const Row& r){return (r.track==target?0:r.drums==g.labels[target].drums?2:4)+int(!r.star);};
            return rank(a)<rank(b);
        });
        setSize(726,488);setWantsKeyboardFocus(true);
        auto show=[&](Component& c,int x,int y,int w,int h=30){addAndMakeVisible(c);c.setBounds(x,y,w,h);};
        show(title,10,5,700);title.setText(utf("Kohde:   ")+trackName(target)+"    /    Osa "+String(g.part+1),dontSendNotification);
        show(filter,14,40,186);show(mode,208,40,232);show(timing,448,40,264);
        filter.addItemList(StringArray{"Sopivat","Kaikki","Suosikit",utf("Käyttämättömät"),"Oma raita"},1);
        mode.addItemList(StringArray{"Kappaleessa","Kohdesoitin yksin",utf("Lähderaita yksin")},1);
        timing.addItemList(StringArray{"Heti","Seuraavalla tahdilla","Seuraavalla kierroksella"},1);
        for(auto* c:{&filter,&mode,&timing})c->setSelectedId(1,dontSendNotification);
        filter.onChange=[this]{stopPreview();populate();};
        mode.onChange=[this]{if(previewed){stopPreview();request(true);}};
        show(list,14,80,698,294);list.setRowHeight(49);
        list.setWantsKeyboardFocus(false);
        list.setColour(ListBox::backgroundColourId,Colour(0xff17252c));
        show(hear,14,384,100);show(pause,119,384,54);show(star,178,384,66);show(rename,249,384,68);
        show(minus,328,384,30);show(amount,360,384,49);show(plus,409,384,30);
        show(keep,448,384,132);show(cancel,584,384,128);
        show(status,10,427,550,48);show(ok,561,430,151,38);
        status.setText(utf("↑ ↓  Kuuntele    Enter  Ota käyttöön    Esc  Peru"),dontSendNotification);
        hear.onClick=[this]{request(true);};pause.onClick=[this]{stopPreview();};
        star.onClick=[this]{int i=selected();if(i>=0){items[i].star=!items[i].star;list.repaint();}};
        rename.onClick=[this]{
            int i=selected();if(i<0)return;
            AlertWindow a("Kuvion nimi","",MessageBoxIconType::NoIcon);
            a.addTextEditor("n",items[i].name);
            a.addButton("OK",1,KeyPress(KeyPress::returnKey));a.addButton("Peru",0,KeyPress(KeyPress::escapeKey));
            if(a.runModalLoop()==1)items[i].name=a.getTextEditorContents("n").trim().substring(0,48);
            list.repaint();
        };
        minus.onClick=[this]{transpose(-1);};plus.onClick=[this]{transpose(1);};
        ok.onClick=[this]{if(selected()>=0)finish(1);};cancel.onClick=[this]{finish(0);};
        keep.onClick=[this]{finish(2);};
        amount.setText("0",dontSendNotification);
        populate();startTimerHz(40);
    }
    ~PhraseBrowser()override{stopTimer();list.setModel(nullptr);}
    void populate(){
        matches.clear();int f=filter.getSelectedId();
        for(int i=0;i<int(items.size());++i){
            auto& r=items[i];
            if((f==1&&r.drums!=g.labels[target].drums)||(f==3&&!r.star)||(f==4&&r.uses)||(f==5&&r.track!=target))continue;
            matches.push_back(i);
        }
        list.deselectAllRows();list.updateContent();list.repaint();
        if(!matches.empty())list.selectRow(0);
        for(auto* b:{&hear,&star,&rename,&ok})b->setEnabled(!matches.empty());
        if(matches.empty())status.setText(utf("Ei kuvioita tässä näkymässä. Kokeile Kaikki-suodatinta."),dontSendNotification);
    }
    int getNumRows()override{return int(matches.size());}
    void paintListBoxItem(int row,Graphics& gr,int w,int h,bool sel)override{
        if(row<0||row>=getNumRows())return;
        auto& r=items[matches[row]];
        gr.fillAll(Colour(sel?0xff304e5c:row%2?0xff20333d:0xff192931));
        gr.setColour(Colour(r.star?0xffffca76:0xffdce9ec));gr.setFont(15.f);
        gr.drawText((r.star?utf("★ "):String())+(r.name.isEmpty()?r.title:r.name+"  /  "+r.title),10,2,w-194,22,Justification::centredLeft);
        gr.setFont(13.f);gr.setColour(Colour(0xff9ec6ce));
        gr.drawText(r.notes+"    /    "+String(r.rows)+utf(" riviä    /    ")+String(r.uses)+" osassa",10,24,w-194,20,Justification::centredLeft);
        gr.setColour(Colour(0xff10212a));gr.fillRect(w-177,5,167,h-10);
        gr.setColour(Colour(matches[row]==playing?0xffffca76:0xff83ddbb));
        auto& p=*original.bank[r.track][r.id];PhraseInfo info(p,r.rows);
        for(auto& lane:p.data)visitLane(lane,r.rows,[&](const Tone& n,int,int,int tick,int len){
            int range=r.rows*rowTicks;
            gr.fillRect(w-174+tick*160/range,37-(n.note-info.lo)*27/std::max(1,info.hi-info.lo),std::max(2,len*160/range),3);
        });
    }
    void transpose(int d){
        shift=std::clamp(shift+d,-48,48);amount.setText(String(shift),dontSendNotification);
        if(previewed)request(true);
    }
    void finish(int code){if(auto* w=findParentComponentOfClass<DialogWindow>())w->exitModalState(code);}
    bool keyPressed(const KeyPress& k)override{
        if(k==KeyPress::escapeKey)finish(0);
        else if(k==KeyPress::returnKey)finish(1);
        else if(k==KeyPress::spaceKey){if(previewed)stopPreview();else request(true);}
        else if(k==KeyPress::upKey||k==KeyPress::downKey){
            if(getNumRows()>0)list.selectRow(std::clamp(list.getSelectedRow()+(k==KeyPress::upKey?-1:1),0,getNumRows()-1));
            request();
        }else return false;
        return true;
    }
    void listBoxItemClicked(int,const MouseEvent&)override{grabKeyboardFocus();request();}
    void listBoxItemDoubleClicked(int,const MouseEvent&)override{finish(1);}
    void returnKeyPressed(int)override{finish(1);}
    void selectedRowsChanged(int)override{if(list.hasKeyboardFocus(false)&&selected()>=0)request();}
    void restoreSolo(){
        for(auto [i,solo]:solos)s.track(i).setSolo(solo);
        solos.clear();
    }
    void resetGrid(){
        static_cast<State&>(g)=original;
        restoreSolo();
    }
    void place(int idx,int dest){
        auto& r=items[idx];
        auto copy=forTarget(*original.bank[r.track][r.id],r.track!=dest);
        g.order[g.part].ids[dest]=int(g.bank[dest].size());
        g.bank[dest].push_back(copy);
        auto& loc=g.order[g.part].places[dest];
        loc.semitones=std::clamp(loc.semitones+shift,-48,48);loc.muted=false;
        g.columns[dest]=std::max(g.columns[dest],g.needed(dest));
        g.readPart();
    }
    void audition(int idx){
        pending=-1;
        auto& r=items[idx];
        int dest=mode.getSelectedId()==3?r.track:target;
        bool restart=!previewed||!s.transport().isPlaying();
        resetGrid();
        if(mode.getSelectedId()!=1){
            for(int i=0;i<g.count();++i){solos.push_back({i,s.track(i).isSolo(false)});s.track(i).setSolo(i==dest);}
        }
        place(idx,dest);previewed=touched=true;playing=idx;
        int offset=g.startRow(g.part,dest)-g.offset(g.part);
        if(restart||mode.getSelectedId()==3)s.start(offset,true,false,offset,g.clipRows(g.part,dest));
        else s.sync();
        status.setText(utf("Kuuntelu   /   ")+r.title,dontSendNotification);list.repaint();
    }
    void stopPreview(){
        pending=playing=-1;
        if(previewed){s.transport().stop(false,false);resetGrid();s.sync();previewed=false;}
        status.setText("Seis",dontSendNotification);list.repaint();
    }
    void request(bool now=false){
        int i=selected();if(i<0)return;
        if(now||!previewed||!s.transport().isPlaying()||timing.getSelectedId()==1)audition(i);
        else {pending=i;status.setText(utf("Odottaa vaihtoa   /   ")+items[i].title,dontSendNotification);}
    }
    void timerCallback()override{
        double now=s.transport().getPosition().inSeconds();
        if(pending>=0&&(!s.transport().isPlaying()||now<last||
            (timing.getSelectedId()==2&&int(now/g.song.seconds(16))!=int(last/g.song.seconds(16)))))audition(pending);
        last=now;
    }
    bool show(){
        DialogWindow::LaunchOptions o;o.content.setNonOwned(this);o.dialogTitle="Loimi / Kuviovarasto";
        o.dialogBackgroundColour=Colour(0xff18262e);o.resizable=false;
        int result=o.runModal();stopTimer();
        int choice=selected();
        if(previewed)stopPreview();
        bool use=result==1&&choice>=0;
        bool save=result==2;
        bool metadata=false;
        for(auto& r:items){
            auto& p=*original.bank[r.track][r.id];
            metadata|=p.star!=r.star||p.name!=r.name.toStdString();
        }
        if(use||save||metadata)g.remember();
        for(auto& r:items){
            auto& p=*original.bank[r.track][r.id];
            if(p.star==r.star&&p.name==r.name.toStdString())continue;
            auto copy=std::make_shared<Phrase>(p);copy->star=r.star;copy->name=r.name.toStdString();
            g.bank[r.track][r.id]=copy;
        }
        if(use){place(choice,target);g.resetSelection();}
        if(save)g.bank[target].push_back(std::make_shared<const Phrase>(g.source(target)));
        if(use||touched)s.sync();
        if(touched){
            auto& t=s.transport();if(oldB>oldA)t.setLoopRange({timeAt(oldA),timeAt(oldB)});
            t.looping=wasLooping;t.setPosition(timeAt(oldPos));if(wasPlaying)t.play(false);
        }
        return use||save||metadata;
    }
};
}
