// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace loimi {
struct EditorHost final : juce::Component {
    juce::AudioPluginInstance& processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    juce::Viewport viewport;
    juce::ComboBox zoom;
    juce::Label label;
    juce::File preference;
    int originalWidth=0,originalHeight=0;
    explicit EditorHost(juce::AudioPluginInstance& p):processor(p),editor(p.createEditorIfNeeded()){
        if(!editor)editor=std::make_unique<juce::GenericAudioProcessorEditor>(p);
        originalWidth=std::max(1,editor->getWidth());
        originalHeight=std::max(1,editor->getHeight());
        viewport.setViewedComponent(editor.get(),false);
        viewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
        addAndMakeVisible(viewport);
        label.setText(juce::String::fromUTF8("Näkymä"),juce::dontSendNotification);
        addAndMakeVisible(label);
        zoom.addItem("Sovita",1);
        for(int percent:{50,60,67,75,80,90,100,110,125,150,175,200})
            zoom.addItem(juce::String(percent)+" %",percent);
        addAndMakeVisible(zoom);
        const auto key=juce::String::toHexString(p.getPluginDescription().createIdentifierString().hashCode64());
        preference=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
            .getChildFile("Loimi").getChildFile("vst-zoom").getChildFile(key+".txt");
        const int saved=preference.loadFileAsString().getIntValue();
        zoom.setSelectedId(zoom.indexOfItemId(saved)>=0?saved:1,juce::dontSendNotification);
    }
    void apply(juce::DocumentWindow& window,bool save){
        auto& displays=juce::Desktop::getInstance().getDisplays();
        auto* display=window.isShowing()?displays.getDisplayForRect(window.getBounds()):displays.getPrimaryDisplay();
        if(!display)return;
        auto area=display->userArea.reduced(12,32);
        const int w=std::max(200,area.getWidth()-18),h=std::max(100,area.getHeight()-52);
        int id=zoom.getSelectedId();
        float scale=id==1?std::clamp(std::min(float(w)/originalWidth,float(h)/originalHeight),.35f,1.f):id*.01f;
        editor->setScaleFactor(scale);
        viewport.setViewPosition(0,0);
        const auto size=editor->getBoundsInParent();
        const int scroll=viewport.getScrollBarThickness();
        window.setContentComponentSize(std::clamp(size.getWidth()+(size.getHeight()>h?scroll:0),200,w),
            34+std::clamp(size.getHeight()+(size.getWidth()>w?scroll:0),100,h));
        window.setBounds(window.getBounds().constrainedWithin(area));
        if(save){
            preference.getParentDirectory().createDirectory();
            preference.replaceWithText(juce::String(id));
        }
    }
    void resized()override{
        label.setBounds(5,2,74,30);
        zoom.setBounds(80,3,114,27);
        viewport.setBounds(getLocalBounds().withTrimmedTop(34));
    }
    ~EditorHost()override{
        zoom.onChange=nullptr;
        viewport.setViewedComponent(nullptr,false);
        processor.editorBeingDeleted(editor.get());
    }
};
}
