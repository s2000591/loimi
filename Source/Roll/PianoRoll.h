// SPDX-License-Identifier: GPL-3.0-or-later
// The component to embed: tools, grid and zoom on top, the roll in the middle, note details below.
#pragma once
#include "Palette.h"
#include "RollView.h"

namespace loimi::roll {
struct PianoRoll final:Component {
    RollView view;
    Palette palette;
    static constexpr int statusHeight=32;

    // ---- for the host, message thread only ----
    // Local time of the pattern in pulses, or nothing when stopped.
    void setPlayhead(std::optional<double> pulses){view.setPlayhead(pulses);}
    // Call before changing the track, pattern or view: drops an unfinished drag, ends the preview.
    void cancel(){palette.close();view.cancel();}
    // Sound requests come from view.onPreviewStart and view.onPreviewStop.

    explicit PianoRoll(Document& doc):view(doc){
        addAndMakeVisible(view);addChildComponent(palette);
        auto add=[this](const String& text,int width,std::function<void()> action,std::optional<Tool> icon={}){
            buttons.push_back(std::make_unique<FlatButton>(text,std::move(action),icon));
            widths.push_back(width);
            addAndMakeVisible(*buttons.back());
            return buttons.back().get();
        };
        auto gap=[this]{gaps.push_back(buttons.size());};
        for(auto t:tools)toolButtons.push_back(add(toolName(t),t==Tool::select?96:80,[this,t]{view.setTool(t);},t));
        gap();
        dynamics=add("Vel [V]",76,[this]{
            view.setVelocity(!view.velocity.active());
            if(view.isShowing())view.grabKeyboardFocus();
        });
        gap();
        undo=add("Kumoa",74,[this]{view.undo();});
        redo=add("Uudelleen",92,[this]{view.redo();});
        gap();
        duplicate=add("Monista",82,[this]{view.duplicateSelected();});
        remove=add("Poista",70,[this]{view.eraseSelected();});
        gap();
        for(auto& [name,pulses]:grids)
            gridButtons.push_back(add(name,pulses==1?66:pulses%beat%240==0||pulses==beat?44:50,[this,p=pulses]{view.setGrid(p);}));
        gap();
        const auto centre=[this]{return view.roll.getCentre();};
        add(tr("Aika −"),62,[this,centre]{view.zoomTime(1/1.4,centre().x);});
        add("Aika +",62,[this,centre]{view.zoomTime(1.4,centre().x);});
        add(tr("Sävel −"),70,[this,centre]{view.zoomPitch(1/1.25,centre().y);});
        add(tr("Sävel +"),70,[this,centre]{view.zoomPitch(1.25,centre().y);});
        add("Sovita",66,[this]{view.fit();});

        addAndMakeVisible(follow);
        view.onChange=[this]{refresh();};
        view.onMessage=[this](String s){note=s;repaint();};
        view.onPalette=[this](Point<int> p){palette.open(p+view.getPosition(),view.tool,view.tuning);};
        view.onPaletteDrag=[this](Point<int> p){palette.hover(p+view.getPosition());};
        view.onPaletteRelease=[this](Point<int> p){if(palette.isVisible())palette.released(p+view.getPosition());};
        palette.onPick=[this](Tool t){view.setTool(t);};
        palette.onReopen=[this](Point<int> p){
            if(view.getBounds().contains(p))palette.open(p,view.tool,view.tuning);
        };
        view.setTool(Tool::select);
    }
    ~PianoRoll()override{view.onChange=nullptr;}
    void setTuning(const Tuning& t){palette.close();view.setTuning(t);}

    void resized()override{
        // The toolbar wraps onto a second row in a narrow window.
        constexpr int margin=8,height=36,space=4,wide=12;
        int x=margin,y=margin;
        for(size_t i=0;i<buttons.size();++i){
            if(std::find(gaps.begin(),gaps.end(),i)!=gaps.end()){
                x+=wide;
                int group=0;
                for(size_t j=i;j<buttons.size()&&(j==i||std::find(gaps.begin(),gaps.end(),j)==gaps.end());++j)group+=widths[j]+space;
                if(x+group>getWidth()-margin){x=margin;y+=height+space;}
            }
            buttons[i]->setBounds(x,y,widths[i],height);x+=widths[i]+space;
        }
        auto r=getLocalBounds();
        r.removeFromTop(y+height+margin);r.removeFromBottom(statusHeight);
        view.setBounds(r);palette.setBounds(getLocalBounds());
        follow.setBounds(getWidth()-statusReserve-followWidth,getHeight()-statusHeight,followWidth,statusHeight);
    }
    void paint(Graphics& g)override{
        g.fillAll(colour::ink);
        auto r=getLocalBounds().removeFromBottom(statusHeight);
        g.setColour(colour::panel);g.fillRect(r);
        g.setColour(colour::paper);g.setFont(15.f);
        g.drawText(status(),r.reduced(12,0).withTrimmedRight(statusReserve+followWidth),Justification::centredLeft,true);
    }
    int statusReserve=0;    // room for the host's own controls at the right end of the status line
    String status()const{
        if(note.isNotEmpty())return note;
        String s;
        if(const auto n=view.focusNote()){
            const int offset=n->start%trackerRow;
            s=String(view.scale.name(n->pitch))+"     Alku "+String(n->start)+"     Kesto "+String(n->length)
                +"     Voimakkuus "+String(n->velocity)+"     Rivi "+String(n->start/trackerRow)+(offset?" +"+String(offset):"");
        }
        if(view.selection.size()>1)s=String(int(view.selection.size()))+" valittu"+(s.isEmpty()?"":"     /     ")+s;
        if(view.velocity.active())return s.isEmpty()?tr("V   Voimakkuus   /   Vedä ylös tai alas, hienosäädä rullalla. Esc poistuu."):s;
        return s.isEmpty()?toolName(view.tool)+tr("     /     Oikea painike: työkalut. Keskipainike: siirrä näkymää."):s;
    }
private:
    const std::vector<std::pair<String,int>> grids{{"Vapaa",1},{"1/4",beat},{"1/8",beat/2},{"1/16",beat/4},
        {"1/32",beat/8},{"1/8T",beat/3},{"1/16T",beat/6}};
    std::vector<std::unique_ptr<FlatButton>> buttons;
    std::vector<int> widths;
    std::vector<size_t> gaps;
    std::vector<FlatButton*> toolButtons,gridButtons;
    FlatButton *dynamics=nullptr,*undo=nullptr,*redo=nullptr,*duplicate=nullptr,*remove=nullptr;
    static constexpr int followWidth=96;
    FlatButton follow{"Seuranta",[this]{view.setFollow(!view.isFollowing());}};
    String note;
    void refresh(){
        note.clear();
        auto light=[](FlatButton* b,bool on){if(b->on!=on){b->on=on;b->repaint();}};
        for(size_t i=0;i<toolButtons.size();++i)light(toolButtons[i],!view.velocity.active()&&tools[i]==view.tool);
        light(dynamics,view.velocity.active());
        for(size_t i=0;i<gridButtons.size();++i)light(gridButtons[i],grids[i].second==view.grid);
        light(&follow,view.isFollowing());
        undo->setEnabled(view.doc.canUndo());redo->setEnabled(view.doc.canRedo());
        duplicate->setEnabled(!view.selection.empty());remove->setEnabled(!view.selection.empty());
        repaint(getLocalBounds().removeFromBottom(statusHeight));
    }
};
}
