// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include <vector>

namespace loimi::tracker {
using namespace juce;

// Probe one module outside the audio application. No audio devices or project are opened.
inline File probeResult(const String& id){
    return File::getSpecialLocation(File::tempDirectory).getChildFile("loimi-fx-"+id+".xml");
}
inline bool probeEffect(const String& path,const String& id){
    if(id.length()!=32||!id.containsOnly("0123456789abcdefABCDEF")||!File::isAbsolutePath(path)
        ||!File(path).hasFileExtension("vst3"))return false;
    VST3PluginFormat format;
    OwnedArray<PluginDescription> types;
    format.findAllTypesForFile(types,path);
    if(types.isEmpty())return false;
    XmlElement result("MODULE");
    for(auto* d:types)if(!d->isInstrument)result.addChildElement(d->createXml().release());
    return result.writeTo(probeResult(id));
}

struct EffectPicker final:Component, private ListBoxModel, private Timer {
    struct Entry {int64 stamp=0;std::vector<PluginDescription> effects;};
    std::map<String,Entry> entries;
    File folder=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Loimi");
    File database=folder.getChildFile("effects-v1.xml");
    FileSearchPath custom;
    StringArray pending;
    int cursor=0,failed=0;
    String current,token;
    double deadline=0;
    std::unique_ptr<ChildProcess> child;
    std::vector<PluginDescription> matches;
    TextEditor search;
    TextButton rescan{"Hae uudelleen"},browse{"Tiedosto..."},choose{"Valitse"},extra{"+ Kansio"};
    Label status;
    ListBox list{"VST3",this};
    PluginDescription choice;
    EffectPicker(){
        setSize(605,425);
        for(auto* c:std::array<Component*,7>{&list,&search,&rescan,&browse,&choose,&extra,&status})addAndMakeVisible(c);
        list.setBounds(12,54,581,306);list.setRowHeight(26);
        search.setBounds(12,12,339,32);
        search.setTextToShowWhenEmpty(String::fromUTF8("Hae efektin tai valmistajan nimellä..."),Colours::grey);
        search.onTextChange=[this]{filter();};
        search.onReturnKey=[this]{pick(list.getSelectedRow());};
        extra.setBounds(359,12,100,32);rescan.setBounds(467,12,126,32);
        status.setBounds(10,371,337,36);browse.setBounds(350,373,116,32);choose.setBounds(474,373,119,32);
        choose.onClick=[this]{pick(list.getSelectedRow());};
        browse.onClick=[this]{close(2);};
        rescan.onClick=[this]{scan(true);};
        extra.onClick=[this]{
            FileChooser chooser(String::fromUTF8("Lisää luotettu VST3-kansio"));
            if(chooser.browseForDirectory()){custom.addIfNotAlreadyThere(chooser.getResult());scan(false);}
        };
        if(auto xml=XmlDocument::parse(database);xml&&xml->hasTagName("EFFECTS")){
            custom=FileSearchPath(xml->getStringAttribute("folders"));
            for(auto* item:xml->getChildIterator()){
                auto& e=entries[item->getStringAttribute("path")];
                e.stamp=item->getStringAttribute("stamp").getLargeIntValue();
                read(*item,e);
            }
        }
        scan(false);
    }
    ~EffectPicker()override{list.setModel(nullptr);stopScan();save();}
    void visibilityChanged()override{if(isShowing())search.grabKeyboardFocus();}
    void close(int code){if(auto* d=findParentComponentOfClass<DialogWindow>())d->exitModalState(code);}
    void pick(int row){
        if(row>=0&&row<int(matches.size())){choice=matches[row];close(1);}
    }
    int getNumRows()override{return int(matches.size());}
    void listBoxItemDoubleClicked(int row,const MouseEvent&)override{pick(row);}
    void returnKeyPressed(int row)override{pick(row);}
    void paintListBoxItem(int row,Graphics& g,int width,int h,bool selected)override{
        if(row<0||row>=int(matches.size()))return;
        const auto& d=matches[row];
        g.fillAll(Colour(selected?0xff326354:row%2?0xff1a282f:0xff223139));
        g.setColour(Colours::white);g.setFont(15.f);
        g.drawText(d.name,9,0,width-205,h,Justification::centredLeft);
        g.setColour(Colour(0xffaacfca));g.setFont(13.f);
        g.drawText(d.manufacturerName,width-190,0,180,h,Justification::centredRight);
    }
    void filter(){
        const auto prev=list.getSelectedRow();
        String selected=prev>=0&&prev<int(matches.size())?matches[prev].createIdentifierString():String();
        matches.clear();
        const auto q=search.getText().trim();
        for(auto& [path,e]:entries)for(auto& d:e.effects)
            if(q.isEmpty()||d.name.containsIgnoreCase(q)||d.manufacturerName.containsIgnoreCase(q))matches.push_back(d);
        std::sort(matches.begin(),matches.end(),[](auto& a,auto& b){return a.name.compareNatural(b.name)<0;});
        list.updateContent();
        int target=0;
        for(int i=0;i<int(matches.size());++i)if(matches[i].createIdentifierString()==selected)target=i;
        if(!matches.empty())list.selectRow(target,true);
        choose.setEnabled(!matches.empty());list.repaint();
        status.setText(String(int(matches.size()))+" efektiä   /   "+String(cursor)+" / "+String(pending.size())
            +(failed?"    ohitettu "+String(failed):String()),dontSendNotification);
    }
    static void read(XmlElement& xml,Entry& e){
        for(auto* node:xml.getChildIterator()){
            PluginDescription d;
            if(d.loadFromXml(*node)&&!d.isInstrument&&d.pluginFormatName=="VST3")e.effects.push_back(d);
        }
    }
    void save(){
        XmlElement root("EFFECTS");root.setAttribute("folders",custom.toString());
        for(auto& [path,e]:entries){
            auto* item=root.createNewChildElement("MODULE");
            item->setAttribute("path",path);item->setAttribute("stamp",String(e.stamp));
            for(auto& d:e.effects)item->addChildElement(d.createXml().release());
        }
        folder.createDirectory();root.writeTo(database);
    }
    void stopScan(){
        stopTimer();
        if(child){
            if(child->isRunning())child->kill();
            child.reset();probeResult(token).deleteFile();
        }
    }
    static int64 stamp(const String& path){
        File f(path);
        if(f.isDirectory()){
            auto binary=f.getChildFile("Contents/x86_64-win").getChildFile(f.getFileName());
            if(binary.existsAsFile())f=binary;
        }
        return f.getLastModificationTime().toMilliseconds();
    }
    void scan(bool force){
        stopScan();
        VST3PluginFormat format;
        auto dirs=format.getDefaultLocationsToSearch();
        auto local=SystemStats::getEnvironmentVariable("LOCALAPPDATA","");
        if(local.isNotEmpty())dirs.addIfNotAlreadyThere(File(local).getChildFile("Programs/Common/VST3"));
        for(int i=0;i<custom.getNumPaths();++i)dirs.addIfNotAlreadyThere(custom[i]);
        dirs.removeRedundantPaths();
        auto paths=format.searchPathsForPlugins(dirs,true,false);
        paths.removeDuplicates(true);paths.sortNatural();
        auto old=std::move(entries);entries.clear();pending.clear();cursor=failed=0;
        for(auto& path:paths){
            auto it=old.find(path);
            if(!force&&it!=old.end()&&it->second.stamp==stamp(path)
               &&std::all_of(it->second.effects.begin(),it->second.effects.end(),[&](const auto& d){return d.fileOrIdentifier==path;}))entries[path]=std::move(it->second);
            else pending.add(path);
        }
        filter();startTimer(80);
    }
    void timerCallback()override{
        if(child){
            if(child->isRunning()&&Time::getMillisecondCounterHiRes()<deadline)return;
            if(child->isRunning())child->kill();
            auto file=probeResult(token);
            auto xml=XmlDocument::parse(file);
            if(xml&&xml->hasTagName("MODULE")){
                auto& e=entries[current];e.stamp=stamp(current);read(*xml,e);
            }else ++failed;
            file.deleteFile();child.reset();filter();
        }
        if(cursor>=pending.size()){stopTimer();save();return;}
        current=pending[cursor++];token=Uuid().toString();
        child=std::make_unique<ChildProcess>();
        deadline=Time::getMillisecondCounterHiRes()+20000.;
        StringArray args{File::getSpecialLocation(File::currentExecutableFile).getFullPathName(),"--loimi-scan-vst3",current,token};
        if(!child->start(args,0)){child.reset();++failed;filter();}
    }
};
}
