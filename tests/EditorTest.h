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
}
}
