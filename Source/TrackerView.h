// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Mixer.h"
#include "Recovery.h"
#include "ProcessStats.h"
#include "CommandPalette.h"
#include "PlaybackOptions.h"
#include "Rack.h"
#include "WorkspaceBar.h"
#include "MidiRecording.h"
#include "WaveView.h"
#include "Arranger.h"
#include "ArrangeMedia.h"
#include "PhraseBrowser.h"
#include "AutomationView.h"
#include "RollDocument.h"
#include "Roll/PianoRoll.h"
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
    std::array<std::unique_ptr<EditorWindow>,maxTracks> windows;
    std::unique_ptr<Mixer> mixer;
    std::unique_ptr<RollDocument> document;
    std::unique_ptr<roll::PianoRoll> piano;
    std::unique_ptr<AutomationView> automation;
    std::unique_ptr<Arranger> arranger;
    std::unique_ptr<WaveView> wave;
    std::unique_ptr<WaveCapture> capture;
    File folder,project;
    Recovery recovery;
    bool dirty=false,help=false,follow=false;
    int first=0,playing=-1,playingPart=-1,previewTrack=-1,previewKey=0;
    String message;
    double showUntil=0;
    std::optional<Point> blockStart;
    PlaybackOptions playback;
    std::unique_ptr<Rack> rack;
    static File modeFile(){
        return File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("Loimi").getChildFile("space-mode.txt");
    }
    void chooseMode(){
        PopupMenu menu;
        const char* names[]={"Kierrä patternia alusta (F6)","Kierrä merkistä loppuun",
                             "Soita merkistä kerran","Soita kappale alusta (F5)"};
        for(int i=0;i<PlaybackOptions::modes;++i)
            menu.addItem(i+1,tr(names[i]),true,playback.mode==i);
        if(int result=menu.showMenu(PopupMenu::Options())){
            playback.mode=result-1;
            auto f=modeFile();
            f.getParentDirectory().createDirectory();
            if(!f.replaceWithText(String(playback.mode)))info(tr("Space-asetusta ei voitu tallentaa."));
            repaint();
        }
    }
    void toggleWrite(){
        playback.writeDuringPlay=!playback.writeDuringPlay;
        grid().volumeDigit=-1;
        info(playback.writeDuringPlay?tr("Trackerin muokkaus toiston aikana sallittu"):tr("Toiston aikana vain esikuuntelu"));
    }
    void space(){
        if(session->transport().isPlaying()||recording||capture){stop();return;}
        auto& m=grid();
        auto request=playback.request(m.mark,(wave||automation)?m.song.length:m.clipRows(m.part,active()));
        if(wave)session->setLoop();
        start(request.row,request.repeat,request.whole,playback.mode==PlaybackOptions::markLoop);
    }
    void setMarker(int row){
        grid().mark=std::clamp(row,-1,grid().song.length-1);
        info(row<0?tr("Aloitusmerkki poistettu"):tr("Aloitus   /   ")+pad(grid().mark,3));
        if(piano)piano->view.repaint();
    }
    int inputTrack(){return playback.destination(active());}
    bool locked(){return playback.locked(session->transport().isPlaying());}
    void refreshRack(){
        if(!rack)return;
        rack->input=playback.input;
        rack->slots={-1};
        rack->names.clear();
        rack->names.add(tr("Oman raidan soitin"));
        for(int i=0;i<grid().count();++i)if(session->plugins[i]){
            rack->slots.push_back(i);
            rack->names.add(instrumentName(i)+"   /   Raita "+pad(i+1));
        }
        rack->resized();rack->list.repaint();repaint();
    }
    void selectInput(int i){
        if(recording||capture||i < -1||i>=grid().count()||(i>=0&&!session->plugins[i]))return;
        release();playback.input=i;refreshRack();routeKeyboard(inputTrack());
        info(tr("Syöttö   /   ")+instrumentName(i));
        if(isShowing()){getTopLevelComponent()->toFront(true);grabKeyboardFocus();}
    }
    void showRack(){
        if(!rack){
            rack=std::make_unique<Rack>();
            rack->select=[this](int i,bool openEditor){
                run([&]{
                    if(capture||recording)return;
                    if(openEditor)panel(i);else selectInput(i);
                });
            };
            rack->key=[this](const KeyPress& key){return keyPressed(key);};
        }
        refreshRack();
        rack->setVisible(true);rack->toFront(true);
    }
    using Bar=WorkspaceBar;
    static constexpr int top=Bar::grid,left=64,rh=Bar::row;
    explicit View(te::Engine& e):engine(e),session(std::make_unique<Session>(e)),
        folder(File::getSpecialLocation(File::userMusicDirectory).getChildFile("Loimi")){
        playback.mode=std::clamp(modeFile().loadFileAsString().getIntValue(),0,int(PlaybackOptions::modes)-1);
        folder.createDirectory();
        session->create(folder.getNonexistentChildFile("Uusi",".loimi",false));
        setWantsKeyboardFocus(true);
        setSize(1120,728);
        info(tr("Valitse + VST3. Nimi avaa soittimen, oikea painike vaihtaa sen. INS valitsee nuotin soittimen."));
        startTimerHz(30);
    }
    ~View()override{stopTimer();recording.reset();stop();piano.reset();}
    Grid& grid(){return session->grid;}
    int active(){return grid().cursor.x/voices;}
    int visibleRows()const{return Bar::rows(getHeight());}
    bool showOrder=false;
    int orderOrigin=0,lastOrder=-1;
    static constexpr int rail=202;
    int orderRows()const{return std::max(1,(getHeight()-Bar::footer-Bar::tracks-111)/26);}
    void orderMenu(){
        PopupMenu options;
        auto& m=grid();
        options.addSectionHeader(tr("Lisää valitun osan perään"));
        for(int i=0;i<int(m.order.size());++i){
            auto& o=m.order[i];
            options.addItem(i+1,pad(i+1)+"   "+tr(o.label.name.c_str())+"   /   "+String(o.length)+tr(" riviä"));
        }
        int source=options.showMenu(PopupMenu::Options().withTargetComponent(this))-1;
        if(source>=0)repeatSource(source);
    }
    void repeatSource(int source){
        auto& m=grid();
        if(source<0||source>=int(m.order.size()))return;
        if(!editSections(*session,{SectionCommand::Kind::repeat,m.part,m.part,source})){info("Enintään 64 osaa.");return;}
        blockStart.reset();changed();info(tr("Linkitetty toisto lisätty. Ctrl+Shift+D irrottaa raidan."));
    }
    void orderClick(int x,int y,bool link,bool context){
        auto& m=grid();
        if(y<34){if(x>rail-42){showOrder=false;repaint();}else partMenu();return;}
        int row=(y-34)/26;
        if(row<orderRows()){
            int k=orderOrigin+row;
            if(k>=int(m.order.size()))return;
            if(link)repeatSource(k);
            else{switchPart(k);if(context)partMenu();}
        }else if(row==orderRows())arrange(x<rail/2?0:1);
        else if(row==orderRows()+1){if(x<rail/2)orderMenu();else editTitle(false);}
        else if(row==orderRows()+2)arrange(x<rail/2?3:4);
    }
    void editTitle(bool isTrack){
        if(Arranger::nameDialog(grid(),active(),isTrack)){dirty=true;repaint();if(mixer)mixer->repaint();}
    }
    void paintOrder(Graphics& gr){
        auto& m=grid();int n=int(m.order.size()),x=getWidth()-rail,y=Bar::tracks;
        int rows=orderRows();
        if(lastOrder!=m.part){
            orderOrigin=std::clamp(orderOrigin,m.part-rows+1,m.part);
            lastOrder=m.part;
        }
        orderOrigin=std::clamp(orderOrigin,0,std::max(0,n-rows));
        gr.setColour(Colour(0xff111e25));gr.fillRect(x,y,rail,getHeight()-Bar::footer-y);
        gr.setFont(FontOptions(14,Font::bold));gr.setColour(Colour(0xff83ddbb));
        gr.drawText("OSAT    "+pad(m.part+1)+" / "+pad(n),x+10,y,148,32,Justification::centredLeft);
        gr.drawText(tr("×"),x+rail-38,y,34,32,Justification::centred);
        y+=34;
        for(int r=0;r<rows&&orderOrigin+r<n;++r){
            int k=orderOrigin+r,py=y+r*26;
            auto& o=m.order[k];
            gr.setColour(Colour(k==m.part?0xff31584e:0xff22343d));gr.fillRect(x+4,py,rail-8,24);
            gr.setColour(trackColour(o.label,Colour(0xff4a6973)));gr.fillRect(x+4,py,4,24);
            if(k==playingPart){gr.setColour(Colour(0xffffc57b));gr.fillRect(x+9,py+4,3,16);}
            int ref=k;
            for(int j=0;j<k;++j)if(m.order[j].ids==o.ids){ref=j;break;}
            auto name=tr(o.label.name.c_str());if(name.isEmpty())name="Osa "+pad(ref+1);
            gr.setColour(Colour(k==m.part?0xffa3efd2:0xffe6eceb));
            gr.drawText(pad(k+1)+(ref!=k?tr(" ↗ "):"   ")+name,x+16,py,rail-64,24,Justification::centredLeft);
            gr.setColour(Colour(0xffa1b7c1));gr.drawText(String(o.length),x+rail-48,py,36,24,Justification::centredRight);
        }
        y+=rows*26;
        const char* labels[]={"Tyhjä","Kopioi","Toista…","Nimeä","↑ Siirrä","↓ Siirrä"};
        for(int i=0;i<6;++i){
            int xx=x+4+i%2*(rail/2),yy=y+i/2*26;
            gr.setColour(Colour(i==2?0xff31584e:0xff30434d));gr.fillRect(xx,yy,rail/2-8,24);
            gr.setColour(Colour(0xffe0eceb));gr.drawText(tr(labels[i]),xx,yy,rail/2-8,24,Justification::centred);
        }
    }
    struct Layout {
        int begin=0,end=0;
        std::array<int,maxTracks+1> x{};
        std::array<int,maxTracks> width{};
        int laneX(int col)const{return x[col/voices]+col%voices*width[col/voices];}
    };
    Layout layout()const{
        auto& m=session->grid;
        int available=std::max(500,getWidth()-left-16-(showOrder?rail:0));
        auto minWidth=[&](int t){return std::max(166,128*m.columns[t]);};
        Layout out;
        int used=0;
        for(int i=0;i<m.count();++i){
            if(used+minWidth(i)>available){
                if(i>m.cursor.x/voices)break;
                out.begin=i;used=0;
            }
            used+=minWidth(i);out.end=i+1;
        }
        int extra=(available-used)/(out.end-out.begin);
        out.x[out.begin]=left;
        for(int i=out.begin;i<out.end;++i){
            out.width[i]=(minWidth(i)+extra)/m.columns[i];
            out.x[i+1]=out.x[i]+out.width[i]*m.columns[i];
        }
        return out;
    }
    int laneAt(int px)const{
        auto l=layout();
        int t=l.begin;
        while(t+1<l.end&&px>=l.x[t+1])++t;
        return t*voices+std::clamp((px-l.x[t])/l.width[t],0,session->grid.columns[t]-1);
    }
    void columnMenu(int t){
        auto& m=grid();int minimum=m.needed(t);
        PopupMenu options;
        options.addSectionHeader("Nuottisarakkeet");
        for(int n=1;n<=voices;++n)
            options.addItem(n,String(n)+(n==1?" sarake":" saraketta"),n>=minimum,n==m.columns[t]);
        if(minimum>1)options.addSectionHeader(tr("Käytössä olevat sarakkeet pysyvät näkyvissä"));
        int n=options.showMenu(PopupMenu::Options().withTargetComponent(this)
            .withTargetScreenArea({Desktop::getMousePosition().x,Desktop::getMousePosition().y,1,1}));
        if(!n||n==m.columns[t])return;
        m.remember();m.columns[t]=n;m.move(t*voices,m.cursor.y);dirty=true;repaint();
    }
    void resized()override{
        reveal(grid().cursor.y);
        if(arranger)arranger->setBounds(0,Bar::height,getWidth(),getHeight()-Bar::height);
        if(wave)wave->setBounds(0,Bar::height,getWidth(),getHeight()-Bar::height);
        if(automation)automation->setBounds(0,Bar::height,getWidth(),getHeight()-Bar::height);
        if(piano)piano->setBounds(0,Bar::height,getWidth(),getHeight()-Bar::height);
    }
    void selectTouched(){
        unsigned latest=0;
        int param=-1;
        te::ExternalPlugin* owner=nullptr;
        auto inspect=[&](te::ExternalPlugin* plugin,EditorWindow* editor){
            if(editor&&editor->gesture.load()>latest){
                latest=editor->gesture.load();param=editor->touched.load();owner=plugin;
            }
        };
        inspect(session->plugins[active()],windows[active()].get());
        if(mixer)for(auto& [plugin,editor]:mixer->editors)inspect(plugin,editor.get());
        if(!owner||!automation->useGesture(*owner,param)){
            automation->hint=tr("Käännä valitun raidan tai masterin VST3-nuppia ja yritä uudelleen, tai valitse parametri luettelosta.");
            automation->repaint();
        }
    }
    void toggleAutomation(){
        release();
        if(automation){
            automation.reset();
            if(isShowing())grabKeyboardFocus();
            reveal(grid().cursor.y);return;
        }
        if(piano)toggleRoll();
        automation=std::make_unique<AutomationView>(*session,active(),dirty);
        automation->selectPart=[this](int part){switchPart(part);};
        automation->lastTouched=[this]{selectTouched();};
        addAndMakeVisible(*automation);resized();
        if(isShowing())automation->grabKeyboardFocus();
        repaint();
    }
    void toggleRoll(){
        if(automation)toggleAutomation();
        release();
        if(piano){
            piano->cancel();
            piano.reset();document.reset();
            if(isShowing())grabKeyboardFocus();
            reveal(grid().cursor.y);return;
        }
        document=std::make_unique<RollDocument>(grid(),active());
        document->changed=[this]{run([this]{changed();});};
        document->warning=[](const char* msg){
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Loimi",tr(msg));
        };
        piano=std::make_unique<roll::PianoRoll>(*document);
        piano->view.setStart=[this](int row){
            auto& t=session->transport();
            if(!t.isPlaying()||t.isRecording()||t.isRecordingStopping()||recording||capture){
                setMarker(row);return;
            }
            const int track=document->track;
            const int target=document->playbackRow(row);
            const int local=target-grid().startRow(grid().part,track);
            setMarker(local);
            session->seekClip(track,target);
            piano->setPlayhead(double(local)*rowTicks);
        };
        piano->view.getStart=[this]{return grid().mark;};
        piano->view.onPreviewStart=[this](int pitch,int velocity,int instrument){
            release();
            int dest=instrument==-1?active():instrument;
            if(dest>=0&&dest<grid().count()&&session->plugins[dest]){
                preparePreview();
                previewTrack=dest;
                session->track(previewTrack).playGuideNote(pitch,te::MidiChannel(1),velocity,true,true);
            }
        };
        piano->view.onPreviewStop=[this]{release();};
        addAndMakeVisible(*piano);resized();
        auto file=File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("Loimi").getChildFile("pianorulla.json");
        if(file.existsAsFile())piano->setTuning(roll::Tuning::fromJson(file.loadFileAsString()));
        piano->view.fit();
        if(isShowing())piano->view.grabKeyboardFocus();
        repaint();
    }
    std::deque<Mixer::Change> pendingMix;
    enum class TrackSwitch { mute,solo };
    static juce::Rectangle<int> badgeBounds(TrackSwitch control){
        return {control==TrackSwitch::mute?1:32,Bar::tracks+2,29,22};
    }
    std::optional<TrackSwitch> badgeAt(int x,int y)const{
        for(auto control:{TrackSwitch::mute,TrackSwitch::solo})
            if(badgeBounds(control).contains(x,y)){
                for(int i=0;i<session->grid.count();++i){
                    auto& track=session->track(i);
                    if(control==TrackSwitch::solo?track.isSolo(false):track.isMuted(false))return control;
                }
            }
        return {};
    }
    std::optional<TrackSwitch> hoveredBadge;
    void hoverBadge(std::optional<TrackSwitch> next){
        if(next==hoveredBadge)return;
        hoveredBadge=next;
        setMouseCursor(next?MouseCursor::PointingHandCursor:MouseCursor::NormalCursor);
        repaint();
    }
    void mouseMove(const MouseEvent& e)override{
        if(help||recording||capture||currentView()!=Bar::tracker)hoverBadge({});
        else hoverBadge(badgeAt(e.x,e.y));
    }
    void mouseExit(const MouseEvent&)override{hoverBadge({});}
    void clearTrackSwitches(TrackSwitch control){
        const bool solo=control==TrackSwitch::solo;
        std::vector<int> affected;
        for(int i=0;i<grid().count();++i){
            auto& track=session->track(i);
            if(solo?track.isSolo(false):track.isMuted(false))affected.push_back(i);
        }
        if(affected.empty())return;
        const int id=solo?3:2;
        if(mixer)mixer->record(-1,id,1,0,false,affected);
        else{
            if(pendingMix.size()>=128)pendingMix.pop_front();
            pendingMix.push_back({-1,id,1,0,affected});
        }
        for(int i:affected){
            auto& track=session->track(i);
            if(solo)track.setSolo(false);
            else track.setMute(false);
            if(mixer)for(auto& strip:mixer->strips)if(strip->index==i)
                (solo?strip->solo:strip->mute).setToggleState(false,dontSendNotification);
        }
        dirty=true;
        hoverBadge({});
        info(tr(solo?"Soolot poistettu":"Mykistykset poistettu")+tr("   /   Kumoa mikserissä (Ctrl+M)"));
    }
    void toggleTrack(int i,TrackSwitch control){
        const bool solo=control==TrackSwitch::solo;
        auto& track=session->track(i);
        const bool was=solo?track.isSolo(false):track.isMuted(false);
        if(solo)track.setSolo(!was);
        else track.setMute(!was);
        const int id=solo?3:2;
        dirty=true;
        if(mixer){
            mixer->record(i,id,was,!was,false);
            for(auto& strip:mixer->strips)if(strip->index==i)
                (solo?strip->solo:strip->mute).setToggleState(!was,dontSendNotification);
        }else{
            if(pendingMix.size()>=128)pendingMix.pop_front();
            pendingMix.push_back({i,id,float(was),float(!was)});
        }
        info("Raita "+pad(i+1)+(solo?"   Solo":"   Mute")+(was?" OFF":" ON"));
    }
    void toggleSolo(int i){toggleTrack(i,TrackSwitch::solo);}
    void toggleMute(int i){toggleTrack(i,TrackSwitch::mute);}
    static int switchX(int right,TrackSwitch control){
        return right-(control==TrackSwitch::mute?90:62);
    }
    bool trackSwitchClick(int i,int px,int right){
        for(auto control:{TrackSwitch::mute,TrackSwitch::solo}){
            int x=switchX(right,control);
            if(px>=x&&px<x+26){toggleTrack(i,control);return true;}
        }
        return false;
    }
    void showMixer(){
        release();
        if(!mixer){
            mixer=std::make_unique<Mixer>(*session,dirty,active());
            mixer->past.swap(pendingMix);
            mixer->buttons();
            mixer->trackSwitchChanged=[this]{repaint();};
            mixer->transportKey=[this](const KeyPress& key){return keyPressed(key);};
        }else if(mixer->page!=active()/mixer->channels){
            mixer->page=active()/mixer->channels;mixer->refresh();
        }
        mixer->setVisible(true);mixer->toFront(true);
    }
    void trackMenu(){
        auto& m=grid();
        PopupMenu options;
        options.addItem(1,tr("+ Lisää raita"),m.count()<maxTracks);
        options.addItem(2,"Poista raita "+pad(active()+1),m.count()>1);
        options.addSeparator();
        for(int i=0;i<m.count();++i)
            options.addItem(i+3,pad(i+1)+"   "+(session->plugins[i]?session->plugins[i]->getName():session->audio(i).empty()?tr("Tyhjä"):"WAV "+session->audio(i).front()->getName()),true,i==active());
        auto result=options.showMenu(PopupMenu::Options().withTargetScreenArea(
            localAreaToGlobal(juce::Rectangle<int>{Bar(getWidth()).controls[4].x,Bar::height,78,32})));
        if(!result)return;
        int old=active();
        if(result>=3){
            m.move((result-3)*voices,m.cursor.y);route(old);repaint();return;
        }
        if(result==2&&session->rack(old)){info(tr("Sulje ensin soittimen lisälähdöt mikserissä."));return;}
        if(result==2&&!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi",
            tr("Poistetaanko raita ")+pad(old+1)+tr(" kuvioineen, klippeineen ja efekteineen? Tätä ei voi kumota."),"Poista","Peru"))return;
        stop();
        bool visible=mixer&&mixer->isVisible();
        juce::Rectangle<int> bounds;
        if(visible)bounds=mixer->getBounds();
        mixer.reset();pendingMix.clear();
        if(result==2)windows[old].reset();
        session->resizeTracks(result==1?-1:old);
        if(result==2){
            playback.removed(old);
            if(pending)for(auto& n:pending->notes){
                if(n.instrument==old)n.instrument=-2;
                else if(n.instrument>old)--n.instrument;
            }
            for(int i=old;i<m.count();++i)windows[i]=std::move(windows[i+1]);
        }else m.move((m.count()-1)*voices,m.cursor.y);
        refreshRack();blockStart.reset();dirty=true;
        info(tr("Raitoja   ")+String(m.count())+tr("    /    Raitamuutos tyhjensi kumoamishistorian."));
        if(visible){showMixer();mixer->setBounds(bounds);}
        routeKeyboard(inputTrack());grabKeyboardFocus();
    }
    void info(String s){if(arranger){arranger->hint=s;arranger->repaint();}if(wave){wave->hint=s;wave->repaint();}message=s;showUntil=Time::getMillisecondCounterHiRes()+4000.;repaint();}
    template<class F> void run(F action){
        try{action();}catch(const std::exception& e){info(tr(e.what()));}
    }
    void release(){
        if(previewTrack>=0)session->track(previewTrack).turnOffGuideNotes();
        previewTrack=-1;previewKey=0;
    }
    // Guide notes need a live playback graph even with no physical MIDI input.
    void preparePreview(){
        auto& transport=session->transport();
        if(!transport.getCurrentPlaybackContext())transport.ensureContextAllocated();
    }
    void preview(int lane,Cell c,int key){
        release();
        if(c.note>=0 && c.volume>0 && session->plugins[lane]){
            preparePreview();
            previewTrack=lane;previewKey=key;
            session->track(lane).playGuideNote(c.note,te::MidiChannel(1),std::min(127,2*c.volume),true,true);
        }
    }
    void focusLost(FocusChangeType)override{release();}
    bool keyStateChanged(bool down)override{
        if(!down && previewKey && !KeyPress::isKeyCurrentlyDown(previewKey))release();
        return false;
    }
    String midiID;
    int retries=0,retryFrame=0;
    bool lead=false,click=true;
    std::unique_ptr<MidiRecording> recording;
    std::unique_ptr<MidiTake> pending;
    MidiPort selectedPort(){
        auto ports=physicalPorts(engine);
        if(midiID.isEmpty()&&!ports.empty()){
            auto rank=[](const MidiPort& p){
                auto n=p->getName();
                return n.containsIgnoreCase("DAW")?0:n.containsIgnoreCase("Launchkey")?2:1;
            };
            midiID=(*std::max_element(ports.begin(),ports.end(),
                [&](auto& a,auto& b){return rank(a)<rank(b);}))->getDeviceID();
        }
        for(auto& p:ports)if(p->getDeviceID()==midiID)return p;
        return {};
    }
    bool routeKeyboard(int index,bool retry=true){
        if(retry)retries=0;
        if(!selectedPort())return false;
        bool ok=session->host.connectMidi(index,midiID);
        if(!ok&&retry)retries=5;
        return ok;
    }
    void applyTake(){
        if(!pending)return;
        std::string error;
        if(!pending->insert(grid(),active(),error)){
            info(tr(error.c_str())+tr("  MIDI-valikosta voit yrittää uudelleen."));return;
        }
        int count=pending->started;
        pending.reset();
        blockStart.reset();grid().clearBlock();changed();
        info("MIDI   /   "+String(count)+" nuottia    F3 pianorulla    Ctrl+Z kumoaa oton");
    }
    void midiMenu(){
        auto ports=physicalPorts(engine);
        selectedPort();
        PopupMenu options;
        options.addSectionHeader("MIDI-tulo");
        if(ports.empty())options.addItem(6,tr("Ei tuloja"),false);
        int id=10;
        for(auto& p:ports)options.addItem(id++,p->getName(),true,p->getDeviceID()==midiID);
        options.addItem(1,tr("Etsi laitteet uudelleen"));
        options.addSeparator();
        options.addItem(2,"Metronomi",true,click);
        options.addItem(3,"Harjoituskierros ennen ottoa",true,lead);
        if(pending){
            options.addItem(4,tr("Lisää odottava otto tähän kuvioon"));
            options.addItem(5,tr("Hylkää odottava otto"));
        }
        auto result=options.showMenu(PopupMenu::Options().withTargetComponent(this)
            .withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>{Bar(getWidth()).controls[5].x,Bar::height,54,32})));
        if(result==1){
            engine.getDeviceManager().rescanMidiDeviceList();retries=5;
            info(tr("Avaa MIDI uudelleen ja valitse koskettimisto."));
        }else if(result==2)click=!click;
        else if(result==3)lead=!lead;
        else if(result==4)applyTake();
        else if(result==5){pending.reset();info(tr("Otto hylätty."));}
        else if(result>=10){
            if(auto* p=session->plugins[inputTrack()])p->midiPanic();
            auto port=ports.at(result-10);
            midiID=port->getDeviceID();routeKeyboard(inputTrack());
            info("MIDI   /   "+port->getName()+"    Ctrl+R   REC");
        }
        grabKeyboardFocus();
    }
    void beginRecording(){
        if(piano)toggleRoll();
        if(automation)toggleAutomation();
        if(pending){info(tr("Lisää tai hylkää edellinen otto MIDI-valikosta."));return;}
        if(!session->plugins[inputTrack()]){info(tr("Lisää ensin soitin raidalle (Ctrl+I)."));return;}
        auto port=selectedPort();
        if(!port){info(tr("Kytke koskettimisto ja valitse tulo MIDI-valikosta."));return;}
        if(!engine.getDeviceManager().deviceManager.getCurrentAudioDevice()){
            info(tr("Valitse ensin äänilaite Audio-valikosta."));return;
        }
        stop();
        if(!routeKeyboard(inputTrack())){info(tr("MIDI-tulo avautuu. Kokeile REC uudelleen."));return;}
        recording=std::make_unique<MidiRecording>(*session,active(),port,lead,click);
        if(mixer)mixer->setEnabled(false);
        info(port->getName()+"   /   "+String(grid().loopLength(active()))+tr(" riviä   /   ")+String(grid().linked(active()))+" osassa");
    }
    void finishRecording(bool cancel=false){
        auto rec=std::move(recording);
        if(!rec)return;
        if(mixer)mixer->setEnabled(true);
        rec->close();
        if(inputTrack()!=active())if(auto* p=session->plugins[inputTrack()])p->midiPanic();
        playing=playingPart=-1;reveal(grid().cursor.y);
        if(cancel)info("Otto peruttu.");
        else if(rec->inbox.overflow.load())info(tr("MIDI-puskuri täyttyi. Otto hylätty."));
        else if(!rec->take.started)info("Ei uusia nuotteja.");
        else{
            for(auto& note:rec->take.notes)note.instrument=playback.input;
            pending=std::make_unique<MidiTake>(std::move(rec->take));
            applyTake();
        }
    }
    void endAudio(bool cancel=false){
        if(!capture)return;
        auto take=std::move(capture);
        if(mixer)mixer->setEnabled(true);
        wave->capturing=false;
        for(auto& btn:wave->controls)btn.setEnabled(true);
        auto* added=take->finish(cancel);
        if(added)dirty=true;
        wave->select(added?added:wave->current);
        if(!added)wave->hint=cancel?"Otto peruttu.":tr("Ei uutta klippiä. Tarkista Tulo ja Laitteet.");
        session->setLoop();repaint();
    }
    void startAudio(){
        if(capture)return;
        check(wave->inputID.isNotEmpty(),"Valitse ensin Tulo. Tarkista tarvittaessa Laitteet.");
        auto* dev=engine.getDeviceManager().deviceManager.getCurrentAudioDevice();
        check(dev&&!dev->getActiveInputChannels().isZero(),"Ota äänitulo käyttöön kohdasta Laitteet.");
        stop();
        auto take=std::make_unique<WaveCapture>(*session,active());
        take->start(wave->inputID,wave->cursor);
        capture=std::move(take);
        wave->capturing=true;
        for(auto& btn:wave->controls)btn.setEnabled(false);
        if(mixer)mixer->setEnabled(false);
        if(isShowing())grabKeyboardFocus();
        repaint();
    }
    void closeWave(){
        if(!wave)return;
        stop();wave.reset();session->setLoop();repaint();
        if(isShowing())grabKeyboardFocus();
    }
    void openWave(int i){
        if(session->plugins[i]){
            PopupMenu actions;actions.addItem(1,tr("Äänilaite"));actions.addItem(2,tr("Lisää uusi audioraita"),grid().count()<maxTracks);
            int choice=actions.showMenu(PopupMenu::Options().withTargetComponent(this));
            if(choice==1){settings();return;}
            if(choice!=2)return;
            if(automation)toggleAutomation();
            if(piano)toggleRoll();
            stop();mixer.reset();pendingMix.clear();session->resizeTracks();dirty=true;i=grid().count()-1;
        }
        if(automation)toggleAutomation();
        if(piano)toggleRoll();
        stop();
        int old=active();grid().move(i*voices,grid().cursor.y);route(old);
        wave=std::make_unique<WaveView>(*session,i,dirty);
        wave->browse=[this]{
            FileChooser chooser("Tuo WAV",folder,"*.wav");
            if(chooser.browseForFileToOpen())wave->add(chooser.getResult());
        };
        wave->settings=[this]{settings();};
        wave->record=[this]{startAudio();};
        addAndMakeVisible(*wave);resized();repaint();
        if(isShowing())grabKeyboardFocus();
    }
    void stop(){
        if(capture){endAudio();return;}
        if(wave)session->setLoop();
        if(recording){finishRecording();return;}
        if(auto* p=session->plugins[inputTrack()])p->midiPanic();
        if(piano){piano->cancel();piano->setPlayhead({});}
        release();
        session->transport().stop(false,false);
        playing=playingPart=-1;reveal(grid().cursor.y);
    }
    void start(int at,bool loop,bool all=false,bool fromMark=false){
        release();
        auto& m=grid();
        int shift=(wave||automation)?0:m.startRow(m.part,active())-m.offset(m.part);
        int length=(wave||automation)?m.song.length:m.clipRows(m.part,active());
        const int offset=fromMark?std::clamp(at,0,length-1):0;
        session->start(at+shift,loop,all,shift+offset,length-offset,fromMark);
        info(loop?tr("Patternin toisto    /    F8 pysäyttää"):tr("Toisto    /    F8 pysäyttää"));
    }
    void reveal(int row){
        first=std::clamp(first,std::max(0,row-visibleRows()+1),row);
        first=std::min(first,std::max(0,grid().song.length-visibleRows()));
        repaint();
    }
    void collectPluginEdits(){
        auto read=[this](auto& window){
            if(window&&window->edited.exchange(false))dirty=true;
        };
        for(auto& window:windows)read(window);
        if(mixer)for(auto& item:mixer->editors)read(item.second);
    }
    bool shownDirty=false;
    void timerCallback()override{
        if(inBrowser)return;
        collectPluginEdits();
        if(showUntil>0&&Time::getMillisecondCounterHiRes()>=showUntil){showUntil=0;repaint();}
        if(recording){
            if(!recording->pump()){run([this]{finishRecording();});return;}
            repaint();
        }else if(retries&&++retryFrame%5==0){
            --retries;
            run([this]{if(routeKeyboard(inputTrack(),false))retries=0;});
        }
        if(dirty&&!capture&&!recording&&!pending&&Time::getMillisecondCounterHiRes()>=recovery.due
            &&Component::getCurrentlyModalComponent()==nullptr&&!ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown()){
            try{recovery.tick(*session,project,Time::getMillisecondCounterHiRes(),true);}
            catch(const std::exception& e){info(tr("Palautuskopio epäonnistui / ")+tr(e.what()));}
        }
        if(shownDirty!=dirty){shownDirty=dirty;repaint();}
        if(previewKey && !KeyPress::isKeyCurrentlyDown(previewKey))release();
        auto& t=session->transport();
        auto& m=grid();
        const double position=t.isPlaying()?t.getPosition().inSeconds()*m.song.bpm/15.:-1.;
        const int row=int(position);
        if(arranger){
            if(t.isPlaying()){
                if(follow&&!arranger->dragging()&&row>=0&&row<arranger->extent()&&
                   (row<arranger->origin||row>=arranger->origin+arranger->spanRows()))
                    arranger->origin=std::clamp(row,0,arranger->extent()-arranger->spanRows());
                if(!t.looping.get()&&row>=m.total()&&t.getPosition().inSeconds()>=session->songEnd())stop();
                arranger->repaint();
            }
            return;
        }
        if(wave){
            wave->repaint();
            if(capture&&!t.isRecording()&&!t.isRecordingStopping())run([this]{endAudio();});
            else if(!capture&&!t.looping.get()&&position>=m.total()&&t.getPosition().inSeconds()>=session->songEnd())stop();
            return;
        }
        if(row>=m.midiEnd()){
            if(t.getPosition().inSeconds()>=session->songEnd())stop();
            return;
        }
        int section=row<0?-1:m.hit(row,active());
        if(row>=0&&row>=m.startRow(m.part,active())&&row<m.startRow(m.part,active())+m.clipRows(m.part,active()))section=m.part;
        int y=section<0?-1:row-m.startRow(section,active());
        if(piano){
            const auto target=document->track;
            if(section>=0&&m.order[section].ids[target]==m.id(target)){
                double local=(position-m.startRow(section,target))*rowTicks;
                int period=m.source(target).loop*rowTicks;
                if(period)local=std::fmod(local,double(period));
                if(local<document->length())piano->setPlayhead(local);
                else piano->setPlayhead({});
            }else piano->setPlayhead({});
        }
        if(playingPart!=section||playing!=y){
            bool boundary=playingPart!=section;
            playingPart=section;playing=y;
            if(!piano&&!automation&&!recording&&boundary&&follow&&section>=0&&section!=m.part&&!t.looping.get()){
                m.selectPart(section);blockStart.reset();
            }
            if(piano||automation)return;
            if(playing<0||follow)reveal(playing<0?m.cursor.y:std::min(y,m.song.length-1));
            else repaint();
        }
    }
    void changed(){
        dirty=true;session->sync();reveal(grid().cursor.y);
    }
    void route(int before){
        if(active()!=before){
            release();
            if(playback.input>=0)return;
            if(auto* p=session->plugins[before])p->midiPanic();
            if(session->plugins[active()]||session->plugins[before])routeKeyboard(inputTrack());
        }
    }
    void loadSynth(int i,File f,const juce::PluginDescription* picked=nullptr){
        auto bundle=f.getParentDirectory().getParentDirectory().getParentDirectory();
        if(bundle.hasFileExtension("vst3")&&f.getParentDirectory().getParentDirectory().getFileName()=="Contents")f=bundle;
        check(f.hasFileExtension("vst3"),"Select a VST3 instrument");
        if(session->plugins[i]&&!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi",
            tr("Korvataanko ")+session->plugins[i]->getName()+tr(" kaikilla sitä käyttävillä nuoteilla? Vaihtoa ei voi kumota."),"Vaihda","Peru"))return;
        stop();windows[i].reset();
        session->install(i,f,true,picked);dirty=true;
        if(mixer)mixer->repaint();
        grid().move(i*voices,grid().cursor.y);grid().volume=false;
        refreshRack();routeKeyboard(inputTrack());preparePreview();
        info(session->plugins[i]->getName()+tr("    /    Kirjoita Z X C V tai Q W E R. F6 soittaa."));
        if(isShowing())grabKeyboardFocus();
    }
    void browse(int i,bool fx=false){
        release();
        bool allowSynth=session->audio(i).empty()&&!session->rack(i);
        EffectPicker picker(allowSynth&&!fx,allowSynth);
        DialogWindow::LaunchOptions options;
        options.content.setNonOwned(&picker);
        options.dialogTitle="Loimi / VST3   /   Raita "+pad(i+1)+"   "+tr(grid().labels[i].name.c_str());
        options.dialogBackgroundColour=Colour(0xff162329);
        options.resizable=false;
        const int result=options.runModal();
        picker.stopScan();
        grabKeyboardFocus();
        File file;
        if(result==1)file=File(picker.choice.fileOrIdentifier);
        else if(result==2){
            FileChooser chooser(picker.instruments?tr("Valitse luotettu VST3-soitin"):tr("Valitse luotettu VST3-efekti"),File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
            if(!chooser.browseForFileToOpen())return;
            file=chooser.getResult();
        }else return;
        auto* description=result==1?&picker.choice:nullptr;
        if(picker.instruments){loadSynth(i,file,description);return;}
        auto* plugin=session->install(i,file,false,description);
        dirty=true;
        if(mixer)for(auto& strip:mixer->strips)if(strip->index==i)strip->refresh();
        info("FX   /   "+pad(i+1)+"   "+plugin->getName()+tr("    Ctrl+M   Mikseri"));
    }
    void panel(int i){
        if(!session->audio(i).empty()){openWave(i);return;}
        if(!session->plugins[i]){browse(i);return;}
        release();
        repaint();
        if(!windows[i])windows[i]=std::make_unique<EditorWindow>(*session->plugins[i]->getAudioPluginInstance());
        windows[i]->setVisible(true);windows[i]->toFront(true);
    }
    void settings(){
        stop();
        DialogWindow::LaunchOptions opt;
        opt.dialogTitle="Loimi / Audio";
        opt.dialogBackgroundColour=Colour(0xff20282e);
        opt.content.setOwned(new AudioDeviceSelectorComponent(engine.getDeviceManager().deviceManager,0,64,2,2,false,false,true,true));
        opt.content->setSize(520,420);opt.runModal();
        routeKeyboard(inputTrack());grabKeyboardFocus();
    }
    void save(bool saveAs){
        release();
        File dest=project;
        if(saveAs||dest==File{}){
            FileChooser chooser("Tallenna Loimi",folder.getNonexistentChildFile("Kappale",".loimi",false),"*.loimi");
            if(!chooser.browseForFileToSave(true))return;
            dest=chooser.getResult().withFileExtension("loimi");
            if(dest!=chooser.getResult()&&dest.existsAsFile()&&!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi","Korvataanko "+dest.getFileName()+"?"))return;
        }
        collectPluginEdits();
        check(!recovery.contains(dest),"Valitse tallennuskansio palautuskansion ulkopuolelta.");
        session->save(dest);project=dest;dirty=false;
        recovery.due=Time::getMillisecondCounterHiRes()+Recovery::interval;
        info("Tallennettu   /   "+dest.getFullPathName());
    }
    bool discard(){
        if(capture)endAudio();
        if(recording)finishRecording();
        if(pending&&!AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Loimi",tr("Hylätäänkö lisäämätön MIDI-otto?")))return false;
        collectPluginEdits();
        if(!dirty)return true;
        int choice=AlertWindow::showYesNoCancelBox(MessageBoxIconType::QuestionIcon,"Loimi",
            "Tallennetaanko muutokset?", "Tallenna",tr("Hylkää"),"Peru");
        if(choice==1){run([this]{save(false);});return !dirty;}
        return choice==2;
    }
    void open(bool fresh,bool recover=false){
        stop();
        if(!discard())return;
        File dest;
        auto next=std::make_unique<Session>(engine);
        if(fresh)next->create(folder.getNonexistentChildFile("Uusi",".loimi",false));
        else{
            if(recover&&!recovery.root.isDirectory()){info(tr("Palautuskopioita ei vielä ole."));return;}
            FileChooser chooser(recover?"Avaa palautuskopio":"Avaa Loimi",recover?recovery.root:folder,"*.loimi");
            if(!chooser.browseForFileToOpen())return;
            dest=chooser.getResult();next->restore(dest);
        }
        bool restored=recovery.contains(dest);
        pending.reset();recovery.reset();
        next->grid.clipboard=grid().clipboard;
        // A numeric slot in a different project may refer to a different plug-in.
        for(auto& col:next->grid.clipboard)for(auto& cell:col){
            if(cell.instrument>=0)cell.instrument=-2;
            for(auto& n:cell.extra)if(n.instrument>=0)n.instrument=-2;
        }
        arranger.reset();wave.reset();automation.reset();piano.reset();document.reset();mixer.reset();pendingMix.clear();windows={};session=std::move(next);project=restored?File{}:dest;
        playback.input=-1;refreshRack();blockStart.reset();dirty=restored;first=0;info(restored?tr("Palautettu kopio. Tallenna nimellä (Ctrl+S)."):fresh?"Uusi kappale":dest.getFileName());
        routeKeyboard(inputTrack());grabKeyboardFocus();
        for(int i=0;i<grid().count();++i)for(auto* w:session->audio(i)){
            auto file=w->getOriginalFile();
            if(!file.existsAsFile()){info("WAV puuttuu / "+file.getFullPathName());return;}
        }
    }
    void render(){
        stop();
        auto dest=folder.getNonexistentChildFile(project==File{}?"Loimi":project.getFileNameWithoutExtension(),".wav",false);
        session->render(dest);info("WAV   /   "+dest.getFullPathName());
    }
    void switchPart(int number){
        auto& m=grid();
        m.selectPart(number);blockStart.reset();
        session->sync();reveal(m.cursor.y);
        info("Osa "+pad(m.part+1)+" / "+pad(int(m.order.size())));
    }
    void arrange(int action){
        auto& m=grid();
        int a=arranger?arranger->firstPart():m.part,b=arranger?arranger->lastPart():m.part;
        if(!editSections(*session,{static_cast<SectionCommand::Kind>(action),a,b})){
            info(tr("Tarkista valinta ja osarajat (1–64 osaa)."));return;
        }
        blockStart.reset();
        if(arranger){
            arranger->clearSelection();
            if(a!=b&&action!=0&&action!=2)arranger->anchorPart=m.part+b-a;
            arranger->audioRow=-1;
        }
        changed();
        info(tr("Sovitus päivitetty. Ctrl+Z kumoaa."));
    }
    bool inBrowser=false;
    void browsePatterns(int t){
        if(!session->audio(t).empty()){info(tr("Valitse MIDI-raita."));return;}
        release();grid().commit();
        ScopedValueSetter<bool> guard(inBrowser,true);
        PhraseBrowser browser(*session,t);
        if(browser.show()){dirty=true;info(tr("Varasto päivitetty. Ctrl+Z kumoaa."));}
        if(isShowing())grabKeyboardFocus();
        repaint();if(arranger)arranger->repaint();
    }
    void phrase(int t,int action){
        auto& m=grid();
        blockStart.reset();
        if(action<0){
            if(!m.fork(t,action==-1)){info("Kuviota ei voitu lisätä.");return;}
        }else if(!m.copyPhrase(t,action)){info("Kuviota ei voitu lisätä.");return;}
        changed();
        info("Raita "+pad(t+1)+"   /   Kuvio "+pad(m.id(t)+1)+"   /   "+String(m.linked(t))+" osassa");
    }
    void selectPhrase(int t,bool length){
        release();
        auto& m=grid();
        PopupMenu menu;
        if(length){
            menu.addItem(1,"Koko osa",true,m.source(t).loop==0);
            for(int n:{4,8,12,16,24,32,48,64,96,128})
                menu.addItem(n+1,String(n)+tr(" riviä"),true,m.source(t).loop==n);
        }else{
            browsePatterns(t);return;
        }
        int result=menu.showMenu(PopupMenu::Options().withTargetScreenArea(
            localAreaToGlobal(arranger?juce::Rectangle<int>{366,Bar::height+6,90,32}:juce::Rectangle<int>{layout().x[t],Bar::phrases,layout().width[t]*m.columns[t],22})));
        if(!result)return;
        if(length){
            m.cycle(t,result-1);changed();
            info(tr("Kierto koskee kaikkia tämän kuvion esiintymiä. Himmennetyt rivit toistavat alkua."));
        }
        grabKeyboardFocus();
    }
    void adjust(int which,int delta){
        auto& g=grid();g.volumeDigit=-1;
        if(which==0){g.remember();g.song.bpm=std::clamp(g.song.bpm+delta,30,300);changed();}
        if(which==1&&delta){g.length(g.song.length+delta);changed();}
        if(which==2)g.octave=std::clamp(g.octave+delta,0,7);
        if(which==3)g.step=std::clamp(g.step+delta,0,9);
        if(which>=2)dirty=true;
        repaint();
    }
    String instrumentName(int slot){
        if(slot==-2)return tr("Poistettu soitin");
        if(slot==-1)return tr("Oman raidan soitin");
        return pad(slot+1)+"   "+(session->plugins[slot]?session->plugins[slot]->getName():tr("Tyhjä"));
    }
    void applyInstrument(int target,int slot=-1){
        if(locked())return;
        auto& m=grid();
        auto& c=m.song.data[m.cursor.x][m.cursor.y%m.loopLength(active())];
        if(!m.anchor&&c.note<0){info(tr("Valitse ensin nuotti."));return;}
        release();m.assignInstrument(target,slot);changed();
        info(tr("Soitin vaihdettu. Ctrl+Z kumoaa."));
    }
    void instrumentMenu(){
        if(locked())return;
        auto& m=grid();
        auto& c=m.song.data[m.cursor.x][m.cursor.y%m.loopLength(active())];
        if(!m.anchor&&c.note<0){info(tr("Valitse ensin nuotti tai alue. Ctrl+I lataa soittimen."));return;}
        PopupMenu options;
        auto fill=[&](PopupMenu& menu,int index,int target){
            int base=(index+1)*64;
            menu.addItem(base+1,instrumentName(-1),true,target==-1);
            for(int t=0;t<m.count();++t)if(session->plugins[t])
                menu.addItem(base+t+2,instrumentName(t),true,target==t);
        };
        options.addSectionHeader(m.anchor?"Valinnan soitin":c.extra.empty()?"Nuotin soitin":"Koko sointu");
        fill(options,-1,c.instrument);
        if(!m.anchor&&!c.extra.empty()){
            options.addSeparator();
            for(int i=0;i<=int(c.extra.size());++i){
                auto& n=i?c.extra[i-1]:static_cast<Tone&>(c);
                PopupMenu sub;fill(sub,i,n.instrument);
                options.addSubMenu(noteName(n.note)+"    "+instrumentName(n.instrument),sub);
            }
        }
        auto l=layout();int x=m.cursor.x;
        int choice=options.showMenu(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(
            juce::Rectangle<int>{l.laneX(x),top+(m.cursor.y-first)*rh,l.width[active()],rh})));
        if(choice)applyInstrument(choice%64-2,choice/64-1);
        if(isShowing())grabKeyboardFocus();
    }
    void cycleInstrument(int d){
        if(locked())return;
        auto& m=grid();auto& c=m.song.data[m.cursor.x][m.cursor.y%m.loopLength(active())];
        int slot=std::max(-1,c.instrument);
        for(int i=0;i<=m.count();++i){
            slot=(slot+1+m.count()+1+d)%(m.count()+1)-1;
            if(slot<0||(slot!=active()&&session->plugins[slot])){applyInstrument(slot);return;}
        }
    }
    void enter(Cell c,int code,bool repeat=false){
        auto& g=grid();
        if(!repeat)playback.assign(c);
        int dest=c.instrument==-1?active():c.instrument;
        if(dest>=0&&dest<g.count())preview(dest,c,code);
        if(locked())return;
        g.put(c);changed();
        if(dest<0||dest>=g.count()||!session->plugins[dest])info(tr("Nuotti kirjoitettu. Lisää soitin raidan otsikosta tai Ctrl+I."));
    }
    void closeArranger(){
        playing=playingPart=-1;arranger.reset();reveal(grid().cursor.y);
        if(isShowing())grabKeyboardFocus();
    }
    void selectBlock(int part,int track,int row){
        int old=active();
        auto& m=grid();
        m.selectPart(part);m.move(track*voices,row);m.volume=false;
        blockStart.reset();route(old);session->sync();
        info("Osa "+pad(m.part+1)+"   /   Raita "+pad(track+1)+"   /   Kuvio "+pad(m.id(track)+1)
            +"   /   "+String(m.linked(track))+" osassa    "+tr("Vedä siirtääksesi. Ctrl+veto linkittää. Shift+napsautus valitsee."));
    }
    void arrangeAction(int code){
        auto& m=grid();
        int t=active();
        if(code==Arranger::openRollCommand){closeArranger();toggleRoll();return;}
        if(code==19){
            int a=m.offset(arranger->firstPart()),b=m.offset(arranger->lastPart())+m.order[arranger->lastPart()].length;
            release();session->start(a-m.offset(m.part),true,false,a-m.offset(m.part),b-a);return;
        }
        if(code==20){
            auto keys=arranger->marked;
            if(keys.empty()&&session->audio(t).empty())keys.push_back(arranger->current());
            if(keys.empty())return;
            m.commit();m.remember();bool muted=!m.placement(keys.front()).muted;
            for(auto key:keys)m.placement(key).muted=muted;
            changed();arranger->repaint();return;
        }
        if(code==21){browsePatterns(t);return;}
        if(code==22){dirty=true;arranger->repaint();if(mixer)mixer->repaint();return;}
        if(code==23){stop();return;}
        if(code==15||code==16||code==17){
            if(code==15){
                if(arranger->marked.size()<2){info(tr("Valitse vähintään kaksi kuviota Shift+napsautuksella."));return;}
                m.groupClips(arranger->marked);
            }else if(code==16)m.ungroup(arranger->current());
            arranger->clearSelection();changed();arranger->reveal();
            info(tr("Sovitus päivitetty. Ctrl+Z kumoaa."));
            return;
        }
        if(code==11){
            int row=arranger->audioRow;
            closeArranger();
            if(!session->audio(t).empty()){
                openWave(t);
                if(wave&&row>=0){
                    wave->cursor=m.song.seconds(row);
                    for(auto* w:session->audio(t))if(w->getPosition().time.contains(timeAt(wave->cursor)))wave->select(w);
                }
            }
            return;
        }
        if(code==10){
            PopupMenu menu;
            menu.addItem(1,tr("Lisää tyhjä osa"));menu.addItem(2,"Kopioi osa   Ctrl+D");menu.addItem(7,tr("Lisää linkitetty toisto"));
            menu.addItem(3,"Poista osa",m.order.size()>1);
            menu.addItem(4,tr("Siirrä vasemmalle"),m.part>0);
            menu.addItem(5,tr("Siirrä oikealle"),m.part+1<int(m.order.size()));
            menu.addItem(6,"Irrota kaikki kuviot");
            int choice=menu.showMenu(PopupMenu::Options().withTargetComponent(arranger.get()));
            if(!choice)return;
            if(choice==7){arrange(5);return;}
            code=choice==6?13:choice==5?14:choice-1;
        }
        if(code<=3||code==14){arrange(code==14?4:code);}
        else if(code==13){
            if(m.detachPart()){changed();info(tr("Osan linkitetyt kuviot irrotettu."));}
            else info(tr("Ei irrotettavia linkkejä tai kuvioraja täynnä."));
        }else if(!session->audio(t).empty()){
            info(tr("Avaa WAV-klippi kaksoisnapsauttamalla."));return;
        }else if(code==4||code==5)selectPhrase(t,code==5);
        else if(code==6)phrase(t,-2);
        else if(code==7){
            if(m.expandLoop(t)){changed();info(tr("Kierrot avattu omaan kuvioon. Voit muokata jokaista kierrosta erikseen."));}
            else info(tr("Valitse osaa lyhyempi kierto."));
        }else if(code==12){changed();info(tr("Kuvio linkitetty. Ctrl+Z kumoaa."));}
        arranger->reveal();
    }
    void toggleArranger(){
        if(arranger){closeArranger();return;}
        if(wave)closeWave();
        if(automation)toggleAutomation();
        if(piano)toggleRoll();
        release();grid().commit();
        arranger=std::make_unique<Arranger>(*session);
        arranger->select=[this](int p,int t,int row){run([&]{selectBlock(p,t,row);});};
        arranger->transpose=[this](int delta,bool whole){run([&]{transposeArrangement(delta,whole);});};
        arranger->command=[this](int code){run([&]{arrangeAction(code);});};
        addAndMakeVisible(*arranger);resized();repaint();
        if(isShowing())grabKeyboardFocus();
    }
    void transposeArrangement(int delta,bool whole){
        auto& m=grid();
        auto keys=arranger->marked;
        if(whole){
            keys.clear();
            for(int t=0;t<m.count();++t)if(session->audio(t).empty())keys.emplace_back(m.part,t);
        }else if(keys.empty()&&session->audio(active()).empty())keys.push_back(arranger->current());
        if(keys.empty()){info("Valitse MIDI-kuvio.");return;}
        if(m.shiftClips(keys,delta))changed();
        int value=m.placement(keys.front()).semitones;
        info(keys.size()==1?String("Transponointi: ")+(value>0?"+":"")+String(value)
            :String(int(keys.size()))+tr(" MIDI-kuviota   /   Ctrl+Z kumoaa"));
        arranger->repaint();
    }
    void arrangementKey(int key,bool ctrl,bool shift,bool alt){
        auto& m=grid();int t=active();
        if(key==KeyPress::escapeKey||key==KeyPress::F2Key){closeArranger();return;}
        if(key==KeyPress::F1Key){arranger->showGuide();return;}
        if(key==KeyPress::returnKey){arrangeAction(11);return;}
        if(key==KeyPress::homeKey){selectBlock(0,t,0);arranger->reveal();return;}
        if(key==KeyPress::endKey){selectBlock(int(m.order.size())-1,t,0);arranger->reveal();return;}
        if(alt&&!ctrl&&(key=='Q'||key=='A'||key=='0')){
            transposeArrangement(key=='0'?0:(key=='Q'?1:-1)*(shift?12:1),false);return;
        }
        if(key=='M'&&!ctrl&&!alt){arrangeAction(20);return;}
        if(key=='G'&&!ctrl){arrangeAction(shift?16:15);return;}
        if(shift&&!ctrl&&!alt&&(key==KeyPress::leftKey||key==KeyPress::rightKey)&&session->audio(t).empty()){
            m.slide(arranger->current(),key==KeyPress::leftKey?-1:1);arrangeAction(17);return;
        }
        if(key==KeyPress::F3Key){arrangeAction(Arranger::openRollCommand);return;}
        if(key==KeyPress::F4Key){closeArranger();toggleAutomation();return;}
        if(key==KeyPress::F9Key){closeArranger();openWave(t);return;}
        if(key==KeyPress::F5Key){start(0,false,true);return;}
        if(key==KeyPress::F6Key){if(ctrl)start(m.cursor.y,true);else arrangeAction(19);return;}
        if(key==KeyPress::F7Key){start(m.cursor.y,false);return;}
        if(key==KeyPress::F8Key){stop();return;}
        if(ctrl&&key=='M'){showMixer();return;}
        if(ctrl&&key=='S'){save(shift);return;}
        if(ctrl&&(key=='Z'||key=='Y')){arranger->clearSelection();m.undo(key=='Y'||shift);route(t);changed();}
        else if(ctrl&&key=='D')arrangeAction(shift?6:1);
        else if(ctrl&&key==KeyPress::insertKey)arrangeAction(0);
        else if(ctrl&&key==KeyPress::deleteKey)arrangeAction(2);
        else if(alt&&key=='N'&&session->audio(t).empty())phrase(t,-1);
        else if(key==KeyPress::upKey||key==KeyPress::downKey)
            selectBlock(m.part,std::clamp(t+(key==KeyPress::upKey?-1:1),0,m.count()-1),m.cursor.y);
        else if(key==KeyPress::leftKey||key==KeyPress::rightKey||key==KeyPress::pageUpKey||key==KeyPress::pageDownKey){
            int d=(key==KeyPress::leftKey||key==KeyPress::pageUpKey)?-1:1;
            if(alt&&session->audio(t).empty()){
                phrase(t,m.adjacentPhrase(t,d));
            }else if(ctrl&&shift){arrange(d<0?3:4);}
            else selectBlock(m.part+d,t,0);
        }
        arranger->audioRow=-1;arranger->reveal();
    }
    void commandSearch(){CommandPalette::show(*this);}
    void handle(const KeyPress& k){
        auto& g=grid();
        const int before=active(), x=g.cursor.x,y=g.cursor.y;
        auto mods=k.getModifiers();
        bool ctrl=mods.isCtrlDown(),shift=mods.isShiftDown(),alt=mods.isAltDown();
        int code=k.getKeyCode();
        int ch=int(k.getTextCharacter());
        if(code==KeyPress::F11Key&&!shift&&!alt&&!ctrl){
            auto& desktop=Desktop::getInstance();
            auto* topLevel=getTopLevelComponent();
            if(topLevel->isOnDesktop())
                desktop.setKioskModeComponent(desktop.getKioskModeComponent()==topLevel?nullptr:topLevel);
            return;
        }
        if(help){help=false;repaint();if(code!=KeyPress::F8Key&&code!=KeyPress::spaceKey)return;}
        if(code==KeyPress::spaceKey&&!ctrl&&!alt&&!shift){space();return;}
        if(recording){
            if(code==KeyPress::escapeKey)finishRecording(true);
            else if(code==KeyPress::F8Key||(ctrl&&code=='R'))finishRecording();
            return;
        }
        if(capture){
            if(code==KeyPress::escapeKey)endAudio(true);
            else if(code==KeyPress::F8Key||(ctrl&&code=='R'))endAudio();
            return;
        }
        if(ctrl&&!alt&&code=='I'&&(arranger||currentView()==Bar::tracker)){browse(before,shift);return;}
        if(ctrl&&!shift&&!alt&&code=='B'&&(arranger||currentView()==Bar::tracker)){browsePatterns(active());return;}
        if(ctrl&&!shift&&!alt&&code=='K'){commandSearch();return;}
        // On Finnish Windows JUCE may map keypad '/' (scan 0x35) to the
        // main keyboard '-' key code. Prefer the typed slash before navigation.
        if(!ctrl&&!alt&&currentView()==Bar::tracker&&
           (ch=='/'||code=='/'||code==KeyPress::numberPadDivide||(shift&&code=='7'&&(ch==0||ch=='7')))){
            adjust(2,-1);return;
        }
        if(!ctrl&&!alt&&(arranger||currentView()==Bar::tracker)){
            const bool next=code==KeyPress::numberPadAdd||ch=='+'||code=='+';
            const bool prev=code==KeyPress::numberPadSubtract||ch=='-'||code=='-';
            if(next||prev){
                int target=g.part+(next?1:-1);
                if(target<0)info(tr("Ensimmäinen osa"));
                else if(target>=int(g.order.size()))
                    info(tr("Viimeinen osa. Ctrl+Insert lisää tyhjän, Ctrl+D kopion."));
                else{
                    if(arranger){arranger->clearSelection();arranger->audioRow=-1;}
                    switchPart(target);
                    if(arranger)arranger->reveal();
                }
                return;
            }
        }
        if(ctrl&&code=='J'){showRack();return;}
        if(ctrl&&code=='F'){workspaceAction(Bar::follow);return;}
        if(ctrl&&code=='E'){toggleWrite();return;}
        if(ctrl&&code=='G'){toggleArranger();return;}
        if(code==KeyPress::F3Key&&wave){navigate(Bar::roll);return;}
        if(arranger){arrangementKey(code,ctrl,shift,alt);return;}
        if(code==KeyPress::F9Key){if(wave)closeWave();else openWave(active());return;}
        if(wave){
            if(code==KeyPress::escapeKey||code==KeyPress::F2Key){closeWave();return;}
            if(code==KeyPress::F4Key){closeWave();toggleAutomation();return;}
            if(ctrl&&(code=='Z'||code=='Y')){wave->history(code=='Y'||shift);return;}
            if(ctrl&&code=='R'){startAudio();return;}
            if(ctrl&&code=='M'){showMixer();return;}
            if(ctrl&&code=='S'){save(shift);return;}
            if(code==KeyPress::F8Key){stop();return;}
            if(code==KeyPress::F5Key||code==KeyPress::F6Key){
                session->setLoop();start(0,code==KeyPress::F6Key,code==KeyPress::F5Key);
            }
            return;
        }
        if(ctrl&&code=='R'){beginRecording();return;}
        if(code==KeyPress::F4Key){toggleAutomation();return;}
        if(k.isKeyCode(KeyPress::F3Key)){if(!piano)toggleRoll();return;}
        if(automation){
            if(code==KeyPress::F2Key||code==KeyPress::escapeKey){toggleAutomation();return;}
            if(ctrl&&(code=='Z'||code=='Y')){automation->undo(shift||code=='Y');return;}
            if(ctrl&&code=='S'){save(shift);return;}
            if(ctrl&&code=='M'){showMixer();return;}
            if(code==KeyPress::deleteKey){automation->remove(automation->selected);return;}
            if(code==KeyPress::pageUpKey||code==KeyPress::pageDownKey){
                automation->part(code==KeyPress::pageUpKey?-1:1);return;
            }
            if(code!=KeyPress::F5Key&&code!=KeyPress::F6Key&&code!=KeyPress::F7Key&&code!=KeyPress::F8Key)return;
        }
        if(piano){
            if(code==KeyPress::F2Key||code==KeyPress::escapeKey){toggleRoll();return;}
            if(ctrl&&code=='Z'&&!shift){piano->view.undo();return;}
            if(ctrl&&(code=='Y'||(code=='Z'&&shift))){piano->view.redo();return;}
            if(ctrl&&code=='S'){save(shift);return;}
            if(ctrl&&code=='M'){showMixer();return;}
            if(code==KeyPress::deleteKey){piano->view.eraseSelected();return;}
            if(code!=KeyPress::F5Key&&code!=KeyPress::F6Key&&code!=KeyPress::F7Key&&code!=KeyPress::F8Key)return;
        }
        if(ctrl&&code=='L'){showOrder=!showOrder;lastOrder=-1;repaint();return;}
        if(ctrl&&code==KeyPress::returnKey){orderMenu();return;}
        if(ctrl&&code=='P'){editTitle(shift);return;}
        if(code==KeyPress::F10Key&&ctrl&&!shift&&!alt){toggleMute(before);return;}
        if(code==KeyPress::F10Key&&shift&&!ctrl&&!alt){toggleSolo(before);return;}
        if(k.isKeyCode(KeyPress::F1Key)){help=true;repaint();return;}
        if(k.isKeyCode(KeyPress::F8Key)){stop();return;}
        if(k.isKeyCode(KeyPress::F5Key)){start(0,false,true);return;}
        if(k.isKeyCode(KeyPress::F6Key)){start(ctrl?y:0,true);return;}
        if(k.isKeyCode(KeyPress::F7Key)){
            if(ctrl)setMarker(y);
            else start(g.mark>=0?g.mark:y,false);
            return;
        }
        auto finish=[&]{route(before);reveal(g.cursor.y);};
        auto edit=[&]{changed();finish();};
        if(k.isKeyCode(KeyPress::escapeKey)){blockStart.reset();g.clearBlock();g.volumeDigit=-1;finish();return;}
        if(k.isKeyCode(KeyPress::F2Key)){finish();return;}
        if(k.isKeyCode(KeyPress::tabKey)){
            g.volume=false;
            g.move(((before+(shift||ctrl?g.count()-1:1))%g.count())*voices,y);finish();return;
        }
        if(shift&&!ctrl&&(code==KeyPress::deleteKey||code==KeyPress::numberPadDelete))return;
        if(locked()&&((ctrl&&(code=='X'||code=='V'||code=='Z'||code=='Y'))
            ||(alt&&(code=='Z'||code=='O'||code=='M'))
            ||code==KeyPress::backspaceKey||code==KeyPress::insertKey||code==KeyPress::deleteKey||code=='.'||ch=='.'
            ||code==KeyPress::numberPadDecimalPoint||code==KeyPress::numberPadDelete)){
            info(tr("Muokkaus toiston aikana on pois. Ctrl+E ottaa sen käyttöön."));return;
        }
        if(ctrl){
            if(code==KeyPress::pageUpKey||code==KeyPress::pageDownKey){
                int dir=code==KeyPress::pageUpKey?-1:1;
                if(shift)arrange(dir<0?3:4);else switchPart(g.part+dir);
                return;
            }
            if(code==KeyPress::insertKey){arrange(0);return;}
            if(code==KeyPress::deleteKey){arrange(2);return;}
            if(code=='D'){if(shift)phrase(before,-2);else arrange(1);return;}
            if(code=='S'){save(shift);return;}
            if(code=='O'){open(false);return;}
            if(code=='N'){open(true);return;}
            if(code=='M'){showMixer();return;}
            if(code=='T'){trackMenu();return;}
            if(code=='A'){g.selectAll();finish();return;}
            if(code=='C'){g.copy();info("Kopioitu");return;}
            if(code=='X'){g.copy(true);edit();info("Leikattu");return;}
            if(code=='V'){g.paste(shift);edit();return;}
            if(code=='Z'||code=='Y'||code==KeyPress::backspaceKey){bool redo=code=='Y'||shift;
                if((redo?g.future:g.past).empty()){info("Historia on tyhjä");return;}
                g.undo(redo);edit();info(redo?"Tehty uudelleen":"Kumottu");return;}
        }
        if(alt){
            if(code=='R'){if(g.last.note!=empty){enter(g.last,code,true);if(!locked())finish();}return;}
            if(code=='I'){instrumentMenu();return;}
            if(code==KeyPress::upKey||code==KeyPress::downKey){cycleInstrument(code==KeyPress::upKey?-1:1);return;}
            if(code=='N'){phrase(before,-1);return;}
            if(code==KeyPress::leftKey||code==KeyPress::rightKey){
                phrase(before,g.adjacentPhrase(before,code==KeyPress::leftKey?-1:1));
                return;
            }
            if(code>='0'&&code<='9'){g.step=code-'0';dirty=true;repaint();return;}
            switch(code){
                case 'B':blockStart=g.cursor;g.startBlock(g.cursor);info(tr("Valinnan alku merkitty. Siirry loppuun ja paina Alt+E."));break;
                case 'E':g.startBlock(blockStart.value_or(Point{0,0}));g.anchor->y=std::min(g.anchor->y,g.song.length-1);break;
                case 'L':g.selectColumn();break;
                case 'D':g.chunk();break;
                case 'U':blockStart.reset();g.clearBlock();break;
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
            int next=std::clamp(g.adjacent(x,d),0,g.lastColumn());
            if(shift||ctrl){g.move(next,y,shift);g.volume=false;}
            else if(g.volume==(d>0)){if(next!=x){g.move(next,y);g.volume=d<0;}}
            else{g.volume=d>0;g.move(x,y);}
        }else if(code==KeyPress::homeKey||code==KeyPress::endKey){
            g.move(ctrl?(code==KeyPress::homeKey?0:g.lastColumn()):x,code==KeyPress::homeKey?0:g.song.length-1,shift);
        }else if(code==KeyPress::pageUpKey||code==KeyPress::pageDownKey){
            g.move(x,y+(code==KeyPress::pageUpKey?-1:1)*g.order[g.part].meter.bar(),shift);
        }else if(code>=KeyPress::F9Key&&code<=KeyPress::F12Key){
            g.move(x,(code-KeyPress::F9Key)*g.song.length/4,shift);
        }else if(code==KeyPress::insertKey||code==KeyPress::deleteKey){
            if(g.anchor&&code==KeyPress::deleteKey&&g.box().contains(g.cursor))g.erase();
            else g.shift(code==KeyPress::insertKey,shift);
            edit();return;
        }else if(code==KeyPress::returnKey){panel(before);return;}
        else if(ctrl)return;
        else if(ch=='.'||code=='.'||code==KeyPress::numberPadDecimalPoint||code==KeyPress::numberPadDelete){
            g.eraseField();edit();return;
        }else if(ch=='*'||code=='*'||code==KeyPress::numberPadMultiply){adjust(2,1);return;}
        else if(code==KeyPress::backspaceKey){
            if(g.erasePreviousField())edit();else finish();
            return;
        }
        else if(g.volume&&!locked()){
            if(code>='0'&&code<='9'){g.digit(code-'0');edit();}
            else if(code>=KeyPress::numberPad0&&code<=KeyPress::numberPad9){g.digit(code-KeyPress::numberPad0);edit();}
            return;
        }else if(code=='1'||ch=='<'||ch==167||ch==96){
            enter({code=='1'?cut:off},code);finish();return;
        }else{
            int note=code<128?g.pitch(char(code)):empty;
            if(note<0||code==previewKey)return;
            enter({note},code);if(locked())return;
        }
        finish();
    }
    bool keyPressed(const KeyPress& k)override{run([&]{handle(k);});return true;}
    int rowAt(int y){return std::clamp(first+(y-top)/rh,0,grid().song.length-1);}
    bool isInterestedInFileDrag(const StringArray& f)override{return !capture&&!recording&&!piano&&!automation&&f.size()==1&&
        (f[0].endsWithIgnoreCase(".wav")||(!wave&&!arranger&&f[0].endsWithIgnoreCase(".vst3")));}
    void filesDropped(const StringArray& f,int x,int y)override{
        if(!isInterestedInFileDrag(f)||(showOrder&&currentView()==Bar::tracker&&x>=getWidth()-rail))return;
        if(f[0].endsWithIgnoreCase(".wav")){
            run([&]{
                if(arranger){
                    int local=y-Bar::height-Arranger::top,i=arranger->first+local/Arranger::height;
                    if(local<0||i>=grid().count()||local/Arranger::height>=arranger->rows())return;
                    check(!session->plugins[i],"Valitse WAV-tiedostolle raita ilman soitinta.");
                    stop();addWave(session->track(i),File(f[0]),grid().song.seconds(std::max(0,arranger->rowAt(x))));
                    dirty=true;info("WAV   /   "+File(f[0]).getFileName());return;
                }
                if(!wave){
                    int i=y>=Bar::tracks&&x>=left?laneAt(x)/voices:active();
                    openWave(i);
                    if(wave&&y>=top&&y<getHeight()-Bar::footer)
                        wave->cursor=grid().song.seconds(grid().offset(grid().part)+rowAt(y));
                }
                if(wave)wave->add(File(f[0]));
            });return;
        }
        run([&]{loadSynth(y>=Bar::tracks?laneAt(x)/voices:active(),File(f[0]));});
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        if(arranger||wave||recording||piano||automation||help||w.deltaY==0)return;
        int d=w.deltaY>0?1:-1;
        if(showOrder&&e.x>=getWidth()-rail&&e.y>=Bar::tracks){orderOrigin-=d*3;repaint();return;}
        int item=Bar::hit(Bar(getWidth()).controls,e.x);
        if(e.y>=Bar::height&&e.y<Bar::tracks&&item>=0&&item<4)adjust(item,d);
        else{first=std::clamp(first-d*3,0,std::max(0,grid().song.length-visibleRows()));repaint();}
    }
    void mouseDrag(const MouseEvent& e)override{
        if((showOrder&&e.getMouseDownX()>=getWidth()-rail)||arranger||wave||recording||piano||automation||help||e.getMouseDownX()<left||e.getMouseDownY()<top||e.getMouseDownY()>=top+visibleRows()*rh)return;
        int before=active();
        grid().move(laneAt(e.x),rowAt(e.y),true);
        run([&]{route(before);});
        reveal(grid().cursor.y);
    }
    int currentView()const{
        return arranger?Bar::arrange:wave?Bar::audio:piano?Bar::roll:automation?Bar::automation:Bar::tracker;
    }
    void navigate(int target){
        if(target==currentView())return;
        if(arranger)closeArranger();
        if(wave)closeWave();
        if(piano)toggleRoll();
        if(automation)toggleAutomation();
        if(target==Bar::roll)toggleRoll();
        if(target==Bar::automation)toggleAutomation();
        if(target==Bar::arrange)toggleArranger();
        if(target==Bar::audio)openWave(active());
        repaint();
    }
    void workspaceAction(int action){
        switch(action){
            case Bar::file:{
                PopupMenu menu;
                menu.addItem(6,"Komentohaku   Ctrl+K");menu.addSeparator();
                menu.addItem(1,"Uusi");menu.addItem(2,tr("Avaa…"));
                menu.addItem(7,tr("Avaa palautuskopio…"));
                menu.addItem(3,tr("Tallenna nimellä…"));menu.addItem(4,"Vie WAV");
                menu.addSeparator();menu.addItem(5,tr("Näppäinohje   F1"));
                int k=menu.showMenu(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(
                    juce::Rectangle<int>{78,4,70,34})));
                if(k==1||k==2)open(k==1);
                if(k==7)open(false,true);
                if(k==3)save(true);
                if(k==4)render();
                if(k==6)commandSearch();
                if(k==5){navigate(Bar::tracker);help=true;repaint();}
                break;
            }
            case Bar::save:save(false);break;
            case Bar::song:if(wave)session->setLoop();start(0,false,true);break;
            case Bar::loop:if(arranger){arrangeAction(19);break;}if(wave)session->setLoop();start(0,true);break;
            case Bar::stop:stop();break;
            case Bar::mixer:showMixer();break;
            case Bar::device:settings();break;
            case Bar::spaceMode:chooseMode();break;
            case Bar::follow:follow=!follow;repaint();break;
            case Bar::write:toggleWrite();break;
            case Bar::rack:showRack();break;
            default:if(action>=Bar::tracker&&action<=Bar::audio)navigate(action);
        }
    }
    void applyMeter(const Meter& next,bool all){
        auto& m=grid();
        const int n=int(m.order.size());
        if(!m.setMeter(all?0:m.part,all?n-1:m.part,next))return;
        changed();
        if(piano)piano->repaint();
        if(arranger)arranger->repaint();
        repaint();
        auto text="Tahtilaji "+tr(next.name().c_str());
        const int bar=next.bar(),over=m.song.length%bar;
        if(over){
            const int down=m.song.length-over,up=down+bar;
            text+=tr("   /   Viimeinen tahti jää vajaaksi. Tasan menisi ")
                +(down?String(down):String())+(down&&up<=capacity?" tai ":"")+(up<=capacity?String(up):String())+tr(" riviä.");
        }
        info(text);
    }
    void meterMenu(){
        if(locked())return;
        release();
        auto& m=grid();
        const auto now=m.order[m.part].meter;
        const auto& presets=Meter::presets();
        constexpr int everywhere=100,custom=90;
        PopupMenu all;
        PopupMenu menu;
        bool known=false;
        for(int i=0;i<int(presets.size());++i){
            auto name=tr(presets[i].name);
            auto detail=name+"      "+tr(Meter{presets[i].rows}.rows().c_str());
            const bool here=presets[i].rows==now.beats();known|=here;
            menu.addItem(1+i,detail,true,here);
            all.addItem(everywhere+1+i,detail);
        }
        all.addItem(everywhere+custom,tr("Oma jako…"));
        menu.addItem(custom,known?tr("Oma jako…"):tr("Oma jako…      ")+tr(now.rows().c_str()),true,!known);
        menu.addSeparator();
        menu.addSubMenu("Kaikkiin osiin",all,m.order.size()>1);
        const auto slot=Bar(getWidth()).controls[1];
        int n=menu.showMenu(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(
            juce::Rectangle<int>{slot.x,Bar::height,slot.w,30})));
        if(!n)return;
        const bool toAll=n>everywhere;
        if(toAll)n-=everywhere;
        if(n==custom)customMeter(now,toAll);
        else if(auto next=Meter::make(presets[n-1].rows))applyMeter(*next,toAll);
        grabKeyboardFocus();
    }
    void customMeter(const Meter& now,bool all){
        AlertWindow box("Tahtilaji",tr("Iskujen pituudet riveinä, esimerkiksi 4+4+6. Kahdeksasosa on 2 riviä, neljäsosa 4."),MessageBoxIconType::NoIcon);
        box.addTextEditor("rows",tr(now.rows().c_str()));
        box.addButton("OK",1,KeyPress(KeyPress::returnKey));
        box.addButton("Peru",0,KeyPress(KeyPress::escapeKey));
        if(!box.runModalLoop())return;
        if(auto next=Meter::parse(box.getTextEditorContents("rows").toStdString()))applyMeter(*next,all);
        else info(tr("Kirjoita iskut muodossa 6+6+4+4+4. Tahti on enintään 128 riviä."));
    }
    void partMenu(){
        PopupMenu menu;
        menu.addItem(7,"Osalista   Ctrl+L",true,showOrder);
        menu.addItem(8,tr("Toista aiempi osa…   Ctrl+Enter"));
        menu.addItem(9,tr("Nimi ja väri   Ctrl+P"));
        menu.addItem(10,"Tahtilaji   "+tr(grid().order[grid().part].meter.name().c_str())+tr("…"),!locked());
        menu.addSeparator();
        menu.addItem(1,tr("Lisää tyhjä osa"));menu.addItem(2,"Kopioi osa   Ctrl+D");menu.addItem(6,tr("Lisää linkitetty toisto"));
        menu.addItem(3,"Poista osa",grid().order.size()>1);
        menu.addItem(4,tr("Siirrä vasemmalle"),grid().part>0);
        menu.addItem(5,tr("Siirrä oikealle"),grid().part+1<int(grid().order.size()));
        menu.addSeparator();
        for(int i=0;i<int(grid().order.size());++i)
            menu.addItem(100+i,"Osa "+pad(i+1)+"    /    "+String(grid().order[i].length)+tr(" riviä"),true,i==grid().part);
        int n=menu.showMenu(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(
            juce::Rectangle<int>{Bar(getWidth()).controls[8].x,Bar::height,100,30})));
        if(n>=100)switchPart(n-100);
        else if(n==7){showOrder=!showOrder;lastOrder=-1;repaint();}
        else if(n==8)orderMenu();
        else if(n==9)editTitle(false);
        else if(n==10)meterMenu();
        else if(n)arrange(n-1);
    }
    void controlAction(int x,bool shift){
        Bar bar(getWidth());
        int i=Bar::hit(bar.controls,x);
        if(i<0)return;
        if(i<4){
            auto item=bar.controls[i];
            int pos=x-item.x;
            const int direction=pos<22?-1:1;
            const auto& m=grid();
            if(pos<22||pos>=item.w-22)adjust(i,i==1&&shift
                ?m.order[m.part].meter.stepLength(m.song.length,direction,capacity)-m.song.length:direction*(shift?4:1));
            else if(i==1)meterMenu();
        }else if(i==4)trackMenu();
        else if(i==5)midiMenu();
        else if(i==6)beginRecording();
        else if(i==8)partMenu();
        else if(i==10)arrange(1);
        else{
            int n=grid().part+(i==7?-1:1);
            if(n>=0&&n<int(grid().order.size()))switchPart(n);
        }
    }
    void mouseDown(const MouseEvent& e)override{
        grabKeyboardFocus();
        if(help){help=false;repaint();return;}
        run([&]{
            if(recording||capture){
                if(e.y>=5&&e.y<37&&((e.x>=88&&e.x<248)||(e.x>=256&&e.x<371))){
                    if(recording)finishRecording(e.x>=256);else endAudio(e.x>=256);
                }
                return;
            }
            if(e.y<Bar::height){
                if(e.x<78&&currentView()==Bar::tracker){help=true;repaint();}
                else if(e.y>=5&&e.y<37)workspaceAction(Bar::hit(Bar(getWidth()).buttons,e.x));
                return;
            }
            if(currentView()!=Bar::tracker)return;
            if(e.y>=getHeight()-Bar::footer&&e.x>=getWidth()-202){
                handle(KeyPress(e.x>=getWidth()-105?'Y':'Z',ModifierKeys(ModifierKeys::ctrlModifier),0));return;
            }
            if(e.y<Bar::tracks){controlAction(e.x,e.mods.isShiftDown());return;}
            if(showOrder&&e.x>=getWidth()-rail&&e.y<getHeight()-Bar::footer){
                orderClick(e.x-getWidth()+rail,e.y-Bar::tracks,e.mods.isCtrlDown(),e.mods.isPopupMenu());return;
            }
            if(e.y>=top+visibleRows()*rh)return;
            if(e.x<left){
                if(e.mods.isLeftButtonDown())if(auto control=badgeAt(e.x,e.y))clearTrackSwitches(*control);
                if(e.y>=top)setMarker(e.mods.isPopupMenu()?-1:rowAt(e.y));
                return;
            }
            auto l=layout();int x=laneAt(e.x),i=x/voices,old=active();
            if(e.y<Bar::phrases){
                if(trackSwitchClick(i,e.x,l.x[i+1]))return;
                grid().move(x,grid().cursor.y);route(old);repaint();
                if(!session->audio(i).empty())openWave(i);
                else if(e.x>=l.x[i+1]-36)columnMenu(i);
                else if(e.mods.isRightButtonDown()&&session->plugins[i]){
                    PopupMenu menu;
                    menu.addItem(1,"Avaa soitin");menu.addItem(2,tr("Vaihda soitin…"));
                    int k=menu.showMenu(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(
                        juce::Rectangle<int>{l.x[i],Bar::tracks,l.x[i+1]-l.x[i],26})));
                    if(k==1)panel(i);else if(k==2)browse(i);
                }else panel(i);
            }else if(e.y<Bar::headings){
                grid().move(x,grid().cursor.y);route(old);repaint();
                selectPhrase(i,e.x>=(l.x[i]+l.x[i+1])/2);
            }else if(e.y>=top){
                int rel=e.x-l.laneX(x),width=l.width[i];
                bool choose=e.mods.isPopupMenu()||(rel>=width/2&&rel<width*3/4);
                if(!choose||!grid().anchor||!grid().box().contains({x,rowAt(e.y)})){
                    if(choose)grid().clearBlock();
                    grid().volume=rel>=width*3/4;
                    grid().move(x,rowAt(e.y),e.mods.isShiftDown());route(old);repaint();
                }
                if(choose)instrumentMenu();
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
        Bar bar(getWidth());
        rect(0,0,getWidth(),Bar::height,Colour(0xff10191f));
        g.setFont(FontOptions(19,Font::bold));label(0,2,78,22,"LOIMI",paper);
        g.setFont(13.f);label(0,22,78,17,dirty?"0.16.0 *":"0.16.0",dirty?amber:muted);
        if(capture||recording){
            g.setFont(FontOptions(15,Font::bold));
            rect(88,5,160,32,mint);label(88,5,160,32,"F8  Lopeta otto",ink);
            rect(256,5,115,32,Colour(0xff30434d));label(256,5,115,32,"Esc  Peru",paper);
            if(capture){
                label(388,4,510,34,"REC    /    "+wave->controls[2].getButtonText(),Colour(0xffff8580));return;
            }
            auto& rec=*recording;
            bool practice=rec.progress<0;
            auto colour=practice?amber:Colour(0xffff8580);
            label(385,4,520,34,String(practice?"HARJOITUS":"REC")+"    Raita "+pad(rec.track+1)
                  +"    "+String(rec.take.started)+" nuottia    "+String(((practice?-rec.progress:rec.take.length-rec.progress)+rowTicks-1)/rowTicks)+tr(" riviä"),colour);
            rect(10,51,getWidth()-20,14,Colour(0xff30434d));
            rect(10,51,int(double(getWidth()-20)*(rec.progress+(practice?rec.take.length:0))/rec.take.length),14,colour);
        }else{
            const char* names[]={"Projekti","Tallenna","F5 Alku","F6 Osa","F8 Seis","Tracker","Rulla","Sovitus","Automaatio","Audio","Mikseri","Laite"};
            const char* wide[]={"Projekti","Tallenna","F5 Alusta","F6 Soita","F8 Seis","F2 Tracker","F3 Rulla","Sovitus","Automaatio","F9 Audio","Mikseri","Laite"};
            const char* compact[]={"Projekti","Tallenna","F5","F6","F8","Tracker","Rulla","Sovitus","Autom.","Audio","Mix","Laite"};
            const char* modes[]={"Space: F6","Space: silm.","Space: merk.","Space: F5"};
            g.setFont(FontOptions(getWidth()<1120?12.f:14.f,Font::bold));
            for(int i=0;i<Bar::count;++i){
                auto [x,w]=bar.buttons[i];
                if(i==Bar::follow||i==Bar::write){
                    const bool scroll=i==Bar::follow;
                    const bool on=scroll?follow:playback.writeDuringPlay;
                    const auto accent=scroll?mint:amber;
                    g.setColour(Colour(!on?0xff23333c:scroll?0xff31584e:0xff55452e));
                    g.fillRoundedRectangle(float(x),5.f,float(w),32.f,4.f);
                    Graphics::ScopedSaveState saveState(g);
                    g.setFont(FontOptions(12.f,Font::bold));
                    g.setColour(on?accent:paper);g.drawFittedText(String(scroll?"Seuraa":"Edit")+(on?" ON":" OFF"),x+1,5,w-2,17,Justification::centred,1);
                    g.setFont(11.f);
                    label(x,21,w,15,scroll?"Ctrl+F":"Ctrl+E",on?accent:muted);
                    continue;
                }
                bool selected=i==currentView();
                Colour bg=selected?Colour(0xff31584e):i==Bar::loop?mint:i==Bar::song?Colour(0xff23443f):Colour(0xff23333c);
                g.setColour(bg);g.fillRoundedRectangle(float(x),5.f,float(w),32.f,4.f);
                if(selected)rect(x+4,35,w-8,2,mint);
                if(i==Bar::spaceMode)label(x,5,w,32,tr(modes[playback.mode])+tr(" ▾"),paper);
                else if(i==Bar::rack)label(x,5,w,32,playback.input<0?String("Soittimet"):"INS "+pad(playback.input+1),mint);
                else label(x,5,w,32,getWidth()>=1270?wide[i]:getWidth()>=1120?names[i]:compact[i],
                           i==Bar::loop?ink:selected||i==Bar::song?mint:paper);
            }
            auto last=bar.buttons.back();
            int right=last.x+last.w+12;
            if(getWidth()-right>90)
                label(right,4,getWidth()-right-12,34,"Raita "+pad(active()+1)+"    /    Kuvio "+pad(m.id(active())+1),muted);
            if(currentView()!=Bar::tracker)return;
            rect(0,Bar::height,getWidth(),32,Colour(0xff1a282f));
            String controls[]={"BPM "+String(m.song.bpm),"Rivit "+String(m.song.length),
                "Okt "+String(m.octave),"Askel "+String(m.step),"Raidat +","MIDI","REC","-",
                "Osa "+pad(m.part+1)+" / "+pad(int(m.order.size())),"+","Kopioi"};
            for(int i=0;i<11;++i){
                auto [x,w]=bar.controls[i];
                int y=Bar::height+2;
                rect(x,y,w,27,Colour(i==6?0xff813d48:0xff253640));
                if(i<4){
                    label(x,y,22,27,"-",mint);label(x+w-22,y,22,27,"+",mint);
                }
                bool disabled=(i==7&&m.part==0)||(i==9&&m.part+1==int(m.order.size()));
                label(x,y,w,27,controls[i],disabled?muted:i==8||i==4?mint:paper);
            }
        }
        auto l=layout();
        int startTrack=l.begin,endTrack=l.end;
        g.setFont(FontOptions(14,Font::bold));
        int muteCount=0,soloCount=0;
        for(int i=0;i<m.count();++i){
            auto& track=session->track(i);
            muteCount+=track.isMuted(false)?1:0;
            soloCount+=track.isSolo(false)?1:0;
        }
        if(!muteCount&&!soloCount)label(0,Bar::tracks,left,26,"RAITA",muted);
        else{
            // Always visible, even when the affected track is on another page.
            auto badge=[&](TrackSwitch control,int count,const char* symbol,Colour light){
                if(!count)return;
                auto bounds=badgeBounds(control);
                int x=bounds.getX();
                g.setColour(hoveredBadge==control?Colours::white:light.darker(.45f));
                g.fillRoundedRectangle(bounds.expanded(0,1).toFloat(),4.f);
                g.setColour(light);
                g.fillRoundedRectangle(bounds.toFloat(),3.f);
                rect(x+3,Bar::tracks+2,23,1,Colours::white.withAlpha(.65f));
                g.setFont(FontOptions(count>9?12.f:15.f,Font::bold));
                label(x,Bar::tracks+2,29,22,String(symbol)+String(count),ink);
            };
            badge(TrackSwitch::mute,muteCount,"M",muteLight);
            badge(TrackSwitch::solo,soloCount,"S",soloLight);
            g.setFont(FontOptions(14,Font::bold));
        }
        label(0,Bar::phrases,left,22,"OSA "+pad(m.part+1),mint);
        label(0,Bar::headings,left,18,"RIVI",muted);
        for(int i=startTrack;i<endTrack;++i){
            int x=l.x[i],w=l.x[i+1]-x,cw=w/2;
            auto accent=trackColour(m.labels[i],Colour::fromHSV(std::fmod(.43f+.119f*i,1.f),.48f,.91f,1.f));
            rect(x,Bar::tracks,w-4,26,i==active()?Colour(0xff30594f):Colour(0xff2c3b43));
            rect(x,Bar::tracks,3,26,accent);
            auto* p=session->plugins[i];
            auto audio=session->audio(i);
            const bool isMute=session->track(i).isMuted(false),isSolo=session->track(i).isSolo(false);
            if(isMute||isSolo){
                const int width=w-96;
                rect(x+4,Bar::tracks+23,width,3,isMute?muteLight:soloLight);
                if(isMute&&isSolo)rect(x+4+width/2,Bar::tracks+23,width-width/2,3,soloLight);
            }
            auto drawSwitch=[&](TrackSwitch control,bool on,Colour lit){
                int bx=switchX(x+w,control);
                if(on)rect(bx,Bar::tracks,26,26,Colours::white);
                rect(bx+1,Bar::tracks+1,24,24,on?lit:Colour(0xff19252b));
                g.setFont(FontOptions(on?21.f:14.f,Font::bold));
                label(bx,Bar::tracks,26,26,control==TrackSwitch::mute?"M":"S",on?Colours::black:muted);
            };
            drawSwitch(TrackSwitch::mute,isMute,muteLight);
            drawSwitch(TrackSwitch::solo,isSolo,soloLight);
            g.setFont(FontOptions(14,Font::bold));
            label(x+7,Bar::tracks,w-98,26,pad(i+1)+"   "+(!m.labels[i].name.empty()?tr(m.labels[i].name.c_str()):p?p->getName():audio.empty()?tr("+ VST3"):audio.front()->getName()),paper,Justification::centredLeft);
            label(x+w-36,Bar::tracks,32,26,audio.empty()?String(m.columns[i])+"+":String("WAV"),amber);
            rect(x,Bar::phrases,cw-2,22,Colour(0xff233940));
            rect(x+cw,Bar::phrases,cw-4,22,Colour(0xff233940));
            auto name=(cw<100?"K ":"Kuvio ")+pad(m.id(i)+1);
            if(m.linked(i)>1)name+=tr(" ×")+String(m.linked(i));
            label(x,Bar::phrases,cw-2,22,name,m.linked(i)>1?amber:paper);
            label(x+cw,Bar::phrases,cw-4,22,m.source(i).loop?"Kierto "+String(m.source(i).loop):String("Koko osa"),muted);
        }
        g.setFont(13.f);
        for(int i=startTrack*voices;i<endTrack*voices;i++){
            if(i%voices>=m.columns[i/voices])continue;
            int x=l.laneX(i),cw=l.width[i/voices];
            label(x,Bar::headings,cw/2,18,"NUOTTI",muted);label(x+cw/2,Bar::headings,cw/4,18,"INS",amber);label(x+cw*3/4,Bar::headings,cw/4,18,"VOL",muted);
        }
        auto mono=Font::getDefaultMonospacedFontName();
        g.setFont(FontOptions(mono,16.f,Font::bold));
        auto region=m.box();
        for(int y=first;y<std::min(first+visibleRows(),m.song.length);++y){
            int py=top+(y-first)*rh;
            const auto accent=m.order[m.part].meter.at(y);
            const bool majorRow=accent==Meter::Row::bar,beatRow=accent==Meter::Row::beat;
            auto shade=Colour(majorRow?0xff335153:beatRow?0xff1e2b32:0xff162127);
            if(y==m.cursor.y)shade=Colour(0xff3d505c);
            bool here=playingPart==m.part && y==playing;
            if(here)shade=Colour(0xff4a422f);
            rect(6,py,getWidth()-22,rh-1,shade);
            label(6,py,left-6,rh,pad(y,3),here?amber:majorRow?mint:beatRow?paper:muted);
            if(y==m.mark)rect(6,py,4,rh-1,mint);
            if(here)rect(12,py,4,rh-1,amber);
            for(int i=startTrack*voices;i<endTrack*voices;i++){
                if(i%voices>=m.columns[i/voices])continue;
                int x=l.laneX(i),cw=l.width[i/voices],nw=cw/2;
                int local=y%m.loopLength(i/voices);
                const auto& c=m.song.data[i][local];
                if(m.anchor&&region.contains({i,y}))rect(x,py,cw-2,rh-1,Colour(0xff395d80));
                bool cursor=m.cursor==Point{i,y};
                if(cursor)rect(x+(m.volume?cw*3/4:0),py,(m.volume?cw/4:nw)-2,rh-1,mint);
                auto shown=noteName(c.note);
                if(!c.extra.empty())shown+="+"+String(int(c.extra.size()));
                else if(c.delay)shown+="~";
                label(x,py,nw,rh,shown,cursor&&!m.volume?ink:c.note==empty?Colour(0xff657982):c.note<0?amber:mint);
                String ins=c.note<0?"..":c.instrument==-2?"!!":pad((c.instrument<0?i/voices:c.instrument)+1);
                if(std::any_of(c.extra.begin(),c.extra.end(),[&](auto& n){return n.instrument!=c.instrument;}))ins="**";
                label(x+nw,py,cw/4,rh,ins,c.instrument==-2?Colour(0xffff7777):c.instrument>=0||ins=="**"?amber:muted);
                String vol=c.note>=0?pad(c.volume):"..";
                if(cursor&&m.volume&&m.volumeDigit>=0)vol=String(m.volumeDigit)+"_";
                label(x+cw*3/4,py,cw/4-2,rh,vol,cursor&&m.volume?ink:c.note<0?Colour(0xff657982):paper);
                if(cursor){
                    g.setColour(paper);g.drawRect(x+(m.volume?cw*3/4:0),py,(m.volume?cw/4:nw)-2,rh-1,1);
                }
                if(y>=m.clipRows(m.part,i/voices)&&!cursor)rect(x,py,cw-1,rh-1,ink.withAlpha(.66f));
                else if(local!=y&&!cursor&&!m.anchor)rect(x,py,cw-1,rh-1,ink.withAlpha(.52f));
                int border=i%voices+1==m.columns[i/voices]?4:1;rect(x+cw-border,py,border,rh,ink);
            }
        }
        if(showOrder)paintOrder(g);
        int base=getHeight()-Bar::footer;
        rect(0,base,getWidth(),Bar::footer,Colour(0xff213037));
        g.setFont(15.f);
        auto title=project==File{}?String("Uusi kappale"):project.getFileName();
        int tw=std::min(250,getWidth()/5);
        label(12,base,tw-16,32,(dirty?"*  ":"")+title,paper,Justification::centredLeft);
        auto& current=m.song.data[m.cursor.x][m.cursor.y%m.loopLength(active())];
        const auto place=m.order[m.part].meter.place(m.cursor.y);
        String routeText=pad(active()+1)+" / "+pad(m.cursor.y,3)+"   "+String(place.bar+1)+"."+String(place.beat+1);
        if(current.note>=0){
            bool mixed=std::any_of(current.extra.begin(),current.extra.end(),[&](auto& n){return n.instrument!=current.instrument;});
            routeText+=tr("  →  ")+(mixed?tr("Useita soittimia"):instrumentName(current.instrument==-1?active():current.instrument));
        }
        int routeWidth=std::min(430,getWidth()/3);
        label(tw,base,routeWidth,32,routeText,current.instrument>=0?amber:mint,Justification::centredLeft);
        String detail=tr(m.anchor?"Ctrl+C / X  Kopioi / leikkaa      Alt+Q / A  Transponoi      Delete  Tyhjennä      Esc  Poista valinta"
            :m.volume?"00–64  Kaksi numeroa      Piste  Palauta 48      ←  Nuotti      F1  Ohje"
            :"Z–M, Q–P  Nuotit      1  Katkaisu      Piste  Tyhjennä      →  VOL      Ctrl+K  Komennot      F1  Ohje");
        if(showUntil>0)detail=message;
        else if(current.note>=0&&(current.gate||current.delay||!current.extra.empty()))
            detail=tr("Viive +")+String(current.delay)+"   /   Kesto "+(current.gate?String(current.gate):String("auto"))
                +tr("   /   Velocity ")+String(current.velocity())+tr("   /   Solussa ")+String(int(current.extra.size()+1));
        label(tw+routeWidth+10,base,getWidth()-tw-routeWidth-218,32,detail,showUntil>0?paper:muted,Justification::centredLeft);
        for(int i=0;i<2;++i){
            int x=getWidth()-202+i*97;
            bool enabled=!locked()&&!(i?m.future:m.past).empty();
            rect(x,base+3,94,26,Colour(enabled?0xff34564f:0xff25353c));
            g.setFont(13.f);
            label(x,base+3,94,26,String(i?"Uudelleen ":"Kumoa ")+String(int((i?m.future:m.past).size())),enabled?mint:muted);
        }
        if(!help&&hoveredBadge&&!recording&&!capture){
            const bool solo=*hoveredBadge==TrackSwitch::solo;
            if(solo?soloCount:muteCount){
                rect(3,Bar::phrases,246,28,solo?soloLight:muteLight);
                g.setFont(FontOptions(15,Font::bold));
                label(3,Bar::phrases,246,28,tr(solo?"Poista kaikki raitasoolot":"Poista kaikki raitamykistykset"),ink);
            }
        }
        if(help){
            rect(0,0,getWidth(),getHeight(),Colours::black.withAlpha(.65f));
            int x=getWidth()/2-394,y=getHeight()/2-266;
            rect(x,y,788,532,Colour(0xff213238));
            g.setFont(FontOptions(20,Font::bold));
            label(x+22,y+12,740,35,tr("Näppäimet     /     Palaa painamalla mitä tahansa näppäintä"),mint);
            const char* lines[]{
                "TOISTO    Space   Soita / seis      F5   Kappale      F6   Osa      Ctrl+F6   Kursorista",
                "F7   Merkistä      Ctrl+F7   Aseta merkki      F8   Pysäytä      Ctrl+R   MIDI-otto",
                "Ctrl+F Seuraa   Ctrl+E Muokkaa soidessa   Ctrl+F10 Mykistys (M)   Shift+F10 Soolo (S)",
                "OSAT    Ctrl+L   Osalista    − / +   Vaihda osaa    Ctrl+Enter   Toista osa    Ctrl+P   Nimi",
                "Ctrl+Insert   Tyhjä osa      Ctrl+D   Kopioi osa      Ctrl+Delete   Poista osa",
                "Ctrl+Shift+PgUp/PgDn   Siirrä osaa      Ctrl+G   Sovitus      Sovituksessa F1   Ohje",
                "KUVIO    Alt+← / →   Kopioi varastosta      Alt+N   Tyhjä      Ctrl+Shift+D   Irrota",
                "NUOTIT    Z S X D C V G B H N J M    /    Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P",
                "Tab / Shift+Tab   Vaihda raitaa      →   VOL 00–64      Alt+R   Toista merkintä",
                ".   Tyhjennä kenttä      1   Katkaisu      < tai §   Note off      / (Shift+7) ja *   Okt      Alt+0–9   Askel",
                "Insert / Delete   Solut alas / ylös      Shift+Insert   Alas kaikissa sarakkeissa",
                "BLOKKI    Shift+nuolet tai hiiriveto   Valitse      Alt+B / Alt+E   Merkitse alku / loppu",
                "Alt+L   Sarake / koko patterni      Alt+D   Isku      Alt+U tai Esc   Poista valinta",
                "Alt+Q / Alt+A   Nosta / laske puolisävel      Shift mukana   Oktaavi      Toimii toistossa",
                "Backspace   Tyhjennä ylempi kenttä ja siirry siihen      Delete blokissa   Tyhjennä blokki",
                "Ctrl+C / X / V   Kopioi / leikkaa / liitä      Ctrl+Shift+V   Täytä vain tyhjät",
                "TYÖKALUT    Ctrl+M   Mikseri      Mikserissä hiiri kanavalle ja E tai 1–9   Avaa efekti",
                "Ctrl+I   VST3   Shift mukana   FX    Enter   Soitin    Alt+I   Nuotin soitin    Ctrl+J   Soittimet    Ctrl+T   Raidat",
                "F2   Tracker      F3   Rulla      F4   Automaatio      F9   Audio      F11   Koko näyttö",
                "Ctrl+Z / Y   Kumoa / tee uudelleen      Ctrl+N / O / S   Uusi / avaa / tallenna",
                "Ctrl+B   Varasto    Ctrl+K   Komentohaku      Ctrl+Shift+S   Tallenna nimellä      F1   Näppäinohje"
            };
            g.setFont(15.f);
            int lineY=y+50;
            int lineIndex=0;
            for(auto* line:lines){
                const int i=lineIndex++;
                bool heading=i==0||i==3||i==6||i==7||i==11||i==16;
                g.setColour(heading?mint:paper);
                g.drawFittedText(tr(line),x+26,lineY,738,22,Justification::centredLeft,1);
                lineY+=22;
            }
        }
    }
};
}
