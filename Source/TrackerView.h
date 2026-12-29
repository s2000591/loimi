// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
namespace loimi::tracker {
using namespace juce;
inline String tr(const char* s){return String::fromUTF8(s);}
inline String pad(int n,int width=2){return String(n).paddedLeft('0',width);}
inline String noteName(int n){
    if(n==empty)return "...";
    if(n==off)return "===";
    if(n==cut)return "^^^";
    constexpr const char* names[]={"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
    return String(names[n%12])+String(n/12);
}
struct View final:Component,FileDragAndDropTarget,private Timer {
    te::Engine& engine;
    std::unique_ptr<Session> session;
    std::array<std::unique_ptr<EditorWindow>,tracks> windows;
    File folder,project;
    bool dirty=false,help=false,follow=true;
    int first=0,playing=-1,previewTrack=-1,previewKey=0;
    String message;
    std::optional<Point> blockStart;
    static constexpr int top=164,left=64,rh=23;
    explicit View(te::Engine& e):engine(e),session(std::make_unique<Session>(e)),
        folder(File::getSpecialLocation(File::userMusicDirectory).getChildFile("Loimi")){
        folder.createDirectory();
        session->create(folder.getNonexistentChildFile("Uusi",".loimi",false));
        setWantsKeyboardFocus(true);
        setSize(1120,694);
        info(tr("Valitse + VST3 tai pudota soitin raidan otsikkoon. Nuotteja voi kirjoittaa heti."));
        startTimerHz(30);
    }
    ~View()override{stopTimer();stop();}
    Grid& grid(){return session->grid;}
    int active(){return grid().cursor.x/voices;}
    int visibleRows()const{return std::max(1,(getHeight()-top-61)/rh);}
    int colWidth()const{return (getWidth()-left-16)/lanes;}
    void info(String s){message=s;repaint();}
    template<class F> void run(F action){
        try{action();}catch(const std::exception& e){info(tr(e.what()));}
    }
    void release(){
        if(previewTrack>=0)session->track(previewTrack).turnOffGuideNotes();
        previewTrack=-1;previewKey=0;
    }
    void preview(int lane,Cell c,int key){
        release();
        if(c.note>=0 && c.volume>0 && session->plugins[lane]){
            previewTrack=lane;previewKey=key;
            session->track(lane).playGuideNote(c.note,te::MidiChannel(1),std::min(127,2*c.volume),true,true);
        }
    }
    void focusLost(FocusChangeType)override{release();}
    bool keyStateChanged(bool down)override{
        if(!down && previewKey && !KeyPress::isKeyCurrentlyDown(previewKey))release();
        return false;
    }
    void stop(){
        release();
        session->transport().stop(false,false);
        playing=-1;reveal(grid().cursor.y);
    }
    void start(int at,bool loop){
        release();session->start(at,loop);
        info(loop?tr("Patternin toisto    /    F8 pysäyttää"):tr("Toisto    /    F8 pysäyttää"));
    }
    void reveal(int row){
        first=std::clamp(first,std::max(0,row-visibleRows()+1),row);
        first=std::min(first,std::max(0,grid().song.length-visibleRows()));
        repaint();
    }
    void timerCallback()override{
        if(previewKey && !KeyPress::isKeyCurrentlyDown(previewKey))release();
        auto& t=session->transport();
        int y=t.isPlaying()?std::clamp(int(t.getPosition().inSeconds()*grid().song.bpm/15.),0,grid().song.length-1):-1;
        if(y!=playing){
            playing=y;
            if(playing<0||follow)reveal(playing<0?grid().cursor.y:y);
            else repaint();
        }
    }
    void changed(){
        dirty=true;session->sync();reveal(grid().cursor.y);
    }
    void route(int before){
        if(active()!=before){
            release();
            if(session->plugins[active()]||session->plugins[before])session->host.connectMidi(active());
        }
    }
    void loadSynth(int i,File f){
        auto bundle=f.getParentDirectory().getParentDirectory().getParentDirectory();
        if(bundle.hasFileExtension("vst3")&&f.getParentDirectory().getParentDirectory().getFileName()=="Contents")f=bundle;
        check(f.hasFileExtension("vst3"),"Select a VST3 instrument");
        stop();windows[i].reset();
        session->install(i,f);dirty=true;
        grid().move(i*voices,grid().cursor.y);grid().volume=false;
        session->host.connectMidi(i);
        info(session->plugins[i]->getName()+tr("    /    Kirjoita Z X C V tai Q W E R. F6 soittaa."));
        if(isShowing())grabKeyboardFocus();
    }
    void browse(int i){
        release();
        auto root=File("C:\\Program Files\\Common Files\\VST3");
        auto files=root.findChildFiles(File::findFilesAndDirectories,true,"*.vst3");
        StringArray paths;
        for(auto f:files){
            auto bundle=f.getParentDirectory().getParentDirectory().getParentDirectory();
            if(bundle.hasFileExtension("vst3"))continue;
            paths.addIfNotAlreadyThere(f.getFullPathName());
        }
        paths.sortNatural();
        if(!paths.isEmpty()){
            PopupMenu menu;
            menu.addItem(1,tr("Selaa tiedostoja…"));
            menu.addSeparator();
            for(int j=0;j<paths.size();++j)
                menu.addItem(j+2,File(paths[j]).getRelativePathFrom(root));
            int chosen=menu.showMenu(PopupMenu::Options().withTargetScreenArea(
                localAreaToGlobal(juce::Rectangle<int>{left+i*voices*colWidth(),103,voices*colWidth(),35})));
            if(!chosen)return;
            if(chosen>1){loadSynth(i,File(paths[chosen-2]));return;}
        }
        FileChooser chooser(tr("Valitse luotettu VST3-soitin"),File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
        if(chooser.browseForFileToOpen())loadSynth(i,chooser.getResult());
        grabKeyboardFocus();
    }
    void panel(int i){
        if(!session->plugins[i]){browse(i);return;}
        release();
        dirty=true;repaint();
        if(!windows[i])windows[i]=std::make_unique<EditorWindow>(*session->plugins[i]->getAudioPluginInstance());
        windows[i]->setVisible(true);windows[i]->toFront(true);
    }
    void settings(){
        stop();
        DialogWindow::LaunchOptions opt;
        opt.dialogTitle="Loimi / Audio";
        opt.dialogBackgroundColour=Colour(0xff20282e);
        opt.content.setOwned(new AudioDeviceSelectorComponent(engine.getDeviceManager().deviceManager,0,0,2,2,false,false,true,true));
        opt.content->setSize(520,420);opt.runModal();
        session->host.connectMidi(active());grabKeyboardFocus();
    }
    void save(bool saveAs){
        release();
        File dest=project;
        if(saveAs||dest==File{}){
            FileChooser chooser("Tallenna Loimi",folder.getNonexistentChildFile("Pattern",".loimi",false),"*.loimi");
            if(!chooser.browseForFileToSave(true))return;
            dest=chooser.getResult().withFileExtension("loimi");
            if(dest!=chooser.getResult()&&dest.existsAsFile()&&!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi","Korvataanko "+dest.getFileName()+"?"))return;
        }
        session->save(dest);project=dest;dirty=false;
        info("Tallennettu   /   "+dest.getFullPathName());
    }
    bool discard(){
        if(!dirty)return true;
        int choice=AlertWindow::showYesNoCancelBox(MessageBoxIconType::QuestionIcon,"Loimi",
            "Tallennetaanko muutokset?", "Tallenna",tr("Hylkää"),"Peru");
        if(choice==1){run([this]{save(false);});return !dirty;}
        return choice==2;
    }
    void open(bool fresh){
        stop();
        if(!discard())return;
        File dest;
        auto next=std::make_unique<Session>(engine);
        if(fresh)next->create(folder.getNonexistentChildFile("Uusi",".loimi",false));
        else{
            FileChooser chooser("Avaa Loimi",folder,"*.loimi");
            if(!chooser.browseForFileToOpen())return;
            dest=chooser.getResult();next->restore(dest);
        }
        next->grid.clipboard=grid().clipboard;
        windows={};session=std::move(next);project=dest;
        blockStart.reset();dirty=false;first=0;info(fresh?"Uusi patterni":dest.getFileName());
        session->host.connectMidi(active());grabKeyboardFocus();
    }
    void render(){
        stop();
        auto dest=folder.getNonexistentChildFile(project==File{}?"Loimi":project.getFileNameWithoutExtension(),".wav",false);
        session->render(dest);info("WAV   /   "+dest.getFullPathName());
    }
    void adjust(int which,int delta){
        auto& g=grid();g.volumeDigit=-1;
        if(which==0){g.remember();g.song.bpm=std::clamp(g.song.bpm+delta,30,300);changed();}
        if(which==1){g.length(g.song.length+delta);changed();}
        if(which==2)g.octave=std::clamp(g.octave+delta,0,7);
        if(which==3)g.step=std::clamp(g.step+delta,0,9);
        if(which>=2)dirty=true;
        repaint();
    }
    void enter(Cell c,int code){
        auto& g=grid();
        preview(active(),c,code);g.put(c);changed();
        if(!session->plugins[active()])info(tr("Nuotti kirjoitettu. Lisää soitin raidan otsikosta tai Ctrl+I."));
    }
    void handle(const KeyPress& k){
        auto& g=grid();
        const int before=active(), x=g.cursor.x,y=g.cursor.y;
        auto mods=k.getModifiers();
        bool ctrl=mods.isCtrlDown(),shift=mods.isShiftDown(),alt=mods.isAltDown();
        int code=k.getKeyCode();
        int ch=int(k.getTextCharacter());
        if(help){help=false;repaint();if(code!=KeyPress::F8Key)return;}
        if(k.isKeyCode(KeyPress::F1Key)){help=true;repaint();return;}
        if(k.isKeyCode(KeyPress::F8Key)){stop();return;}
        if(k.isKeyCode(KeyPress::F5Key)){start(0,false);return;}
        if(k.isKeyCode(KeyPress::F6Key)){start(ctrl?y:0,true);return;}
        if(k.isKeyCode(KeyPress::F7Key)){
            if(ctrl){g.mark=y;info("Merkki   /   "+pad(y,3));}
            else start(g.mark>=0?g.mark:y,false);
            return;
        }
        auto finish=[&]{route(before);reveal(g.cursor.y);};
        auto edit=[&]{changed();finish();};
        if(k.isKeyCode(KeyPress::escapeKey)){blockStart.reset();g.anchor.reset();g.volumeDigit=-1;finish();return;}
        if(k.isKeyCode(KeyPress::F2Key)){finish();return;}
        if(k.isKeyCode(KeyPress::tabKey)){
            g.volume=false;
            g.move(((before+(shift||ctrl?tracks-1:1))%tracks)*voices,y);finish();return;
        }
        if(ctrl){
            if(code=='S'){save(shift);return;}
            if(code=='O'){open(false);return;}
            if(code=='N'){open(true);return;}
            if(code=='I'){browse(before);return;}
            if(code=='A'){g.selectAll();finish();return;}
            if(code=='C'){g.copy();info("Kopioitu");return;}
            if(code=='X'){g.copy(true);edit();info("Leikattu");return;}
            if(code=='V'){g.paste(shift);edit();return;}
            if(code=='Z'||code=='Y'||code==KeyPress::backspaceKey){g.undo(code=='Y'||shift);edit();return;}
            if(code=='F'){follow=!follow;repaint();return;}
        }
        if(alt){
            if(code>='0'&&code<='9'){g.step=code-'0';dirty=true;repaint();return;}
            switch(code){
                case 'B':blockStart=g.cursor;g.anchor=g.cursor;info(tr("Valinnan alku merkitty. Siirry loppuun ja paina Alt+E."));break;
                case 'E':g.anchor=blockStart.value_or(Point{0,0});g.anchor->y=std::min(g.anchor->y,g.song.length-1);break;
                case 'L':g.selectColumn();break;
                case 'D':g.chunk();break;
                case 'U':blockStart.reset();g.anchor.reset();break;
                case 'C':g.copy();info("Kopioitu");return;
                case 'Z':g.copy(true);edit();return;
                case 'O':case 'M':g.paste(code=='M');edit();return;
                case 'Q':case 'A':g.transpose((code=='Q'?1:-1)*(shift?12:1));edit();return;
                default:return;
            }
            finish();return;
        }
        if(code==KeyPress::upKey||code==KeyPress::downKey){
            g.move(x,y+(code==KeyPress::upKey?-1:1)*(ctrl?4:1),shift);
        }else if(code==KeyPress::leftKey||code==KeyPress::rightKey){
            int d=code==KeyPress::leftKey?-1:1;
            if(shift||ctrl){g.move(x+d,y,shift);g.volume=false;}
            else{int field=std::clamp(x*2+int(g.volume)+d,0,lanes*2-1);g.volume=field%2;g.move(field/2,y);}
        }else if(code==KeyPress::homeKey||code==KeyPress::endKey){
            g.move(ctrl?(code==KeyPress::homeKey?0:lanes-1):x,code==KeyPress::homeKey?0:g.song.length-1,shift);
        }else if(code==KeyPress::pageUpKey||code==KeyPress::pageDownKey){
            g.move(x,y+(code==KeyPress::pageUpKey?-16:16),shift);
        }else if(code>=KeyPress::F9Key&&code<=KeyPress::F12Key){
            g.move(x,(code-KeyPress::F9Key)*g.song.length/4,shift);
        }else if(code==KeyPress::insertKey||code==KeyPress::deleteKey){
            if(g.anchor&&code==KeyPress::deleteKey)g.erase();
            else g.shift(code==KeyPress::insertKey,shift);
            edit();return;
        }else if(code==KeyPress::returnKey){panel(before);return;}
        else if(ctrl)return;
        else if(ch=='.'||code=='.'||code==KeyPress::numberPadDecimalPoint||code==KeyPress::numberPadDelete){
            g.erase();edit();return;
        }else if(ch=='/'||code==KeyPress::numberPadDivide){adjust(2,-1);return;}
        else if(ch=='*'||code==KeyPress::numberPadMultiply){adjust(2,1);return;}
        else if(code==KeyPress::backspaceKey){g.move(x,y-1);}
        else if(code==KeyPress::spaceKey){if(g.last.note!=empty){enter(g.last,code);finish();}return;}
        else if(g.volume){
            if(code>='0'&&code<='9'){g.digit(code-'0');edit();}
            else if(code>=KeyPress::numberPad0&&code<=KeyPress::numberPad9){g.digit(code-KeyPress::numberPad0);edit();}
            return;
        }else if(code=='1'||ch=='<'||ch==167||ch==96||code==KeyPress::numberPadSubtract){
            enter({code=='1'?cut:off},code);finish();return;
        }else{
            int note=code<128?g.pitch(char(code)):empty;
            if(note<0||code==previewKey)return;
            enter({note},code);
        }
        finish();
    }
    bool keyPressed(const KeyPress& k)override{run([&]{handle(k);});return true;}
    int laneAt(int x)const{return std::clamp((x-left)/colWidth(),0,lanes-1);}
    int rowAt(int y){return std::clamp(first+(y-top)/rh,0,grid().song.length-1);}
    bool isInterestedInFileDrag(const StringArray& f)override{return f.size()==1&&f[0].endsWithIgnoreCase(".vst3");}
    void filesDropped(const StringArray& f,int x,int y)override{
        run([&]{loadSynth(y>=104?laneAt(x)/voices:active(),File(f[0]));});
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        if(help||w.deltaY==0)return;
        int d=w.deltaY>0?1:-1;
        if(e.y>=56&&e.y<100&&e.x>=16&&e.x<672)adjust((e.x-16)/164,d);
        else{first=std::clamp(first-d*3,0,std::max(0,grid().song.length-visibleRows()));repaint();}
    }
    void mouseDrag(const MouseEvent& e)override{
        if(help||e.getMouseDownY()<top||e.getMouseDownY()>=getHeight()-61)return;
        int before=active();
        grid().move(laneAt(e.x),rowAt(e.y),true);
        run([&]{route(before);});
        reveal(grid().cursor.y);
    }
    void mouseDown(const MouseEvent& e)override{
        grabKeyboardFocus();
        if(help){help=false;repaint();return;}
        run([&]{
            if(e.y<56){
                if(e.x<148)return;
                switch((e.x-148)/94){
                    case 0:start(0,true);break;
                    case 1:stop();break;
                    case 2:open(false);break;
                    case 3:save(false);break;
                    case 4:render();break;
                    case 5:settings();break;
                    case 6:help=true;repaint();break;
                    case 7:open(true);break;
                }
                return;
            }
            if(e.y<102){
                if(e.x>=16&&e.x<672){
                    int offset=(e.x-16)%164;
                    if(offset<31||offset>=126)adjust((e.x-16)/164,(offset<31?-1:1)*(e.mods.isShiftDown()?4:1));
                }else if(e.x>=680){follow=!follow;repaint();}
                return;
            }
            if(e.y>=getHeight()-61||e.x<left)return;
            int x=laneAt(e.x),i=x/voices,old=active();
            if(e.y<140){
                grid().move(x,grid().cursor.y);route(old);repaint();
                if(e.x>=left+(i+1)*colWidth()*voices-48||e.mods.isRightButtonDown())panel(i);
                else browse(i);
            }else if(e.y>=top){
                grid().volume=(e.x-left)%colWidth()>=colWidth()*56/100;
                grid().move(x,rowAt(e.y),e.mods.isShiftDown());route(old);repaint();
            }
        });
    }
    void paint(Graphics& g)override{
        auto& m=grid();
        const Colour ink(0xff141e24),paper(0xfff1ecda),muted(0xff9cb0b9),mint(0xff83ddbb),amber(0xfff5bc76);
        g.fillAll(ink);
        auto rect=[&](int x,int y,int w,int h,Colour c){g.setColour(c);g.fillRect(x,y,w,h);};
        auto label=[&](int x,int y,int w,int h,String s,Colour c,int align=Justification::centred){
            g.setColour(c);g.drawText(s,x,y,w,h,Justification(align),true);
        };
        g.setFont(FontOptions(25,Font::bold));label(17,5,118,32,"LOIMI",paper,Justification::centredLeft);
        g.setFont(13.f);label(18,34,120,14,"TRACKER   0.1.0",muted,Justification::centredLeft);
        g.setFont(FontOptions(15,Font::bold));
        const char* buttons[]={"F6  Soita","F8  Stop","Avaa","Tallenna","Vie WAV","Audio","F1  Ohje","Uusi"};
        for(int i=0;i<8;i++){
            int x=148+i*94;
            rect(x,10,89,35,i==0?mint:Colour(0xff2b3c44));
            label(x,10,89,35,buttons[i],i?paper:ink);
        }
        const String params[]={"BPM   "+String(m.song.bpm),"Rivit   "+String(m.song.length),
            "Okt   "+String(m.octave),"Askel   "+String(m.step)};
        for(int i=0;i<4;i++){
            int x=16+i*164;
            rect(x,60,158,32,Colour(0xff223139));label(x,60,30,32,"-",mint);
            label(x+30,60,98,32,params[i],paper);label(x+127,60,30,32,"+",mint);
        }
        label(686,60,200,32,follow?"Seuranta   ON":"Seuranta   OFF",follow?mint:muted);
        auto cw=colWidth();
        label(0,105,left,34,"01",mint);label(0,139,left,24,"RIVI",muted);
        for(int i=0;i<tracks;++i){
            auto x=left+i*voices*cw,w=voices*cw;
            rect(x,104,w-4,34,i==active()?Colour(0xff30594f):Colour(0xff2c3b43));
            auto* p=session->plugins[i];
            label(x+10,104,w-65,34,pad(i+1)+"   "+(p?p->getName():tr("+ Lisää VST3")),paper,Justification::centredLeft);
            label(x+w-48,104,42,34,"UI",mint);
        }
        g.setFont(13.f);
        for(int i=0;i<lanes;i++){
            int x=left+i*cw;
            label(x,140,cw*56/100,22,"NUOTTI",muted);label(x+cw*56/100,140,cw*44/100,22,"VOL",muted);
        }
        auto mono=Font::getDefaultMonospacedFontName();
        g.setFont(FontOptions(mono,16.f,Font::bold));
        auto region=m.box();
        for(int y=first;y<std::min(first+visibleRows(),m.song.length);++y){
            int py=top+(y-first)*rh;
            auto shade=Colour(y%16==0?0xff30434a:y%4==0?0xff26363e:0xff1c292f);
            if(y==m.cursor.y)shade=Colour(0xff3d505c);
            if(y==playing)shade=Colour(0xff4a422f);
            rect(6,py,getWidth()-22,rh-1,shade);
            label(6,py,left-6,rh,pad(y,3),y==playing?amber:y%4==0?paper:muted);
            if(y==m.mark)rect(6,py,4,rh-1,mint);
            if(y==playing)rect(12,py,4,rh-1,amber);
            for(int i=0;i<lanes;i++){
                int x=left+i*cw,nw=cw*56/100;
                auto c=m.song.data[i][y];
                if(m.anchor&&region.contains({i,y}))rect(x,py,cw-2,rh-1,Colour(0xff395d80));
                bool cursor=m.cursor==Point{i,y};
                if(cursor)rect(x+(m.volume?nw:0),py,(m.volume?cw-nw:nw)-2,rh-1,mint);
                label(x,py,nw,rh,noteName(c.note),cursor&&!m.volume?ink:c.note==empty?Colour(0xff657982):c.note<0?amber:mint);
                String vol=c.note>=0?pad(c.volume):"..";
                if(cursor&&m.volume&&m.volumeDigit>=0)vol=String(m.volumeDigit)+"_";
                label(x+nw,py,cw-nw-2,rh,vol,cursor&&m.volume?ink:c.note<0?Colour(0xff657982):paper);
                rect(x+cw-(i%2?4:1),py,i%2?4:1,rh,ink);
            }
        }
        int base=getHeight()-59;
        rect(0,base,getWidth(),59,Colour(0xff213037));
        g.setFont(15.f);
        auto title=project==File{}?String("Uusi patterni"):project.getFileName();
        label(16,base+3,getWidth()-32,25,(dirty?"*  ":"")+title+"     /     "+pad(active()+1)+"    "+pad(m.cursor.y,3)
            +tr("       Z–M / Q–P   Nuotit       .   Tyhjennä       Alt+0–9   Askel       Ctrl+I   Soitin"),paper,Justification::centredLeft);
        label(16,base+28,getWidth()-32,24,message,muted,Justification::centredLeft);
        if(help){
            rect(0,0,getWidth(),getHeight(),Colours::black.withAlpha(.65f));
            int x=getWidth()/2-394,y=getHeight()/2-232;
            rect(x,y,788,464,Colour(0xff213238));
            g.setFont(FontOptions(20,Font::bold));
            label(x+22,y+12,740,35,tr("Näppäimet     /     Palaa painamalla mitä tahansa näppäintä"),mint);
            g.setFont(16.f);
            const char* lines[]{
                "Z S X D C V G B H N J M    /    Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P     Nuotit",
                "Nuoli oikealle   VOL 00–64      /      Tab ja Shift+Tab   Vaihda raitaa",
                ".   Tyhjennä       1   Katkaisu       < tai §   Note off       Väli   Toista merkintä",
                "Alt+1–9   Askel      Alt+0   Seuraava sarake      / ja *   Oktaavi",
                "Shift+nuolet tai hiiriveto   Valitse      Alt+B / E   Alku / loppu",
                "Alt+L   Sarake / koko patterni     Alt+D   Tahdin osa     Alt+U   Poista valinta",
                "Ctrl+C / X / V   Kopioi / leikkaa / liitä      Ctrl+Shift+V   Täytä vain tyhjät",
                "Ctrl+Z / Y   Kumoa / tee uudelleen       Alt+Q / A   Nosta / laske puolisävel",
                "Insert / Delete   Siirrä soluja alas / ylös     Shift mukana   Kaikki sarakkeet",
                "F5   Alusta      F6   Kierto      Ctrl+F6   Kursorista      F8   Pysäytä",
                "Ctrl+F7   Merkitse      F7   Merkistä tai kursorista      F9–F12   Neljännekset",
                "Ctrl+I   Lataa VST3      Enter   Avaa soitin      Ctrl+F   Seuranta",
                "Ctrl+N / O / S   Uusi / avaa / tallenna       Ctrl+Shift+S   Tallenna nimellä",
                "Ctrl+A   Valitse kaikki       Esc   Poista valinta       PgUp / PgDn   16 riviä"
            };
            for(int i=0;i<14;i++)label(x+26,y+54+i*28,742,26,tr(lines[i]),i%2?muted:paper,Justification::centredLeft);
        }
    }
};
}
