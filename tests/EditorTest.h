// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../Source/TrackerView.h"
#include "AutomationTest.h"
#include "WaveTest.h"
namespace loimi::tracker {
inline void editorTest(te::Engine& engine,const File& vst,const File& effect,const File& dual,const File& dir,std::ostream& log){
    for(auto pluginFile:{effect,dual}){
        auto id=juce::Uuid().toString();
        juce::ChildProcess scanner;
        juce::StringArray args{File::getSpecialLocation(File::currentExecutableFile).getFullPathName(),
                                "--loimi-scan-vst3",pluginFile.getFullPathName(),id};
        check(scanner.start(args,0)&&scanner.waitForProcessToFinish(20000),"VST3 probe process");
        auto result=juce::XmlDocument::parse(probeResult(id));
        probeResult(id).deleteFile();
        check(result!=nullptr,"VST3 probe result");
        EffectPicker::Entry entry;
        EffectPicker::read(*result,entry);
        check(entry.effects.size()==1&&entry.effects.front().isInstrument==(pluginFile==dual),"Plugin role");
        auto desc=entry.effects.front();
        auto key=PluginTags::key(desc);
        PluginTags tags,loaded;
        tags.rows[key].labels=juce::StringArray{"Omat","Rummut"};
        tags.rows[key].star=true;
        auto db=dir.getChildFile("test-tags.xml");
        check(tags.write(db)&&loaded.merge(db)&&loaded.merge(db),"Tag XML");
        desc.fileOrIdentifier="moved";desc.version="2";
        check(loaded.rows[PluginTags::key(desc)].star&&loaded.rows[key].labels.size()==2,"Stable tag identity");
        db.deleteFile();
    }
    {
        EffectPicker browser(true,true,false);
        juce::PluginDescription a,b,c;
        a.name="Alpha";a.isInstrument=true;a.manufacturerName="North";a.uniqueId=1;a.category="Synth";
        b=a;b.name="Beta";b.uniqueId=2;b.manufacturerName="West";
        c=a;c.name="Delta";c.uniqueId=3;c.isInstrument=false;c.category="Delay";
        browser.entries["fixture"].effects={a,b,c};
        browser.tags.rows[PluginTags::key(a)].labels.add("Pad");
        browser.tags.rows[PluginTags::key(b)].used=100;
        browser.changeRole(true);
        check(browser.getNumRows()==2,"browser role");
        browser.search.keyPressed(KeyPress(KeyPress::downKey));
        check(browser.list.getSelectedRow()==1,"browser navigation");
        browser.search.setText("PAD nor syn",false);browser.filter();
        check(browser.getNumRows()==1&&browser.matches[0].name=="Alpha","browser words");
        browser.editTags(0);browser.clearAll.onClick();browser.favs.onClick();
        check(browser.getNumRows()==1&&browser.matches[0].name=="Alpha","browser favorite");
        browser.clearAll.onClick();browser.recent.onClick();
        check(browser.getNumRows()==1&&browser.matches[0].name=="Beta","browser recent");
        browser.vendor="North";browser.filter();
        check(browser.getNumRows()==0&&!browser.choose.isEnabled(),"browser combined filters");
        browser.changeRole(false);
        check(browser.getNumRows()==1&&browser.matches[0].name=="Delta","browser effects");
    }
    {
        Recovery recovery;
        recovery.root=dir.getChildFile("recovery-"+juce::Uuid().toString());
        auto project=dir.getChildFile("stress.loimi");
        ProcessStats warmed;
        for(int pass=0;pass<16;++pass){
            {
                Session s(engine);s.create(dir.getChildFile("stress.tracktionedit"));
                s.install(0,vst);s.install(0,vst);
                auto* fx=s.install(0,effect,false);
                fx->deleteFromParent();s.edit().restartPlayback();
                s.install(0,effect,false);
                s.grid.put({60+pass});
                if(!pass){
                    check(!recovery.tick(s,File{},recovery.due-1,true),"early backup");
                    check(!recovery.tick(s,File{},recovery.due,false),"busy backup");
                    check(recovery.tick(s,File{},recovery.due,true),"untitled recovery");
                    check(recovery.contains(recovery.last)&&!recovery.contains(project),"backup paths");
                }
                recovery.write(s,project);
            }
            {
                Session copy(engine);copy.restore(recovery.last);
                check(copy.plugins[0]&&copy.effects(0).size()==1&&copy.grid.song.data[0][0].note==60+pass,"stress recall");
            }
            // This test runs inside JUCEApplication::initialise. Returning to the
            // message loop is necessary for deferred release of VST instances.
            auto queued=processStats();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(pass==15?2000:300);
            auto stats=processStats();
            log<<"Lifecycle queued "<<queued.privateBytes<<" after dispatch "<<pass<<" bytes "<<stats.privateBytes<<" handles "<<stats.handles<<std::endl;
            if(pass==4)warmed=stats;
            if(pass==15){
                // Record the tail separately: a two-second sample alone can
                // confuse delayed engine cleanup with permanent retention.
                for(int second=3;second<=15;++second){
                    juce::MessageManager::getInstance()->runDispatchLoopUntil(1000);
                    stats=processStats();
                    log<<"Idle "<<second<<" bytes "<<stats.privateBytes<<" handles "<<stats.handles<<std::endl;
                }
                check(stats.privateBytes<=warmed.privateBytes+64ULL*1024*1024,"sustained process memory growth");
                check(stats.handles<=warmed.handles+32,"sustained handle growth");
            }
        }
        check(recovery.directory(project).findChildFiles(File::findFiles,false,"*.loimi").size()==5,"backup rotation");
        recovery.root.deleteRecursively();
    }
    const auto file=dir.getChildFile("test.loimi");
    {
        CommandSearch search;
        search.add("Kopioi osa","Ctrl+D","monista",[]{});
        search.add("Mikseri","Ctrl+M","efektit",[]{});
        search.filter("OSA kop");check(search.getNumRows()==1&&search.matches[0]==0,"command words");
        search.filter("ctrl+m");check(search.getNumRows()==1&&search.matches[0]==1,"command shortcut");
        search.filter("zzzz");check(search.getNumRows()==0,"no command");
        View view(engine);
        auto key=[&](int k,int mods=0){view.handle(KeyPress(k,ModifierKeys(mods),0));};
        constexpr int alt=ModifierKeys::altModifier,ctrl=ModifierKeys::ctrlModifier;
        auto& m=view.grid();
        view.setSize(1480,760);
        {
            m.columns[0]=2;
            m.song.data[0][0]={60};m.song.data[1][0]={64};m.song.data[voices][0]={67};
            const auto priorEdits=m.past.size();
            m.move(1,0);key(KeyPress::deleteKey,ModifierKeys::shiftModifier);
            check(m.past.size()==priorEdits&&m.song.data[0][0].note==60&&m.song.data[1][0].note==64&&m.song.data[voices][0].note==67,"shift delete ignored across tracks");
            m.startBlock({0,0});m.move(1,0,true);
            key(KeyPress::deleteKey,ModifierKeys::shiftModifier);
            key(KeyPress::numberPadDelete,ModifierKeys::shiftModifier);
            check(m.past.size()==priorEdits&&m.anchor&&m.cursor.x==1&&m.song.data[1][0].note==64,"shift delete ignores block");
            key('.');
            check(m.song.data[0][0].note==60&&m.song.data[1][0].note==empty&&m.anchor,"dot targets cursor not old block");
            m.song.data[1][0]={64};m.move(1,1);key(KeyPress::backspaceKey);
            check(m.cursor.x==1&&m.cursor.y==0&&m.song.data[0][0].note==60&&m.song.data[1][0].note==empty,"backspace clears only previous field");
            key(KeyPress::backspaceKey,ctrl);
            check(m.cursor.y==1&&m.song.data[1][0].note==64,"undo backspace restores note and cursor");
            key(KeyPress::backspaceKey);m.startBlock({0,0});m.move(voices,0);key(KeyPress::deleteKey);
            check(m.song.data[0][0].note==60&&m.song.data[voices][0].note==empty,"delete outside retained block");
            m.move(0,0);key(KeyPress::deleteKey);
            check(m.song.data[0][0].note==empty,"delete inside block");
            m.clearBlock();m.columns[0]=1;m.past.clear();m.future.clear();
        }
        const int initialOctave=m.octave;
        key('/');check(m.octave==initialOctave-1,"slash without text");
        key('*');key('7',ModifierKeys::shiftModifier);
        check(m.octave==initialOctave-1,"Finnish Shift+7 without text");
        key(KeyPress::numberPadMultiply);key(KeyPress::numberPadDivide);
        check(m.octave==initialOctave-1,"keypad octave down");
        key('*');view.handle(KeyPress('7',ModifierKeys(ModifierKeys::shiftModifier),'/'));
        check(m.octave==initialOctave-1&&m.cursor.y==0&&m.song.data[0][0].note==empty,"slash never enters a note");
        key('*');
        check(view.visibleRows()==28&&view.rowAt(View::top+27*View::rh)==27,"laptop row geometry");
        for(int target:{WorkspaceBar::arrange,WorkspaceBar::roll,WorkspaceBar::automation,WorkspaceBar::audio,WorkspaceBar::tracker}){
            view.workspaceAction(target);
            check(view.currentView()==target,"shared navigation");
        }
        key(KeyPress::insertKey,ctrl);
        check(m.part==1,"new section");
        view.handle(KeyPress('-',ModifierKeys(),'/'));
        check(m.octave==initialOctave-1&&m.part==1,"Finnish keypad slash wins over minus");
        key('*');key('-');check(m.part==0&&m.octave==initialOctave,"minus still navigates");
        key('+');
        key(KeyPress::numberPadSubtract);check(m.part==0&&m.song.data[0][0].note==empty,"previous section without note off");
        key(KeyPress::numberPadAdd);check(m.part==1,"next section");
        key('+');check(m.order.size()==2&&m.part==1,"do not create on plus");
        key('G',ctrl);key('-');check(m.part==0,"arranger previous section");
        check(view.arranger&&view.arranger->tipAt(Arranger::toolBounds(6).getCentre()).contains("Ctrl+Shift+D")&&
              view.arranger->tipAt(view.arranger->actionBounds(4).getCentre()).contains("F6")&&
              view.arranger->tipAt(Arranger::toolBounds(8).getCentre()).isEmpty()&&
              view.arranger->tipAt({98,18}).isEmpty(),"arranger contextual tips and gaps");
        key('+');check(m.part==1,"arranger next section");
        view.arranger->select(1,1,7);
        view.arranger->openSelectedRoll();
        check(!view.arranger&&view.piano&&view.document->track==1&&m.part==1&&m.cursor.y==7,
              "arranger opens selected MIDI clip in roll");
        key(KeyPress::F2Key);m.move(0,0);
        key('Z',ctrl);check(m.order.size()==1&&m.bank[0].size()==1,"undo test section");
        key('L',ctrl);check(view.showOrder,"tracker order visible");
        key(KeyPress::insertKey,ctrl);view.repeatSource(0);
        check(m.part==2&&m.order.size()==3&&m.order[2].ids==m.order[0].ids,"repeat first section after second");
        key('Z',ctrl);key('Z',ctrl);key('L',ctrl);
        check(!view.showOrder&&m.order.size()==1&&m.part==0,"undo tracker sequence");
        m.move(0,16);key(KeyPress::F7Key,ctrl);
        m.move(0,0);key(KeyPress::F3Key);
        check(view.piano->view.getStart()==16,"roll reads tracker start");
        view.piano->view.setStart(8);
        check(m.cursor.y==0&&m.mark==8,"roll marker independent of edit position");
        key(KeyPress::F2Key);view.setMarker(-1);
        check(view.playback.writeDuringPlay&&!view.follow,"live editing without scrolling");
        key('F',ctrl);check(view.follow&&view.playback.writeDuringPlay,"independent follow");
        view.workspaceAction(WorkspaceBar::follow);check(!view.follow,"follow button");
        view.workspaceAction(WorkspaceBar::write);check(!view.playback.writeDuringPlay,"protect live entry");
        key('E',ctrl);check(view.playback.writeDuringPlay,"enable live entry");
        const auto cursorBeforeSolo=m.cursor;
        key(KeyPress::F10Key,ModifierKeys::shiftModifier);
        check(view.session->track(0).isSolo(false)&&m.cursor==cursorBeforeSolo,"tracker solo");
        key(KeyPress::F10Key,ctrl);
        check(view.session->track(0).isMuted(false)&&view.session->track(0).isSolo(false),"mute keeps solo");
        key(KeyPress::F10Key,ctrl);
        const int edge=view.layout().x[2];
        check(view.trackSwitchClick(1,edge-77,edge)&&view.session->track(1).isMuted(false)
              &&!view.session->track(0).isMuted(false)&&m.cursor==cursorBeforeSolo,"mute other track without moving");
        {
            auto shot=view.createComponentSnapshot(view.getLocalBounds());
            const int y=WorkspaceBar::tracks+3;
            check(shot.getPixelAt(3,y)==muteLight&&shot.getPixelAt(34,y)==soloLight,"mute and solo badges");
            check(shot.getPixelAt(edge-88,y)==muteLight&&shot.getPixelAt(view.layout().x[1]-60,y)==soloLight,"active track lights");
        }
        check(!view.badgeAt(31,WorkspaceBar::tracks+10),"badge gap");
        view.toggleMute(0);
        const auto muteBadge=view.badgeAt(10,WorkspaceBar::tracks+10);
        check(muteBadge==View::TrackSwitch::mute,"mute badge hit");
        view.clearTrackSwitches(*muteBadge);
        check(!view.session->track(0).isMuted(false)&&!view.session->track(1).isMuted(false)
              &&view.session->track(0).isSolo(false)&&!view.badgeAt(10,WorkspaceBar::tracks+10),"clear mutes only");
        view.showMixer();
        view.mixer->history(false);
        check(view.session->track(0).isMuted(false)&&view.session->track(1).isMuted(false),"undo grouped mutes");
        view.mixer->history(false);
        check(view.mixer->strips.at(1)->mute.getToggleState(),"mute before opening mixer");
        view.mixer->history(false);
        check(!view.session->track(1).isMuted(false),"undo tracker mute");
        view.mixer->history(true);
        view.toggleMute(1);
        check(!view.mixer->strips.at(1)->mute.getToggleState()&&m.cursor==cursorBeforeSolo,"sync mixer mute");
        view.mixer->setVisible(false);
        view.toggleSolo(1);
        check(view.session->track(0).isSolo(false)&&view.session->track(1).isSolo(false),"multiple solos");
        view.toggleMute(1);
        const auto soloBadge=view.badgeAt(40,WorkspaceBar::tracks+10);
        check(soloBadge==View::TrackSwitch::solo,"solo badge hit");
        auto savedAnchor=m.anchor;
        m.anchor=Point{0,2};
        view.clearTrackSwitches(*soloBadge);
        check(m.cursor==cursorBeforeSolo&&m.anchor==Point{0,2}&&view.session->track(1).isMuted(false)
              &&!view.session->track(0).isSolo(false)&&!view.session->track(1).isSolo(false),"clear solos preserves block and mutes");
        m.anchor=savedAnchor;
        view.mixer->history(false);
        check(view.session->track(0).isSolo(false)&&view.session->track(1).isSolo(false),"undo grouped solos");
        view.mixer->history(true);
        view.toggleMute(1);
        check(!view.session->track(0).isSolo(false)&&!view.session->track(1).isSolo(false),"clear solo");
        key('4',alt);
        key(KeyPress::downKey);key(KeyPress::downKey);
        for(char note:std::string_view("BQEQ"))key(note);
        check(m.song.data[0][2].note==55&&m.song.data[0][10].note==64,"note keys");
        m.move(0,2);key('B',alt);m.move(0,6);key('E',alt);key(KeyPress::tabKey);
        key('Q',alt);check(m.song.data[0][2].note==56&&m.song.data[0][6].note==61&&m.song.data[0][10].note==64,"transpose retained block");
        key('A',alt);key('U',alt);m.move(0,0);
        key(KeyPress::homeKey);
        key(KeyPress::downKey);key(KeyPress::downKey);key('.');
        check(m.song.data[0][2].note==empty && m.song.data[0][6].note==60,"dot");
        key('Z',ctrl);
        key('L',alt);key('C',ctrl);key(KeyPress::escapeKey);
        key(KeyPress::tabKey);key(KeyPress::homeKey);key('V',ctrl);
        check(m.song.data[voices]==m.song.data[0],"column paste");
        key('L',alt);key('X',ctrl);
        check(m.song.data[voices][2].note==empty,"cut");
        key('Z',ctrl);key('Y',ctrl);key(KeyPress::escapeKey);
        key(KeyPress::homeKey,ctrl);
        m.move(0,18);key('1');
        view.loadSynth(0,vst);
        check(!view.session->transport().isPlaying()&&view.session->transport().getCurrentPlaybackContext()!=nullptr,
              "first instrument ready before F6");
        m.move(voices,0);view.selectInput(0);
        check(view.active()==1&&view.inputTrack()==0,"input instrument independent of lane");
        key('Q');
        check(view.previewTrack==0&&!view.session->transport().isPlaying(),"first tracker preview without F6");
        view.release();
        check(m.song.data[voices][0].instrument==0,"INS from rack");
        key('R',alt);view.release();
        check(m.song.data[voices][4].instrument==0,"Alt+R repeats INS");
        key('Z',ctrl);key('Z',ctrl);view.selectInput(-1);
        m.move(0,2);view.first=0;
        view.session->save(file);
        key('D',ctrl);
        check(m.order.size()==2&&m.linked(0)==1&&m.id(0)==1,"independent duplicate");
        key('Z',ctrl);view.arrange(5);
        check(m.order.size()==2 && m.linked(0)==2,"explicit linked duplicate");
        key('D',ctrl|ModifierKeys::shiftModifier);
        check(m.id(0)==1 && m.linked(0)==1,"fork current track");
        m.cycle(0,16);view.changed();
        key(KeyPress::pageUpKey,ctrl);
        check(m.part==0 && m.id(0)==0,"section navigation");
        view.info("Muuntaja   /   F5   Kappale      F6   Valittu osa");
        view.session->save(dir.getChildFile("order.loimi"));
        const auto beforeImage=storeGrid(m);
        m.move(voices,6);m.put({60});m.move(voices,6);
        view.applyInstrument(0);
        check(m.song.data[voices][6].instrument==0,"screenshot instrument override");
        {
            m.commit();const auto history=m.past.size();
            auto before=storeGrid(m);
            PhraseBrowser browser(*view.session,0);
            check(browser.getNumRows()>0,"phrase list");
            browser.place(browser.matches.front(),1);
            check(m.id(1)>0&&m.past.size()==history,"preview leaves history alone");
            browser.resetGrid();
            check(storeGrid(m)==before,"preview rollback");
            auto snapshot=browser.createComponentSnapshot(browser.getLocalBounds());
            juce::FileOutputStream stream(dir.getChildFile("Kuviovarasto.png"));
            check(stream.openedOk()&&PNGImageFormat().writeImageToStream(snapshot,stream),"phrase snapshot");
        }
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        key('Z',ctrl);key('Z',ctrl);key(KeyPress::homeKey,ctrl);
        check(storeGrid(m)==beforeImage,"screenshot leaves arrangement intact");
        juce::FileOutputStream stream(dir.getChildFile("Loimi.png"));
        check(stream.openedOk()&&PNGImageFormat().writeImageToStream(image,stream),"tracker snapshot");
        log<<"Editor key simulation and snapshot OK"<<std::endl;
        view.setSize(1120,728);
        const auto initial=storeGrid(m);
        key(KeyPress::F3Key);
        check(view.piano&&view.document->notes().size()==4,"F3 opens selected phrase");
        key(KeyPress::F2Key);
        check(!view.piano&&storeGrid(m)==initial,"view switch must not quantise");
        key(KeyPress::F3Key);
        auto& d=*view.document;
        d.apply({"precise",d.notes(),{{d.nextId(),257,513,60,91}}});
        key('Z',ctrl);check(d.notes().size()==4,"roll undo");
        key('Y',ctrl);check(d.notes().size()==1,"roll redo");
        {
            auto& rollView=view.piano->view;
            auto n=d.notes().front();
            const auto y=rollView.yOf(n.pitch);
            rollView.setVelocity(true);
            check(rollView.lane.isEmpty()&&rollView.yOf(n.pitch)==y,"velocity stays under pointer");
            check(rollView.keyPressed(KeyPress(KeyPress::escapeKey,ModifierKeys(),0)),"exit velocity");
            check(!rollView.lane.isEmpty()&&d.notes().front()==n,"velocity leaves note intact");
        }
        auto shot=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream png(dir.getChildFile("Pianorulla.png"));
        check(png.openedOk()&&PNGImageFormat().writeImageToStream(shot,png),"roll snapshot");
        key(KeyPress::F2Key);
        check(m.song.data[0][1].delay==17,"tracker delay");
        view.session->save(dir.getChildFile("precision.loimi"));
    }
    {
        Session exact(engine);
        exact.restore(dir.getChildFile("precision.loimi"));
        const auto event=exact.grid.timeline(0).front();
        check(event.startTick()==257&&event.ticks==513&&event.velocity==91,"exact project recall");
        auto path=dir.getChildFile("precision.wav");
        exact.render(path);
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(path.createInputStream().release(),true));
        juce::AudioBuffer<float> data(2,12000);
        check(reader&&reader->read(&data,0,12000,0,true,true),"read precise render");
        int onset=0;
        while(onset<12000&&std::abs(data.getSample(0,onset))<1.e-5f)++onset;
        log<<"Roll 257 ticks, onset "<<onset<<" samples"<<std::endl;
        check(onset>=6424&&onset<6725,"off-grid onset");
    }
    {
        View view(engine);
        view.session->install(0,vst);
        auto inbox=std::make_unique<MidiInbox>();
        view.pending=std::make_unique<MidiTake>(view.grid().loopLength(0)*rowTicks);
        inbox->push({8.+257./1920,144,60,91});
        inbox->push({8.+770./1920,128,60,0});
        inbox->drain(*view.pending,[](double sec){return MidiTake::tick(sec,8.,120);});
        view.pending->finish(960);
        view.applyTake();
        check(!view.pending&&view.dirty,"MIDI commit");
        view.session->save(dir.getChildFile("midi.loimi"));
    }
    {
        Session midi(engine);
        midi.restore(dir.getChildFile("midi.loimi"));
        auto events=midi.grid.timeline(0);
        check(events.size()==1&&events.front().startTick()==257&&events.front().ticks==513
              &&events.front().velocity==91,"MIDI recall");
        auto path=dir.getChildFile("midi.wav");
        midi.render(path);
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(path.createInputStream().release(),true));
        juce::AudioBuffer<float> data(2,12000);
        check(reader&&reader->read(&data,0,12000,0,true,true),"read MIDI render");
        int onset=0;
        while(onset<12000&&std::abs(data.getSample(0,onset))<1.e-5f)++onset;
        log<<"MIDI take 257 ticks, onset "<<onset<<" samples"<<std::endl;
        check(onset>=6424&&onset<6725,"MIDI off-grid onset");
    }
    {
        View view(engine);
        view.session->install(0,vst);
        auto& m=view.grid();m.move(voices,0);m.put({60});m.move(voices,0);
        view.applyInstrument(0);
        m.groupClips({{0,1},{0,2}});m.slide({0,2},67);
        m.order[0].places[1].length=8;
        view.changed();
        check(view.session->compiled[1].empty()&&view.session->compiled[0].size()==1,"route to loaded instrument");
        view.session->save(dir.getChildFile("routed.loimi"));
    }
    {
        Session placed(engine);placed.restore(dir.getChildFile("routed.loimi"));
        auto path=dir.getChildFile("routed.wav");placed.render(path);
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(path.createInputStream().release(),true));
        juce::AudioBuffer<float> data(2,24000);
        check(reader&&reader->read(&data,0,24000,64*6000,true,true),"read free clip");
        int onset=0;
        while(onset<24000&&std::abs(data.getSample(0,onset))<1.e-5f)++onset;
        log<<"Routed group at row 67, onset "<<onset+64*6000<<" samples"<<std::endl;
        check(onset>=17999&&onset<18300,"routed note outside source section");
    }
    waveTest(engine,dir,log);
    Session loaded(engine);
    loaded.restore(file);
    check(loaded.grid.song.data[0][2].note==55&&loaded.grid.song.data[0][18].note==cut&&
          loaded.grid.step==4&&loaded.plugins[0],"tracker recall");
    auto wav=dir.getChildFile("editor.wav");
    loaded.render(wav);
    validateWav(wav,log);
    log<<"Editor VST3 render OK"<<std::endl;
    automationTest(engine,dir,log);
    loaded.resizeTracks();loaded.resizeTracks();loaded.resizeTracks(2);
    check(loaded.grid.count()==5&&loaded.plugins[0],"insert/delete track");
    loaded.install(0,effect,false);
    loaded.install(0,effect,false);
    loaded.install(-1,effect,false);
    auto* bypass=loaded.effects(0).at(0);
    bypass->setEnabled(false);
    loaded.swapEffects(0,0,1);
    check(loaded.effects(0).at(1)==bypass,"insert order");
    loaded.fader(1)->setVolumeDb(-12.f);loaded.fader(1)->setPan(.5f);
    loaded.track(1).setMute(true);
    loaded.track(0).setSolo(true);
    auto mixed=dir.getChildFile("mixed.loimi");
    loaded.save(mixed);
    Session recalled(engine);
    recalled.restore(mixed);
    check(recalled.grid.count()==5&&recalled.plugins[0]&&recalled.effects(0).size()==2&&
          recalled.effects(-1).size()==1&&!recalled.effects(0).at(1)->isEnabled(),"insert recall");
    check(std::abs(recalled.fader(1)->getVolumeDb()+12)<.1f&&std::abs(recalled.fader(1)->getPan()-.5f)<.01f
          &&recalled.track(1).isMuted(false)&&recalled.track(0).isSolo(false),"mixer recall");
    auto wet=dir.getChildFile("wet.wav");
    recalled.render(wet);
    auto rms=[](const File& path){
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> r(format.createReaderFor(path.createInputStream().release(),true));
        juce::AudioBuffer<float> data(2,144000);
        check(r&&r->read(&data,0,data.getNumSamples(),48000,true,true),"read mixer wav");
        return data.getRMSLevel(0,0,data.getNumSamples());
    };
    float ratio=rms(wet)/rms(wav);
    log<<"Mixer wet/dry RMS "<<ratio<<std::endl;
    check(ratio>.21f&&ratio<.29f,"two active half-gain inserts plus one bypassed");
    bool modified=false;
    Mixer panel(recalled,modified,0);
    auto& strip=*panel.strips.front();
    check(!strip.assigned(0)&&!strip.assigned(1),"ordinary inserts remain unassigned");
    strip.loadQuick(1,effect);strip.loadQuick(0,effect);strip.refresh();
    check(recalled.effects(0).size()==4&&strip.assigned(0)==recalled.effects(0)[0]&&
          strip.assigned(1)==recalled.effects(0)[1],"quick insert order");
    check(strip.countFX==4&&strip.fxViewport.getHeight()>=6*Strip::rowHeight&&
          !strip.rows[0]->up.isEnabled()&&!strip.rows[3]->down.isEnabled()&&
          strip.rows[3]->open.getButtonText()=="Avaa","direct insert controls");
    strip.rows[0]->power.onClick();
    strip.loadQuick(0,effect);
    auto* retained=strip.assigned(0);
    check(retained&&!retained->isEnabled()&&recalled.effects(0).size()==4,"replace bypassed EQ");
    try{strip.loadQuick(0,dir.getChildFile("missing.vst3"));}catch(const std::exception&){}
    check(strip.assigned(0)==retained,"keep EQ after failed load");
    strip.refresh();strip.rows[0]->down.onClick();
    check(strip.rows[0]->state==strip.assigned(1)->state&&strip.rows[1]->state==retained->state&&
          strip.rows[0]->getBottom()<=strip.rows[1]->getY()&&!retained->isEnabled(),"quick display order");
    panel.strips.back()->loadQuick(0,effect);panel.strips.back()->refresh();
    {
        auto path=dir.getChildFile("quick.loimi");recalled.save(path);
        Session restored(engine);restored.restore(path);
        check(restored.effects(0).at(0)->state.getProperty("loimiQuick").toString()=="Comp"&&
              restored.effects(0).at(1)->state.getProperty("loimiQuick").toString()=="EQ"&&
              !restored.effects(0).at(1)->isEnabled()&&
              restored.effects(-1).at(0)->state.getProperty("loimiQuick").toString()=="EQ","quick recall");
    }
    panel.history(false);
    check(recalled.effects(0)[0]==retained,"undo insert move");
    panel.history(true);
    check(recalled.effects(0)[1]==retained,"redo insert move");
    auto original=recalled.fader(0)->getSliderPos();
    panel.strips.front()->volume.onDragStart();
    panel.strips.front()->volume.setValue(.31,sendNotificationSync);
    panel.strips.front()->volume.setValue(.5,sendNotificationSync);
    panel.strips.front()->volume.onDragEnd();
    check(panel.past.size()==2,"one undo per drag");
    panel.history(false);
    check(std::abs(recalled.fader(0)->getSliderPos()-original)<.001f,"volume undo");
    panel.history(true);
    check(modified&&std::abs(recalled.fader(0)->getSliderPos()-.5f)<.001f,"volume binding");
    {
        auto image=panel.body.createComponentSnapshot(panel.body.getLocalBounds());
        juce::FileOutputStream stream(dir.getChildFile("Mikseri.png"));
        check(stream.openedOk()&&PNGImageFormat().writeImageToStream(image,stream),"mixer snapshot");
    }
    panel.page=1;panel.refresh();
    check(panel.strips.size()==2&&panel.strips.back()->index==-1,"master on last page");
    panel.body.setSize(1385,520);
    check(panel.channels==7&&panel.page==0&&panel.strips.size()==6&&panel.strips.back()->index==-1,"wide mixer with master");
    panel.body.setSize(365,400);
    check(panel.strips.front()->fxBody.getHeight()>panel.strips.front()->fxViewport.getHeight(),"scroll compact chain");
    check(panel.channels==1&&panel.strips.back()->getRight()<=panel.body.getWidth()
          &&panel.strips.back()->getBottom()<=panel.body.getHeight(),"compact mixer fits");
    {
        Session routes(engine);
        routes.create(dir.getChildFile("route-test.tracktionedit"));
        routes.install(0,dual);
        routes.grid.song.data[0][0]=Cell(60);routes.sync(true);
        int bus=routes.addBus();
        int sub=routes.addBus();
        routes.route(bus,sub);
        check(!routes.canRoute(sub,bus)&&!routes.canRoute(bus,bus),"bus feedback blocked");
        routes.splitOutputs(0);
        int aux=routes.mixCount()-1;
        check(routes.kind(aux)=="out"&&routes.rack(aux)&&routes.rack(aux)->getOutputMapping(0)==3,"second pair");
        routes.route(aux,bus);
        routes.resizeTracks();
        check(routes.kind(bus+1)=="bus"&&routes.destination(aux+1)==bus+1,"mixer after track insert");
        auto project=dir.getChildFile("routed.loimi");
        routes.save(project);
        Session reload(engine);reload.restore(project);
        check(reload.plugins[0]&&reload.destination(aux+1)==bus+1&&reload.destination(bus+1)==sub+1,"rack and bus recall");
        auto testOut=dir.getChildFile("second-output.wav");
        reload.render(testOut);
        auto level=rms(testOut);
        log<<"Second stereo pair RMS "<<level<<std::endl;
        check(level>.005f,"extra VST3 output reaches master");
        reload.track(bus+1).setMute(true);
        auto muted=dir.getChildFile("muted-bus.wav");
        reload.render(muted);
        check(rms(muted)<level*.01f,"bus mute silences extra pair");
        reload.joinOutputs(0);
        check(!reload.rack(0)&&reload.plugins[0]&&reload.mixCount()==7,"collapse rack");
    }
    Session ordered(engine);
    ordered.restore(dir.getChildFile("order.loimi"));
    auto& song=ordered.grid;
    check(song.order.size()==2 && song.total()==128,"arrangement recall");
    song.selectPart(1);
    ordered.sync();
    auto span=ordered.transport().getLoopRange();
    check(std::abs(span.getStart().inSeconds()-8.)<.0001 &&
        std::abs(span.getEnd().inSeconds()-16.)<.0001,"active section loop");
    auto& transport=ordered.transport();
    transport.looping=true;
    ordered.seekClip(0,72);
    check(std::abs(transport.getPosition().inSeconds()-9.)<.0001&&
          std::abs(transport.getLoopRange().getStart().inSeconds()-8.)<.0001,"roll seeks within whole pattern loop");
    ordered.loopFromMarker=true;
    ordered.seekClip(0,76);
    check(std::abs(transport.getLoopRange().getStart().inSeconds()-9.5)<.0001&&
          std::abs(transport.getLoopRange().getEnd().inSeconds()-16.)<.0001,"roll moves marked loop start");
    ordered.loopFromMarker=false;
    transport.looping=false;
    transport.setLoopRange(span);
    transport.setPosition(span.getStart());
    auto full=dir.getChildFile("song.wav");
    ordered.render(full);
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(full));
    check(reader && reader->sampleRate==48000 && std::abs(reader->lengthInSamples-864000)<=512,"song length");
    juce::AudioBuffer<float> chunk(2,24000);
    for(int second:{1,9,11,13,15}){
        check(reader->read(&chunk,0,24000,second*48000,true,true)&&chunk.getMagnitude(0,24000)>.005f,"empty part");
    }
    log<<"Two-section export OK, frames "<<reader->lengthInSamples<<std::endl;
}
}
