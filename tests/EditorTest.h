// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../Source/TrackerView.h"
namespace loimi::tracker {
inline void editorTest(te::Engine& engine,const File& vst,const File& dir,std::ostream& log){
    const auto file=dir.getChildFile("test.loimi");
    {
        View view(engine);
        auto key=[&](int k,int mods=0){view.handle(KeyPress(k,ModifierKeys(mods),0));};
        constexpr int alt=ModifierKeys::altModifier,ctrl=ModifierKeys::ctrlModifier;
        auto& m=view.grid();
        key('4',alt);
        key(KeyPress::downKey);key(KeyPress::downKey);
        for(char note:std::string_view("BQEQ"))key(note);
        check(m.song.data[0][2].note==55&&m.song.data[0][10].note==64,"note keys");
        key(KeyPress::homeKey);
        key(KeyPress::downKey);key(KeyPress::downKey);key('.');
        check(m.song.data[0][2].note==empty && m.song.data[0][6].note==60,"dot");
        key('Z',ctrl);
        key('L',alt);key('C',ctrl);key(KeyPress::escapeKey);
        key(KeyPress::tabKey);key(KeyPress::homeKey);key('V',ctrl);
        check(m.song.data[2]==m.song.data[0],"column paste");
        key('L',alt);key('X',ctrl);
        check(m.song.data[2][2].note==empty,"cut");
        key('Z',ctrl);key('Y',ctrl);key(KeyPress::escapeKey);
        key(KeyPress::homeKey,ctrl);
        m.move(0,18);key('1');
        view.session->install(0,vst);
        m.move(0,2);view.first=0;
        view.session->save(file);
        key('D',ctrl);
        check(m.order.size()==2 && m.linked(0)==2,"linked duplicate");
        key('D',ctrl|ModifierKeys::shiftModifier);
        check(m.id(0)==1 && m.linked(0)==1,"fork current track");
        m.cycle(0,16);view.changed();
        key(KeyPress::pageUpKey,ctrl);
        check(m.part==0 && m.id(0)==0,"section navigation");
        view.info("Muuntaja   /   F5   Kappale      F6   Valittu osa");
        view.session->save(dir.getChildFile("order.loimi"));
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(dir.getChildFile("Loimi.png"));
        check(stream.openedOk()&&PNGImageFormat().writeImageToStream(image,stream),"tracker snapshot");
        log<<"Editor key simulation and snapshot OK"<<std::endl;
    }
    Session loaded(engine);
    loaded.restore(file);
    check(loaded.grid.song.data[0][2].note==55&&loaded.grid.song.data[0][18].note==cut&&
          loaded.grid.step==4&&loaded.plugins[0],"tracker recall");
    auto wav=dir.getChildFile("editor.wav");
    loaded.render(wav);
    validateWav(wav,log);
    log<<"Editor VST3 render OK"<<std::endl;
    Session ordered(engine);
    ordered.restore(dir.getChildFile("order.loimi"));
    auto& song=ordered.grid;
    check(song.order.size()==2 && song.total()==128,"arrangement recall");
    song.selectPart(1);
    ordered.sync();
    auto span=ordered.transport().getLoopRange();
    check(std::abs(span.getStart().inSeconds()-8.)<.0001 &&
        std::abs(span.getEnd().inSeconds()-16.)<.0001,"active section loop");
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
