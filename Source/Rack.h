// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace loimi::tracker {
// A separate, non-modal list leaves the full tracker width available.
struct Rack final : juce::DocumentWindow {
    struct List final : juce::Component {
        Rack& owner;
        explicit List(Rack& w):owner(w){}
        void paint(juce::Graphics& g)override{
            g.fillAll(juce::Colour(0xff141e24));
            g.setFont(juce::FontOptions(15.f));
            for(int i=0;i<int(owner.slots.size());++i){
                const int y=i*36;
                const bool on=owner.slots[i]==owner.input;
                g.setColour(juce::Colour(on?0xff31584e:0xff23333c));
                g.fillRect(3,y+1,getWidth()-6,34);
                g.setColour(juce::Colour(on?0xff83ddbb:0xfff1ecda));
                g.drawText(owner.names[i],12,y,getWidth()-78,36,juce::Justification::centredLeft);
                if(i>0){
                    g.setColour(juce::Colour(0xfff5bc76));
                    g.drawText("Avaa",getWidth()-60,y,57,36,juce::Justification::centred);
                }
            }
        }
        void mouseDown(const juce::MouseEvent& e)override{
            int i=e.y/36;
            if(i<0||i>=int(owner.slots.size()))return;
            owner.select(owner.slots[i],i>0&&(e.x>=getWidth()-62||e.getNumberOfClicks()>1));
        }
    };
    List list{*this};
    juce::Viewport viewport;
    std::vector<int> slots;
    juce::StringArray names;
    int input=-1;
    std::function<void(int,bool)> select;
    std::function<bool(const juce::KeyPress&)> key;
    Rack():DocumentWindow("Loimi  /  Soittimet",juce::Colour(0xff141e24),closeButton){
        setUsingNativeTitleBar(true);
        setAlwaysOnTop(true);
        viewport.setViewedComponent(&list,false);
        setContentNonOwned(&viewport,false);
        setResizable(true,true);setResizeLimits(270,115,850,1200);
        centreWithSize(364,330);
    }
    ~Rack()override{clearContentComponent();}
    void resized()override{
        DocumentWindow::resized();
        list.setSize(std::max(1,viewport.getWidth()-18),std::max(1,int(slots.size())*36));
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k.isKeyCode(juce::KeyPress::escapeKey)){closeButtonPressed();return true;}
        return key&&key(k);
    }
    void closeButtonPressed()override{setVisible(false);}
};
}
