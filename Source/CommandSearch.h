// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
namespace loimi::tracker {
using namespace juce;
struct CommandSearch final:Component,private ListBoxModel {
    struct Entry {String name,keys,words;std::function<void()> invoke;};
    std::vector<Entry> commands;
    std::vector<int> matches;
    struct SearchField final:TextEditor {
        std::function<void(int)> move;
        bool keyPressed(const KeyPress& k)override{
            if(k==KeyPress::upKey||k==KeyPress::downKey){
                move(k==KeyPress::upKey?-1:1);return true;
            }
            return TextEditor::keyPressed(k);
        }
    } field;
    ListBox list{"Komennot",this};
    Label hint;
    CommandSearch(){
        setSize(530,380);
        addAndMakeVisible(field);field.setBounds(12,12,506,34);
        field.setTextToShowWhenEmpty(String::fromUTF8("Hae toimintoa tai näppäintä…"),Colours::grey);
        field.onTextChange=[this]{filter(field.getText());};
        field.onReturnKey=[this]{accept(list.getSelectedRow());};
        field.onEscapeKey=[this]{finish(0);};
        field.move=[this](int d){
            if(!matches.empty())list.selectRow(std::clamp(list.getSelectedRow()+d,0,getNumRows()-1));
        };
        addAndMakeVisible(list);list.setBounds(12,54,506,290);list.setRowHeight(29);
        list.setColour(ListBox::backgroundColourId,Colour(0xff19252b));
        list.setWantsKeyboardFocus(false);
        addAndMakeVisible(hint);hint.setBounds(12,348,506,26);
    }
    ~CommandSearch()override{list.setModel(nullptr);}
    void add(const char* name,const char* keys,const char* words,std::function<void()> fn){
        commands.push_back({String::fromUTF8(name),String::fromUTF8(keys),String::fromUTF8(words),std::move(fn)});
    }
    void filter(String query){
        matches.clear();
        auto terms=StringArray::fromTokens(query," \t","");
        for(int i=0;i<int(commands.size());++i){
            auto& e=commands[i];auto hay=e.name+" "+e.keys+" "+e.words;
            bool ok=true;
            for(auto& term:terms)if(!hay.containsIgnoreCase(term)){ok=false;break;}
            if(ok)matches.push_back(i);
        }
        list.deselectAllRows();list.updateContent();
        if(!matches.empty())list.selectRow(0);
        list.repaint();
        hint.setText(matches.empty()?String::fromUTF8("Ei osumia. Kokeile lyhyempää hakua."):
            String::fromUTF8("↑ ↓  Valitse      Enter  Suorita      Esc  Sulje"),dontSendNotification);
    }
    int getNumRows()override{return int(matches.size());}
    void paintListBoxItem(int row,Graphics& g,int w,int h,bool selected)override{
        if(row<0||row>=getNumRows())return;
        auto& e=commands[matches[row]];
        if(selected)g.fillAll(Colour(0xff31584e));
        g.setColour(Colour(0xfff1ecda));g.setFont(15.f);
        g.drawText(e.name,10,0,w-150,h,Justification::centredLeft);
        g.setColour(Colour(0xff83ddbb));g.drawText(e.keys,w-140,0,128,h,Justification::centredRight);
    }
    void finish(int result){if(auto* w=findParentComponentOfClass<DialogWindow>())w->exitModalState(result);}
    void accept(int row){if(row>=0&&row<getNumRows())finish(1+matches[row]);}
    void listBoxItemClicked(int row,const MouseEvent&)override{accept(row);}
    void show(){
        filter({});
        DialogWindow::LaunchOptions o;
        o.content.setNonOwned(this);o.dialogTitle="Loimi / Komentohaku";
        o.dialogBackgroundColour=Colour(0xff162329);o.resizable=false;
        Component::SafePointer<SearchField> safe(&field);
        MessageManager::callAsync([safe]{if(safe!=nullptr&&safe->isShowing())safe->grabKeyboardFocus();});
        int id=o.runModal();
        if(id>0&&id<=int(commands.size()))commands[id-1].invoke();
    }
};
}
