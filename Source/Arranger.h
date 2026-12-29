// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
namespace loimi::tracker {
using namespace juce;
// A projection of the same order and phrase bank used by the tracker.
struct Arranger final:Component,private ChangeListener {
    Session& s;
    Grid& g;
    static constexpr int head=166,top=92,height=58;
    int audioRow=-1;
    int first=0,zoom=1,origin=0,dragPart=-1,dragTrack=-1,hover=-1;
    AudioFormatManager formats;
    AudioThumbnailCache cache{32};
    std::map<String,std::unique_ptr<AudioThumbnail>> thumbs;
    std::function<void(int,int,int)> select;
    std::function<void(int)> command;
    String hint;
    static String utf(const char* x){return String::fromUTF8(x);}
    static String num(int n){return String(n+1).paddedLeft('0',2);}
    explicit Arranger(Session& session):s(session),g(s.grid){
        formats.registerBasicFormats();
        hint=utf("Kaksoisnapsauta muokataksesi. Oikea painike vaihtaa kuviota. Vedä saman raidan toiseen osaan linkittääksesi.");
    }
    ~Arranger()override{for(auto& it:thumbs)it.second->removeChangeListener(this);}
    void changeListenerCallback(ChangeBroadcaster*)override{repaint();}
    int active()const{return g.cursor.x/voices;}
    int rows()const{return std::max(1,(getHeight()-top-50)/height);}
    int extent()const{return std::max(g.total(),int(std::ceil(s.songEnd()/g.song.seconds(1))));}
    int spanRows()const{return std::min(extent(),std::max(16,(extent()+zoom-1)/zoom));}
    int px(double row)const{return head+int(std::round((row-origin)*(getWidth()-head-12)/spanRows()));}
    int rowAt(int x)const{return origin+int(std::floor(double(x-head)*spanRows()/std::max(1,getWidth()-head-12)));}
    int partAt(int x)const{
        int r=rowAt(x);
        return x<head||x>=getWidth()-12||r<0||r>=g.total()?-1:g.sectionAt(r);
    }
    void reveal(){
        first=std::clamp(first,std::max(0,active()-rows()+1),active());
        first=std::min(first,std::max(0,g.count()-rows()));
        int row=g.offset(g.part)+g.cursor.y;
        if(row<origin||row>=origin+spanRows())origin=row-spanRows()/4;
        origin=std::clamp(origin,0,extent()-spanRows());repaint();
    }
    void resized()override{reveal();}
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        int d=w.deltaY>0?-1:1;
        if(e.mods.isCtrlDown()){zoom=std::clamp(d<0?zoom*2:zoom/2,1,512);reveal();return;}
        if(e.mods.isShiftDown()||std::abs(w.deltaX)>std::abs(w.deltaY)){
            if(std::abs(w.deltaX)>std::abs(w.deltaY))d=w.deltaX>0?-1:1;
            origin=std::clamp(origin+d*std::max(1,spanRows()/6),0,extent()-spanRows());
        }else first=std::clamp(first+d,0,std::max(0,g.count()-rows()));
        repaint();
    }
    void mouseDown(const MouseEvent& e)override{
        dragPart=dragTrack=hover=-1;
        if(e.y<44){
            if(e.x<10)return;
            int k=(e.x-10)/90;
            if(k==8||k==9){zoom=std::clamp(k==8?zoom/2:zoom*2,1,512);reveal();}
            else if(k<8)command(k);
            return;
        }
        audioRow=e.x>=head?rowAt(e.x):-1;
        int part=partAt(e.x),track=active();
        if(e.y>=top){
            int r=(e.y-top)/height;
            if(r>=rows()||r+first>=g.count())return;
            track=first+r;
        }
        if(e.x<head){select(g.part,track,g.cursor.y);return;}
        if(part<0){
            if(e.y>=top&&!s.audio(track).empty())select(g.part,track,g.cursor.y);
            return;
        }
        select(part,track,rowAt(e.x)-g.offset(part));
        if(e.mods.isPopupMenu()){command(e.y<top?10:4);return;}
        if(e.y>=top&&s.audio(track).empty()){dragPart=part;dragTrack=track;}
    }
    void mouseDoubleClick(const MouseEvent& e)override{
        if(e.y<44||e.mods.isPopupMenu())return;
        Component::SafePointer<Arranger> safe(this);
        MessageManager::callAsync([safe]{if(safe){auto invoke=safe->command;invoke(11);}});
    }
    void mouseDrag(const MouseEvent& e)override{
        if(dragPart<0)return;
        hover=e.y>=top&&first+(e.y-top)/height==dragTrack?partAt(e.x):-1;repaint();
    }
    void mouseUp(const MouseEvent& e)override{
        int target=hover;hover=-1;repaint();
        if(dragPart<0||target<0||target==dragPart||partAt(e.x)!=target||e.getDistanceFromDragStart()<5)return;
        int source=g.order[dragPart].ids[dragTrack];
        select(target,dragTrack,0);
        g.choose(dragTrack,source);command(12);dragPart=-1;
    }
    void drawWave(Graphics& gr,Wave& wave,int y,double secondsPerRow){
        auto pos=wave.getPosition();int l=px(pos.getStart().inSeconds()/secondsPerRow);
        int r=px(pos.getEnd().inSeconds()/secondsPerRow);
        if(r<=head||l>=getWidth())return;
        auto file=wave.getOriginalFile();
        auto& thumb=thumbs[file.getFullPathName()];
        if(!thumb){
            thumb=std::make_unique<AudioThumbnail>(256,formats,cache);thumb->addChangeListener(this);
            if(file.existsAsFile())thumb->setSource(new FileInputSource(file));
        }
        juce::Rectangle<int> box(l,y+3,std::max(2,r-l-1),height-6);
        gr.setColour(Colour(0xff244e66));gr.fillRect(box);
        gr.setColour(Colour(0xff88d5fa));
        double off=pos.offset.inSeconds();
        thumb->drawChannels(gr,box.withTrimmedTop(16),off,off+pos.time.getLength().inSeconds(),1.f);
        gr.drawText(wave.getName(),box.removeFromTop(17).reduced(4,0),Justification::centredLeft);
    }
    void paint(Graphics& gr)override{
        const Colour ink(0xff141e24),mint(0xff83ddbb),paper(0xfff1ecda),muted(0xffa4bac4),amber(0xfff5bc76);
        gr.fillAll(ink);gr.setFont(FontOptions(15,Font::bold));
        auto box=[&](int x,int y,int w,int h,Colour c){gr.setColour(c);gr.fillRect(x,y,w,h);};
        auto label=[&](int x,int y,int w,int h,String str,Colour c){
            gr.setColour(c);gr.drawText(str,x,y,w,h,Justification::centredLeft,true);
        };
        const char* tools[]={"+ Osa","Toista","Poista osa","Siirrä <","Kuvio","Kierto","Irrota","Avaa kierrot","− Zoom","+ Zoom"};
        for(int i=0;i<10;++i){
            box(10+i*90,6,86,32,Colour(i<4?0xff30434d:i<8?0xff30594f:0xff293a42));
            label(15+i*90,6,79,32,utf(tools[i]),paper);
        }
        label(14,47,146,19,"OSA "+num(g.part)+" / "+String(int(g.order.size())),mint);
        label(14,68,146,20,"RIVI "+String(origin)+"   "+String(zoom)+"x",muted);
        auto seconds=g.song.seconds(1);
        int span=spanRows(),w=getWidth()-head-12;
        auto pos=[&](double row){return head+int(std::round((row-origin)*w/span));};
        for(int i=first;i<std::min(first+rows(),g.count());++i){
            int y=top+(i-first)*height;
            auto waves=s.audio(i);
            box(10,y,head-14,height-3,Colour(i==active()?0xff30594f:0xff263943));
            label(17,y+5,head-25,21,num(i)+"   "+(s.plugins[i]?s.plugins[i]->getName():waves.empty()?"Tracker":"WAV"),paper);
            label(17,y+28,head-25,20,waves.empty()?"Kuvio "+num(g.id(i))+"  /  "+String(g.loopLength(i)):waves.front()->getName(),muted);
        }
        {
            Graphics::ScopedSaveState save(gr);
            gr.reduceClipRegion(head,44,w,top+rows()*height-44);
            box(head,top,w,rows()*height,Colour(0xff1d2c34));
            for(int k=0;k<int(g.order.size());++k){
                int start=g.offset(k),end=start+g.order[k].length;
                if(end<=origin||start>=origin+span)continue;
                int x=pos(start),right=pos(end);
                box(x,45,std::max(1,right-x-2),23,k==g.part?mint:Colour(0xff344b55));
                if(right-x>23)label(std::max(head,x)+4,45,right-std::max(head,x)-5,23,num(k),k==g.part?ink:paper);
                if(k==g.part)box(x,top,right-x,rows()*height,mint.withAlpha(.08f));
                box(x,70,1,rows()*height+22,Colour(0xff66818a));
            }
            gr.setFont(13.f);
            int step=4;while(step*w/span<46)step*=2;
            for(int r=origin/step*step;r<origin+span;r+=step)label(pos(r)+4,69,60,21,String(r),muted);
            for(int i=first;i<std::min(first+rows(),g.count());++i){
                int y=top+(i-first)*height;
                auto audio=s.audio(i);
                if(!audio.empty()){
                    for(auto* wave:audio)drawWave(gr,*wave,y,seconds);
                    continue;
                }
                for(int k=0;k<int(g.order.size());++k){
                    auto& section=g.order[k];int start=g.offset(k),end=start+section.length;
                    if(end<=origin||start>=origin+span)continue;
                    int id=section.ids[i];auto& phrase=*g.bank[i][id];
                    int period=phrase.loop?phrase.loop:section.length;
                    int lo=128,hi=-1;
                    for(auto& lane:phrase.data)for(int r=0;r<std::min(period,section.length);++r)
                        if(lane[r].note>=0){lo=std::min(lo,lane[r].note);hi=std::max(hi,lane[r].note);}
                    auto col=Colour::fromHSV(std::fmod(.43f+.119f*i+.065f*id,1.f),.55f,.52f,1.f);
                    for(int base=start;base<end;base+=period){
                        int limit=std::min(end,base+period);
                        if(limit<=origin||base>=origin+span)continue;
                        int x=pos(base),right=pos(limit);
                        box(x+1,y+3,std::max(1,right-x-2),height-6,hi<0?Colour(0xff273942):col);
                        if(right-x>24)label(x+5,y+4,right-x-6,17,num(id),hi<0?muted:paper);
                        for(auto& lane:phrase.data)visitLane(lane,limit-base,[&](const Tone& n,int,int,int tick,int len){
                            int xx=pos(base+double(tick)/rowTicks);
                            int yy=y+46-std::clamp((n.note-lo)*22/std::max(1,hi-lo),0,22);
                            box(xx,yy,std::max(1,pos(base+double(tick+len)/rowTicks)-xx-1),3,paper.withAlpha(.84f));
                        });
                    }
                    if((i==active()&&k==g.part)||(i==dragTrack&&k==hover)){
                        gr.setColour(k==hover?amber:mint);gr.drawRect(pos(start),y+2,pos(end)-pos(start),height-4,2);
                    }
                }
            }
            auto& t=s.transport();
            double row=t.isPlaying()?t.getPosition().inSeconds()/seconds:g.offset(g.part)+g.cursor.y;
            box(pos(row),44,2,rows()*height+48,amber);
        }
        label(14,getHeight()-44,getWidth()-28,22,hint,paper);
        label(14,getHeight()-23,getWidth()-28,21,utf("Ctrl+G   Takaisin     Ctrl+rulla   Zoom     Shift+rulla   Aika     Rulla   Raidat     Ctrl+Z   Kumoa     Ctrl+Shift+PgUp/PgDn   Siirrä osaa"),muted);
    }
};
}
