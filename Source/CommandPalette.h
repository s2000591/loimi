// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "CommandSearch.h"
#include "WorkspaceBar.h"
#include "ProcessStats.h"
namespace loimi::tracker {
using namespace juce;
struct CommandPalette {
    using Bar=WorkspaceBar;
    template<class ViewType>
    static void show(ViewType& view){
        view.release();
        CommandSearch search;
        auto add=[&](const char* title,const char* shortcut,const char* words,int code,int mods=0){
            search.add(title,shortcut,words,[&view,code,mods]{view.handle(KeyPress(code,ModifierKeys(mods),0));});
        };
        constexpr int ctrl=ModifierKeys::ctrlModifier,shift=ModifierKeys::shiftModifier,alt=ModifierKeys::altModifier;
        if(view.arranger||view.currentView()==Bar::tracker){
            add("Pluginiselain / soittimet","Ctrl+I","VST3 instrumentti vaihda soitin",'I',ctrl);
            add("Pluginiselain / efektit","Ctrl+Shift+I","VST3 FX lisää efekti",'I',ctrl|shift);
            add("Kopioi osa itsenäiseksi","Ctrl+D","patterni tuplaa monista riffi", 'D',ctrl);
            add("Lisää tyhjä osa","Ctrl+Insert","uusi patterni",KeyPress::insertKey,ctrl);
            search.add("Lisää linkitetty toisto","","osa sama kuvio linkki",[&view]{
                view.arrange(5);
            });
            add("Seuraava osa","+","patterni",KeyPress::numberPadAdd);
            add("Edellinen osa","-","patterni",KeyPress::numberPadSubtract);
            if(view.session->audio(view.active()).empty()){
                search.add("Kuviovarasto","Ctrl+B","valitse vaihda patterni kopioi pikakuuntelu",[&view]{view.selectPhrase(view.active(),false);});
                search.add("Muuta kuvion kiertoa","","pituus loop",[&view]{view.selectPhrase(view.active(),true);});
                add("Irrota kuvio omaksi kopioksi","Ctrl+Shift+D","linkki",'D',ctrl|shift);
                add("Uusi tyhjä kuvio","Alt+N","patterni",'N',alt);
            }
            add(view.arranger?"Nosta sijoitusta":"Nosta blokkia tai nuottia","Alt+Q","transponoi ylös",'Q',alt);
            add(view.arranger?"Laske sijoitusta":"Laske blokkia tai nuottia","Alt+A","transponoi alas",'A',alt);
            add("Nosta oktaavi","Alt+Shift+Q","transponoi",'Q',alt|shift);
            add("Laske oktaavi","Alt+Shift+A","transponoi",'A',alt|shift);
            add("Ohje","F1","näppäimet komennot",KeyPress::F1Key);
            if(!view.arranger){
                add("Osalista","Ctrl+L","soittojärjestys tracker order",'L',ctrl);
                add("Lisää aiempi osa linkitettynä","Ctrl+Enter","toista järjestys",KeyPress::returnKey,ctrl);
                search.add("Tahtilaji","","osa meter iskut korostus 3/4 6/8 7/8 12/8 bulería",[&view]{view.meterMenu();});
                add("Nimeä ja väritä osa","Ctrl+P","nimi väri",'P',ctrl);
                add("Nimeä ja väritä raita","Ctrl+Shift+P","nimi väri rummut",'P',ctrl|shift);
                search.add("Raidan mykistys","Ctrl+F10","mute vaimenna",[&view]{view.toggleMute(view.active());});
                add("Raidan soolo","Shift+F10","solo",KeyPress::F10Key,shift);

                add("Avaa soitin","Enter","editori",KeyPress::returnKey);
                add("Raitavalikko","Ctrl+T","lisää poista raita",'T',ctrl);
                add("Poista blokin valinta","Alt+U","tyhjennä valinta",'U',alt);
                add("Valitse kaikki","Ctrl+A","blokki",'A',ctrl);
                add("Merkitse blokin alku","Alt+B","valinta",'B',alt);
                add("Merkitse blokin loppu","Alt+E","valinta",'E',alt);
                add("Kopioi blokki","Ctrl+C","valinta",'C',ctrl);
                add("Liitä blokki","Ctrl+V","valinta",'V',ctrl);
                add("Aseta aloitusmerkki","Ctrl+F7","toisto",KeyPress::F7Key,ctrl);
            }
        }
        search.add("Tracker","F2","nuotit",[&view]{view.navigate(Bar::tracker);});
        search.add("Pianorulla","F3","nuotit",[&view]{view.navigate(Bar::roll);});
        search.add("Automaatio","F4","käyrät",[&view]{view.navigate(Bar::automation);});
        search.add("Sovitus","Ctrl+G","arranger osat",[&view]{view.navigate(Bar::arrange);});
        search.add("Audioraita","F9","WAV",[&view]{view.navigate(Bar::audio);});
        search.add("Mikseri","Ctrl+M","efektit eq comp",[&view]{view.showMixer();});
        search.add("Soitinlista","Ctrl+J","VST3",[&view]{view.showRack();});
        search.add("Äänilaite","","asetukset ASIO",[&view]{view.settings();});
        search.add("Tallenna","Ctrl+S","projekti",[&view]{view.save(false);});
        search.add("Tallenna nimellä","Ctrl+Shift+S","projekti",[&view]{view.save(true);});
        search.add("Avaa palautuskopio","","automaattitallennus varmuuskopio recovery",[&view]{view.open(false,true);});
        search.add("Diagnostiikka","","muisti kahvat MIDI",[&view]{
            auto stats=processStats();
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Loimi",
                String::fromUTF8("Prosessin yksityinen muisti   ")+String(double(stats.privateBytes)/1048576.,1)+" MiB"
                +"\nKahvat   "+String(int(stats.handles))+"\nKumousaskeleet   "+String(int(view.grid().past.size()))
                +String::fromUTF8("\nViime synkronoinnissa laskettuja MIDI-sijoituksia   ")+String(view.session->timelineCache.rebuilt)
                +String::fromUTF8("\nViimeisin palautuskopio tässä istunnossa   ")+view.recovery.last.getFullPathName());
        });
        search.add("Vie WAV","","renderöi vienti",[&view]{view.render();});
        add("Seuraa toistoa","Ctrl+F","vieritys",'F',ctrl);
        add("Muokkaa toiston aikana","Ctrl+E","edit lukko",'E',ctrl);
        add("Soita kappale alusta","F5","toisto",KeyPress::F5Key);
        add("Soita osa kierrossa","F6","toisto loop",KeyPress::F6Key);
        add("Pysäytä","F8","stop",KeyPress::F8Key);
        add("Kumoa","Ctrl+Z","undo",'Z',ctrl);
        add("Tee uudelleen","Ctrl+Y","redo",'Y',ctrl);
        add("Koko näyttö","F11","fullscreen",KeyPress::F11Key);
        search.show();
    }
};
}
