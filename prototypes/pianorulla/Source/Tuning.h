// SPDX-License-Identifier: GPL-3.0-or-later
// Everything about the feel of the editor that is worth trying in different ways.
// Add a member and one line to fields(): the settings panel and the file follow automatically.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace loimi::roll {
struct Tuning {
    int paletteShape=0,paletteCell=40,paletteDrag=1;
    int grip=9,outerGrip=5,threshold=4;
    int drawOnNote=0,drawLength=0,resizeSnap=0,afterCopy=0;
    int wheel=0,velocityGroup=1,velocityHeight=120,noteNames=1;
    int followMode=0,tapPreview=0;

    struct Field {
        const char *key,*title;
        int Tuning::*value;
        int low,high;
        std::vector<const char*> choices;   // empty means a slider
    };
    static const std::vector<Field>& fields(){
        static const std::vector<Field> all{
            {"paletteShape","Paletin muoto",&Tuning::paletteShape,0,2,{"2 × 2","Vaakarivi","Pystyrivi"}},
            {"paletteCell","Paletin ruutu, px",&Tuning::paletteCell,28,64,{}},
            {"paletteDrag","Valinta vedolla",&Tuning::paletteDrag,0,1,{"Ei","Paina, vedä, päästä"}},
            {"grip","Tartuntareuna, px",&Tuning::grip,4,20,{}},
            {"outerGrip","Reuna ulkopuolella, px",&Tuning::outerGrip,0,12,{}},
            {"threshold","Veto alkaa, px",&Tuning::threshold,1,12,{}},
            {"drawOnNote","Kynä nuotin päällä",&Tuning::drawOnNote,0,1,{"Muokkaa nuottia","Piirtää uuden"}},
            {"drawLength","Kynän napautus",&Tuning::drawLength,0,1,{"Ruudun mittainen","Edellisen mittainen"}},
            {"resizeSnap","Venytys osuu",&Tuning::resizeSnap,0,1,{"Ruudukon viivaan","Ruudun askelin"}},
            {"afterCopy","Kopioinnin jälkeen",&Tuning::afterCopy,0,1,{"Kopiotyökalu jää","Palaa valintaan"}},
            {"wheel","Rulla nuottien päällä",&Tuning::wheel,0,1,{"Vierittää","Zoomaa aikaa"}},
            {"velocityGroup","Voimakkuus valituille",&Tuning::velocityGroup,0,1,{"Vain osuma","Kaikki yhdessä"}},
            {"velocityHeight","Voimakkuuskaista, px",&Tuning::velocityHeight,60,260,{}},
            {"noteNames","Nimet nuoteissa",&Tuning::noteNames,0,1,{"Ei","Kyllä"}},
            {"followMode","Seuranta",&Tuning::followMode,0,1,{"Sivu kerrallaan","Viiva keskellä"}},
            {"tapPreview","Nuotin napautus",&Tuning::tapPreview,0,1,{"Hiljaa","Soi"}},
        };
        return all;
    }
    juce::String toJson()const{
        auto* o=new juce::DynamicObject();juce::var v(o);
        for(auto& f:fields())o->setProperty(f.key,this->*f.value);
        return juce::JSON::toString(v);
    }
    static Tuning fromJson(const juce::String& text){
        Tuning t;const auto v=juce::JSON::parse(text);
        for(auto& f:fields())
            if(v.hasProperty(f.key))t.*f.value=juce::jlimit(f.low,f.high,int(v[f.key]));
        return t;
    }
};
}
