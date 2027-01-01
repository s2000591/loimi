// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
#include "PhraseInfo.h"
namespace loimi::tracker {
using namespace juce;
// A projection of the same order and phrase bank used by the tracker.
struct Arranger final:Component,TooltipClient,private ChangeListener {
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
    std::function<void(int,bool)> transpose;
    String hint;
    bool multi=false;
    static String utf(const char* x){return String::fromUTF8(x);}
    static String num(int n){return String(n+1).paddedLeft('0',2);}
    TextButton helpButton{"?"};
    void showGuide(){
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,
            utf("Sovitus – ensimmäisestä loopista kappaleeksi"),
            utf("Valitse osaväli napsauttamalla ensimmäistä ja Shift pohjassa viimeistä osanumeroa. F6 kierrättää valintaa. M mykistää valitun kuvion. Kuvion yläreuna näyttää soinnut ja sävelet. Vasemmalla näkyvät valitun osan sävelet. Raita: nimi → Rumpuraidalla sävelnimet piilotetaan. Varasto avaa pikakuuntelun. Osa on yksi jakso kaikilla raidoilla. Kuvio on yhden raidan nuotit. Sama kuvio voi soida monessa osassa.\\n\\n"
                "1. Valitse ensimmäinen osa. Lisää sen perään tyhjä osa painamalla + Osa tai tee itsenäinen kopio painamalla Kopioi (Ctrl+D). Vaihda osaa näppäimillä − ja +.\\n\\n"
                "2. Kokeile rumpufilliä. Kaksoisnapsauta kopion rumpukuviota. Muokkaa nuotteja trackerissa. Alkuperäinen säilyy. Linkitetyn toiston saat osanumeron oikeasta painikkeesta. Palaa sovitukseen Ctrl+G:llä.\\n\\n"
                "3. Vaihda sävellajia. Napsauta bassokuviota ja lisää melodia Shift+napsautuksella. Napsauta valintaa oikealla ja valitse Transponoi valinta. Alt+Q/A nostaa tai laskee puolisävelen, Alt+0 palauttaa. Linkit säilyvät.\\n\\n"
                "4. F5 soittaa kappaleen alusta, F6 kierrättää osaa ja F8 pysäyttää. Ctrl+Z kumoaa.\\n\\n"
                "Vedä kuviota siirtääksesi sitä. Kierto toistaa lyhyen kuvion osan sisällä. Pura loop tekee kierroista erikseen muokattavia."),utf("Sulje"));
    }
    explicit Arranger(Session& session):s(session),g(s.grid){
        addAndMakeVisible(helpButton);
        helpButton.setBounds(head-39,48,32,34);
        helpButton.setMouseClickGrabsKeyboardFocus(false);
        helpButton.setTooltip("Sovitus  /  F1");
        helpButton.onClick=[this]{showGuide();};
        formats.registerBasicFormats();
        hint=utf("Kaksoisnapsauta muokataksesi. Oikea painike avaa valikon. Vedä kuviota siirtääksesi. Ctrl+veto linkittää. Shift+napsautus valitsee useita.");
    }
    ~Arranger()override{for(auto& it:thumbs)it.second->removeChangeListener(this);}
    void changeListenerCallback(ChangeBroadcaster*)override{repaint();}
    int active()const{return g.cursor.x/voices;}
    int rows()const{return std::max(1,(getHeight()-top-90)/height);}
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
        int row=g.startRow(g.part,active())+g.cursor.y;
        if(row<origin||row>=origin+spanRows())origin=row-spanRows()/4;
        origin=std::clamp(origin,0,extent()-spanRows());repaint();
    }
    void resized()override{reveal();}
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        int d=w.deltaY>0?-1:1;
        if(e.mods.isCtrlDown()){
            int before=rowAt(e.x);
            zoom=std::clamp(d<0?zoom*2:zoom/2,1,512);
            if(e.x>=head)origin+=before-rowAt(e.x);
            origin=std::clamp(origin,0,extent()-spanRows());repaint();return;
        }
        if(e.mods.isShiftDown()||std::abs(w.deltaX)>std::abs(w.deltaY)){
            if(std::abs(w.deltaX)>std::abs(w.deltaY))d=w.deltaX>0?-1:1;
            origin=std::clamp(origin+d*std::max(1,spanRows()/6),0,extent()-spanRows());
        }else first=std::clamp(first+d,0,std::max(0,g.count()-rows()));
        repaint();
    }
    using Key=Grid::ClipKey;
    std::vector<Key> marked;
    int grabRow=0,delta=0;
    bool link=false;
    bool dragging()const{return dragPart>=0;}
    int anchorPart=-1;
    int firstPart()const{return anchorPart<0?g.part:std::min(anchorPart,g.part);}
    int lastPart()const{return anchorPart<0?g.part:std::max(anchorPart,g.part);}
    static String clockText(double seconds){
        int n=int(seconds);
        return String(n/60)+":"+String(n%60).paddedLeft('0',2);
    }
    static bool nameDialog(Grid& g,int trackIndex,bool isTrack){
        auto& currentLabel=isTrack?g.labels[trackIndex]:g.order[g.part].label;
        AlertWindow dialog(isTrack?"Raita":"Osa",utf("Nimi ja väri"),MessageBoxIconType::NoIcon);
        dialog.addTextEditor("title",String::fromUTF8(currentLabel.name.c_str()),"Nimi");
        dialog.addComboBox("colour",StringArray{"Oletus","Minttu","Sininen","Violetti","Oranssi","Ruusu","Turkoosi","Oliivi"},utf("Väri"));
        dialog.getComboBoxComponent("colour")->setSelectedItemIndex(currentLabel.colour);
        if(isTrack){
            dialog.addComboBox("type",StringArray{"Soitin","Rummut"},"Raidan tyyppi");
            dialog.getComboBoxComponent("type")->setSelectedItemIndex(currentLabel.drums?1:0);
        }
        dialog.addButton("Tallenna",1,KeyPress(KeyPress::returnKey));
        dialog.addButton("Peru",0,KeyPress(KeyPress::escapeKey));
        if(dialog.runModalLoop()!=1)return false;
        g.commit();g.remember();
        currentLabel.name=dialog.getTextEditorContents("title").trim().substring(0,48).toStdString();
        currentLabel.colour=std::max(0,dialog.getComboBoxComponent("colour")->getSelectedItemIndex());
        if(isTrack)currentLabel.drums=dialog.getComboBoxComponent("type")->getSelectedItemIndex()==1;
        return true;
    }
    void editLabel(bool isTrack){
        if(nameDialog(g,active(),isTrack))command(22);
    }
    void clearSelection(){
        anchorPart=-1;
        marked.clear();dragPart=dragTrack=hover=-1;delta=0;
    }
    bool markedClip(Key key)const{return std::find(marked.begin(),marked.end(),key)!=marked.end();}
    Key current()const{return {g.part,active()};}
    void groupMenu(){
        auto key=current();
        PopupMenu options;
        options.addItem(5,utf("Valitse useita hiirellä"),true,multi);
        options.addItem(1,utf("Ryhmitä valitut   G"),marked.size()>1);
        options.addItem(2,utf("Pura ryhmä   Shift+G"),g.placement(key).group!=0);
        options.addItem(3,utf("Palauta osan alkuun"));
        options.addSeparator();
        options.addItem(4,"Koko osan pituus",true,!g.placement(key).length);
        for(int n:{4,8,12,16,24,32,48,64,96,128})if(n<=g.song.length)
            options.addItem(100+n,String(n)+utf(" riviä"),true,g.placement(key).length==n);
        auto k=options.showMenu(PopupMenu::Options().withTargetComponent(this)
            .withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>{270,8,84,32})));
        if(k==5){multi=!multi;if(!multi)clearSelection();repaint();return;}
        if(k==1||k==2){multi=false;command(k==1?15:16);}
        else if(k==3){g.resetPosition(key);command(17);}
        else if(k>=4){g.commit();g.remember();g.placement(key).length=k==4?0:k-100;command(17);}
    }
    static juce::Rectangle<int> toolBounds(int i){return {10+i*90,6,86,32};}
    juce::Rectangle<int> actionBounds(int i)const{return {10+i*100,getHeight()-87,96,31};}
    String tipAt(juce::Point<int> point)const{
        if(dragPart>=0)return {};
        static constexpr const char* bankTip="Kuuntele kappaleen kuvioita ja kopioi valitsemasi kuvio aktiiviselle raidalle. Ctrl+B";
        static constexpr const char* upper[]={
            "Lisää tyhjä osa. Nykyisen osan nuotteja ei kopioida. Ctrl+Insert",
            "Kopioi valitut osat niiden perään. Kopion nuotteja voi muokata erikseen. Ctrl+D",
            "Poista valitut osat kaikilta raidoilta, myös niiden WAV-alueet ja automaatio. Ctrl+Delete",
            "Valitse useita kuvioita, ryhmitä ne tai muuta kuvion kestoa. G ryhmittää, Shift+G purkaa ryhmän.",
            bankTip,
            "Valitse, montako riviä kuviosta toistetaan. Muutos koskee myös samaan kuvioon linkitettyjä osia.",
            "Tee tämän raidan kuviosta oma kopio tähän osaan. Muut osat säilyttävät alkuperäisen kuvion. Ctrl+Shift+D",
            "Kirjoita kierrot auki yhteen uuteen kuvioon. Voit muokata vaikka vain viimeistä kierrosta."
        };
        static constexpr const char* lower[]={
            "Muuta osan nimeä ja väriä.",
            "Muuta raidan nimeä, väriä tai tyyppiä. Rumpuraidalla sävelnimet piilotetaan.",
            "Vaihda valittujen osien paikkaa edellisen osan kanssa kaikilla raidoilla.",
            "Vaihda valittujen osien paikkaa seuraavan osan kanssa kaikilla raidoilla.",
            "Toista valittua osaa tai osaväliä silmukassa. Valitse väli napsauttamalla viimeistä osanumeroa Shift pohjassa. F6",
            "Mykistä tai palauta valitut kuviot vain näissä kohdissa. Saman kuvion muut toistot säilyvät. M",
            bankTip,
            "Näytä koko kappale kerralla. Palauta zoomaus ja näkymä alkuun."
        };
        for(int i=0;i<8;++i){
            if(toolBounds(i).contains(point)){
                if(i>=3&&!s.audio(active()).empty())return utf("Valitse ensin MIDI-raita. Tämä toiminto ei muokkaa WAV-alueita.");
                return utf(upper[i]);
            }
            if(actionBounds(i).contains(point)){
                if(i==6&&!s.audio(active()).empty())return utf("Valitse MIDI-raita kuviovarastoa varten.");
                return utf(lower[i]);
            }
        }
        return {};
    }
    String getTooltip()override{return tipAt(getMouseXYRelative());}
    static constexpr int openRollCommand=30;
    static void addRollItem(PopupMenu& menu){
        menu.addItem(openRollCommand,"Avaa pianorullassa    F3");
        menu.addSeparator();
    }
    void openSelectedRoll(){
        // Opening the roll destroys the arranger and its stored callback.
        auto invoke=command;
        invoke(openRollCommand);
    }
    void mouseDown(const MouseEvent& e)override{
        dragPart=dragTrack=hover=-1;delta=0;
        if(e.y>=getHeight()-90){
            if(e.x>=10&&e.x<910&&actionBounds((e.x-10)/100).contains(e.getPosition())){
                switch((e.x-10)/100){
                    case 0:editLabel(false);break;
                    case 1:editLabel(true);break;
                    case 2:command(3);break;
                    case 3:command(14);break;
                    case 4:command(19);break;
                    case 5:command(20);break;
                    case 6:command(21);break;
                    case 7:zoom=1;origin=0;repaint();break;
                    case 8:command(23);break;
                }
            }
            return;
        }
        if(e.y<44){
            if(e.x<10)return;
            int k=(e.x-10)/90;
            if(k>=10||!toolBounds(k).contains(e.getPosition()))return;
            if(k==8||k==9){zoom=std::clamp(k==8?zoom/2:zoom*2,1,512);reveal();}
            else if(k==3){if(s.audio(active()).empty())groupMenu();}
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
        if(e.y<top&&part>=0){
            if(e.mods.isShiftDown()){if(anchorPart<0)anchorPart=g.part;}
            else if(!e.mods.isPopupMenu()||part<firstPart()||part>lastPart())anchorPart=-1;
            marked.clear();
            if(!e.mods.isPopupMenu()||anchorPart<0)select(part,track,0);
            if(e.mods.isPopupMenu())command(10);
            repaint();return;
        }
        anchorPart=-1;
        if(e.x<head){
            marked.clear();select(g.part,track,g.cursor.y);
            if(!e.mods.isPopupMenu())return;
            if(!s.audio(track).empty()){editLabel(true);return;}
            PopupMenu options;
            addRollItem(options);
            options.addItem(1,utf("Raidan nimi, väri ja tyyppi…"));
            Component::SafePointer<Arranger> safe(this);
            int k=options.showMenu(PopupMenu::Options().withTargetScreenArea({e.getScreenX(),e.getScreenY(),1,1}));
            if(!safe)return;
            if(k==openRollCommand)openSelectedRoll();
            else if(k==1)editLabel(true);
            return;
        }
        bool midi=e.y>=top&&s.audio(track).empty();
        if(midi){
            part=g.hit(audioRow,track);
            if(e.mods.isAltDown()){
                PopupMenu menu;
                for(int k=0;k<int(g.order.size());++k){
                    int start=g.startRow(k,track);
                    if(start<=audioRow&&audioRow<start+g.clipRows(k,track))
                        menu.addItem(k+1,"Osa "+num(k)+"    /    Kuvio "+num(g.order[k].ids[track])+"    @"+String(start));
                }
                if(part<0)return;
                int chosen=menu.showMenu(PopupMenu::Options().withTargetComponent(this));
                if(chosen)select(chosen-1,track,audioRow-g.startRow(chosen-1,track));
                return;
            }
        }
        if(part<0){
            if(e.y>=top&&!midi)select(g.part,track,g.cursor.y);
            return;
        }
        auto prev=current();
        select(part,track,(audioRow-(midi?g.startRow(part,track):g.offset(part)))%g.order[part].length);
        if(midi&&(multi||e.mods.isShiftDown())&&!e.mods.isPopupMenu()){
            if(marked.empty()&&s.audio(prev.second).empty())marked.push_back(prev);
            auto it=std::find(marked.begin(),marked.end(),current());
            if(it==marked.end())marked.push_back(current());else marked.erase(it);
            hint=String(int(marked.size()))+utf(" valittu. G ryhmittää, Shift+G purkaa ryhmän.");repaint();return;
        }
        if(midi&&e.mods.isPopupMenu()){
            PopupMenu options;
            addRollItem(options);
            options.addItem(1,"Kopioi kuvio varastosta");
            options.addItem(4,utf("Mykistä / palauta   M"),true,g.placement(current()).muted);
            options.addItem(2,utf("Irrota omaksi kopioksi"),g.linked(track)>1);
            options.addItem(3,utf("Ryhmä ja kesto"));
            PopupMenu pitch,whole;
            for(auto* menu:{&pitch,&whole}){
                int base=menu==&pitch?10:20;
                menu->addItem(base+1,"+1");
                menu->addItem(base+2,"-1");
                menu->addItem(base+3,"+12");
                menu->addItem(base+4,"-12");
                menu->addItem(base+5,"Palauta 0");
            }
            options.addSubMenu(markedClip(current())?"Transponoi valinta":"Transponoi kuvio",pitch);
            options.addSubMenu("Transponoi koko osa (MIDI)",whole);
            PopupMenu targets,overlap;
            for(int k=0;k<int(g.order.size());++k){
                if(k!=part)targets.addItem(100+k,"Osa "+num(k));
                int start=g.startRow(k,track);
                if(start<=audioRow&&audioRow<start+g.clipRows(k,track))
                    overlap.addItem(200+k,"Osa "+num(k)+"    /    Kuvio "+num(g.order[k].ids[track]),true,k==part);
            }
            if(targets.getNumItems())options.addSubMenu(utf("Linkitä osaan"),targets);
            Component::SafePointer<Arranger> safe(this);
            if(overlap.getNumItems()>1)options.addSubMenu(utf("Päällekkäiset kuviot"),overlap);
            int k=options.showMenu(PopupMenu::Options().withTargetScreenArea({e.getScreenX(),e.getScreenY(),1,1}));
            if(!safe)return;
            if(k==openRollCommand){openSelectedRoll();return;}
            if(k==1)command(4);
            else if(k==2)command(6);
            else if(k==3)groupMenu();
            else if(k==4){if(!markedClip(current()))marked.clear();command(20);}
            else if((k>=11&&k<=15)||(k>=21&&k<=25)){
                const int shifts[]={0,1,-1,12,-12,0};
                if(!markedClip(current()))marked.clear();
                transpose(shifts[k%10],k>=20);
            }
            else if(k>=200)select(k-200,track,audioRow-g.startRow(k-200,track));
            else if(k>=100){
                int source=g.order[part].ids[track];
                select(k-100,track,0);g.choose(track,source);command(12);
            }
            return;
        }
        marked.clear();
        if(e.mods.isPopupMenu()){command(e.y<top?10:4);return;}
        if(midi){dragPart=part;dragTrack=track;grabRow=audioRow;link=e.mods.isCtrlDown();}
    }
    void mouseDoubleClick(const MouseEvent& e)override{
        if(multi||e.y<top||e.y>=getHeight()-90||e.mods.isPopupMenu()||e.mods.isShiftDown()||e.mods.isAltDown())return;
        Component::SafePointer<Arranger> safe(this);
        MessageManager::callAsync([safe]{if(safe){auto invoke=safe->command;invoke(11);}});
    }
    void mouseDrag(const MouseEvent& e)override{
        if(dragPart<0)return;
        if(link)hover=e.y>=top&&first+(e.y-top)/height==dragTrack?partAt(e.x):-1;
        else{
            delta=g.limitMove({dragPart,dragTrack},rowAt(e.x)-grabRow);
            hint=utf("Alkurivi ")+String(g.startRow(dragPart,dragTrack)+delta)+"    /    "+String(delta)+utf(" riviä");
        }
        repaint();
    }
    void mouseUp(const MouseEvent& e)override{
        if(dragPart<0)return;
        int target=hover,src=dragPart,t=dragTrack,move=delta;
        dragPart=dragTrack=hover=-1;delta=0;repaint();
        if(e.getDistanceFromDragStart()<4)return;
        if(!link){if(move){g.slide({src,t},move);command(17);}return;}
        if(target<0||target==src||partAt(e.x)!=target)return;
        int source=g.order[src].ids[t];
        select(target,t,0);g.choose(t,source);command(12);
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
        const char* tools[]={"+ Osa","Kopioi","Poista osa",multi?"Valitaan +":"Ryhmä","Varasto","Kierto","Irrota","Pura loop","− Zoom","+ Zoom"};
        for(int i=0;i<10;++i){
            gr.setColour(Colour(i<4?0xff30434d:i<8?0xff30594f:0xff293a42));gr.fillRect(toolBounds(i));
            gr.setFont(14.f);label(14+i*90,6,81,32,utf(tools[i]),i==3&&multi?amber:paper);
        }
        label(14,47,110,19,"OSA "+num(g.part)+" / "+String(int(g.order.size())),mint);
        label(14,68,110,20,"RIVI "+String(origin)+"   "+String(zoom)+"x",muted);
        auto seconds=g.song.seconds(1);
        int span=spanRows(),w=getWidth()-head-12;
        auto pos=[&](double row){return head+int(std::round((row-origin)*w/span));};
        for(int i=first;i<std::min(first+rows(),g.count());++i){
            int y=top+(i-first)*height;
            auto waves=s.audio(i);
            box(10,y,head-14,height-3,Colour(i==active()?0xff30594f:0xff263943));
            auto& meta=g.labels[i];
            box(10,y,4,height-3,trackColour(meta,muted));
            auto notes=waves.empty()?utf(PhraseInfo::clip(g,g.part,i).notes.c_str()):String();
            const bool showNotes=notes.isNotEmpty();
            label(17,y+(showNotes?1:5),head-25,19,num(i)+"   "+(!meta.name.empty()?String::fromUTF8(meta.name.c_str()):s.plugins[i]?s.plugins[i]->getName():waves.empty()?"Tracker":"WAV"),paper);
            label(17,y+(showNotes?19:28),head-25,18,waves.empty()?"Kuvio "+num(g.id(i))+"  /  "+String(g.loopLength(i)):waves.front()->getName(),muted);
            if(showNotes)label(17,y+36,head-25,17,notes,mint);
        }
        {
            Graphics::ScopedSaveState save(gr);
            gr.reduceClipRegion(head,44,w,top+rows()*height-44);
            box(head,top,w,rows()*height,Colour(0xff1d2c34));
            for(int k=0;k<int(g.order.size());++k){
                int start=g.offset(k),end=start+g.order[k].length;
                if(end<=origin||start>=origin+span)continue;
                int x=pos(start),right=pos(end);
                auto& meta=g.order[k].label;
                bool selected=k>=firstPart()&&k<=lastPart();
                box(x,45,std::max(1,right-x-2),23,trackColour(meta,Colour(0xff344b55)));
                if(selected)box(x,65,std::max(1,right-x-2),3,mint);
                if(right-x>23)label(std::max(head,x)+4,45,right-std::max(head,x)-5,23,num(k)+" "+String::fromUTF8(meta.name.c_str()),paper);
                if(selected)box(x,top,right-x,rows()*height,mint.withAlpha(.08f));
                box(x,70,1,rows()*height+22,Colour(0xff66818a));
            }
            gr.setFont(13.f);
            const auto bars=g.bars(origin+span);
            int shortest=Meter{}.bar(),stride=1;
            for(auto& p:g.order)shortest=std::min(shortest,p.meter.bar());
            while(double(stride)*shortest*w/span<94)stride*=2;
            for(int b=0;b<int(bars.size());b+=stride)
                if(bars[b]>=origin&&bars[b]<origin+span)label(pos(bars[b])+4,69,92,21,String(1+b)+"  /  "+clockText(bars[b]*seconds),muted);
            auto moving=dragPart>=0?g.members({dragPart,dragTrack}):std::vector<Key>{};
            for(int i=first;i<std::min(first+rows(),g.count());++i){
                int y=top+(i-first)*height;
                auto audio=s.audio(i);
                if(!audio.empty()){
                    for(auto* wave:audio)drawWave(gr,*wave,y,seconds);
                    continue;
                }
                for(int pass=0;pass<2;++pass)for(int k=0;k<int(g.order.size());++k){
                    auto& section=g.order[k];auto& place=section.places[i];
                    bool dragging=delta&&std::find(moving.begin(),moving.end(),Key{k,i})!=moving.end();
                    if((place.start>=0||dragging)!=bool(pass))continue;
                    int start=g.startRow(k,i)+(dragging?delta:0),end=start+g.clipRows(k,i);
                    if(end<=origin||start>=origin+span)continue;
                    int id=section.ids[i];auto& phrase=*g.bank[i][id];
                    int period=phrase.loop?phrase.loop:section.length;
                    const auto info=PhraseInfo::clip(g,k,i);
                    int lo=info.lo,hi=info.hi;
                    auto col=Colour::fromHSV(std::fmod(.43f+.119f*i+.065f*id,1.f),.55f,.52f,1.f);
                    col=trackColour(g.labels[i],col);
                    if(place.muted)col=Colour(0xff30373b);
                    int links=int(std::count_if(g.order.begin(),g.order.end(),[&](const auto& a){return a.ids[i]==id;}));
                    box(pos(start)+1,y+3,std::max(1,pos(end)-pos(start)-2),height-6,hi<0?Colour(0xff273942):col);
                    int left=std::max(head,pos(start));
                    int available=std::min(head+w,pos(end))-left-8;
                    if(available>18){
                        String title=(place.muted?String("M "):String())+num(id);
                        if(place.semitones)title+=(place.semitones>0?" +":" ")+String(place.semitones);
                        if(place.group)title+="  G"+String(place.group);
                        if(links>1)title+=utf("  ×")+String(links);
                        if(place.start>=0)title+="  @"+String(start);
                        if(!info.chords.empty())title+="   "+utf(info.chords.c_str());
                        if(!info.notes.empty())title+=utf("   ·   ")+utf(info.notes.c_str());
                        label(left+5,y+4,available,17,title,hi<0||place.muted?muted:paper);
                    }
                    for(int base=start;base<end;base+=period){
                        int limit=std::min(end,base+period);
                        if(limit<=origin||base>=origin+span)continue;
                        int x=pos(base);
                        if(base!=start)for(int dy=6;dy<height-5;dy+=7)box(x,y+dy,1,4,paper.withAlpha(.56f));
                        for(auto& lane:phrase.data)visitLane(lane,limit-base,[&](const Tone& n,int,int,int tick,int len){
                            if(!PhraseInfo::routed(n,g.count()))return;
                            int pitch=PhraseInfo::shifted(n,place.semitones);
                            int xx=pos(base+double(tick)/rowTicks);
                            int yy=y+46-std::clamp((pitch-lo)*22/std::max(1,hi-lo),0,22);
                            box(xx,yy,std::max(1,pos(base+double(tick+len)/rowTicks)-xx-1),3,paper.withAlpha(place.muted?.18f:.84f));
                        });
                    }
                    if((i==active()&&k==g.part)||(i==dragTrack&&k==hover)||markedClip({k,i})||
                       (place.group&&place.group==g.placement(current()).group)){
                        gr.setColour(k==hover?amber:mint);gr.drawRect(pos(start),y+2,pos(end)-pos(start),height-4,2);
                    }
                }
            }
            auto& t=s.transport();
            double row=t.isPlaying()?t.getPosition().inSeconds()/seconds:g.startRow(g.part,active())+g.cursor.y;
            box(pos(row),44,2,rows()*height+48,amber);
        }
        const char* actions[]={"Osa: nimi","Raita: nimi","← Siirrä","Siirrä →","Kierrä F6","Mykistä M","Varasto","Sovita","Pysäytä"};
        for(int i=0;i<9;++i){
            gr.setColour(Colour(i==4||i==6?0xff30594f:0xff30434d));gr.fillRect(actionBounds(i));
            label(17+i*100,getHeight()-87,86,31,utf(actions[i]),paper);
        }
        int len=g.offset(lastPart())+g.order[lastPart()].length-g.offset(firstPart());
        String summary=num(firstPart())+"-"+num(lastPart())+"   "+String(g.barCount(firstPart(),lastPart()),1)+" tahtia   "+clockText(len*seconds)+" / "+clockText(extent()*seconds);
        label(14,getHeight()-44,264,22,summary,mint);
        label(280,getHeight()-44,getWidth()-292,22,hint,paper);
        label(14,getHeight()-23,getWidth()-28,21,utf("Shift + osanumero   Valitse osaväli     Ctrl+D   Kopioi     Ctrl+Z   Kumoa     Ctrl+rulla   Zoom     Oikea painike   Valikko"),muted);
    }
};
}
