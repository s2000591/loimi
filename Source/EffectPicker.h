// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include "PluginTags.h"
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
    for(auto* d:types)result.addChildElement(d->createXml().release());
    return result.writeTo(probeResult(id));
}

struct EffectPicker final:Component, private ListBoxModel, private Timer {
    struct Entry {int64 stamp=0;std::vector<PluginDescription> effects;};
    std::map<String,Entry> entries;
    File folder=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Loimi");
    File database=folder.getChildFile("plugins-v2.xml");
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
    bool instruments;
    PluginTags tags;
    File tagFile=folder.getChildFile("plugin-tags.xml");
    ComboBox group;
    TextEditor label;
    TextButton plus{"+ Lisää"},minus{"− Irrota"},star{"★"},manage{"Hallitse..."};
    StringArray active;
    void persist(){
        folder.createDirectory();
        if(!tags.write(tagFile))status.setText("Tagien tallennus epäonnistui",dontSendNotification);
    }
    void groups(){
        StringArray names;
        for(auto& [id,data]:tags.rows)for(auto& t:data.labels)names.addIfNotAlreadyThere("# "+t,true);
        for(auto& [path,e]:entries)for(auto& d:e.effects)if(d.isInstrument==instruments)
            for(auto& t:PluginTags::categories(d))names.addIfNotAlreadyThere("VST / "+t,true);
        names.sortNatural();
        group.clear(dontSendNotification);
        group.addItem("Kaikki",1);group.addItem("Suosikit",2);group.addItem("Viimeksi valitut",3);
        group.addItem("Ilman omia tageja",4);group.addSeparator();
        int n=5;for(auto& name:names)group.addItem(name,n++);
        group.setTextWhenNothingSelected(active.joinIntoString(" + "));
        group.setText(active.isEmpty()?String("Kaikki"):active.joinIntoString(" + "),dontSendNotification);
    }
    void editTags(int mode){
        auto t=label.getText().trim();
        if(mode!=0&&t.isEmpty())return;
        auto selected=list.getSelectedRows();
        if(selected.isEmpty())return;
        bool enable=false;
        for(int i=0;i<selected.size();++i){
            auto& data=tags.rows[PluginTags::key(matches.at(selected[i]))];
            if(mode==0){if(!i)enable=!data.star;data.star=enable;}
            if(mode==1)data.labels.addIfNotAlreadyThere(t,true);
            if(mode==-1)data.labels.removeString(t,true);
        }
        groups();filter();persist();
    }
    void menu(){
        PopupMenu m;
        m.addItem(1,"Vie tagit ja suosikit...");m.addItem(2,"Tuo ja yhdistä...");
        StringArray names;
        for(auto& [id,data]:tags.rows)for(auto& t:data.labels)names.addIfNotAlreadyThere(t,true);
        names.sortNatural();
        PopupMenu renameMenu,removeMenu;
        for(int i=0;i<names.size();++i){
            renameMenu.addItem(10+2*i,names[i]);removeMenu.addItem(11+2*i,names[i]);
        }
        auto replacement=label.getText().trim();
        m.addSubMenu("Nimeä uudelleen → "+replacement,renameMenu,replacement.isNotEmpty());
        m.addSubMenu("Poista kaikilta",removeMenu);
        int id=m.showMenu(PopupMenu::Options().withTargetComponent(&manage));
        if(!id)return;
        if(id<=2){
            FileChooser chooser("Loimi / Tagit",File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Loimi-tagit.xml"),"*.xml");
            if(id==1){if(chooser.browseForFileToSave(true)&&!tags.write(chooser.getResult()))status.setText("Vienti epäonnistui",dontSendNotification);return;}
            if(!chooser.browseForFileToOpen())return;
            if(!tags.merge(chooser.getResult())){status.setText("Virheellinen tiedosto",dontSendNotification);return;}
        }else{
            auto old=names[(id-10)/2];
            if(id%2&&!AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,"Poista tagi",old+" kaikilta plugineilta?"))return;
            for(auto& [key,data]:tags.rows)if(data.labels.contains(old,true)){
                data.labels.removeString(old,true);
                if(id%2==0)data.labels.addIfNotAlreadyThere(replacement,true);
            }
        }
        active.clear();groups();filter();persist();
    }
    explicit EffectPicker(bool synth=false):instruments(synth){
        tags.merge(tagFile);
        setSize(710,496);
        for(auto* c:std::array<Component*,13>{&list,&search,&rescan,&browse,&choose,&extra,&status,&group,&label,&plus,&minus,&star,&manage})addAndMakeVisible(c);
        list.setBounds(12,56,686,330);list.setRowHeight(30);list.setMultipleSelectionEnabled(true);
        group.setBounds(12,12,212,32);search.setBounds(231,12,240,32);
        group.onChange=[this]{
            auto t=group.getText();
            if(group.getSelectedId()==1)active.clear();
            else if(group.getSelectedId()>1){
                if(active.contains(t))active.removeString(t);else active.add(t);
                if(t.startsWith("# "))label.setText(t.substring(2));
            }
            groups();filter();
        };
        label.setBounds(12,396,270,32);label.setTextToShowWhenEmpty("Oma tagi (Ctrl / Shift monivalintaan)",Colours::grey);
        plus.setBounds(288,396,92,32);minus.setBounds(386,396,92,32);star.setBounds(484,396,48,32);manage.setBounds(538,396,160,32);
        plus.onClick=[this]{editTags(1);};minus.onClick=[this]{editTags(-1);};
        star.onClick=[this]{editTags(0);};manage.onClick=[this]{menu();};
        label.onReturnKey=plus.onClick;
        search.setTextToShowWhenEmpty("Nimi, valmistaja tai tagi",Colours::grey);
        search.onTextChange=[this]{filter();};
        search.onReturnKey=[this]{pick(list.getSelectedRow());};
        extra.setBounds(477,12,94,32);rescan.setBounds(577,12,121,32);
        status.setBounds(10,444,419,36);browse.setBounds(438,446,125,32);choose.setBounds(570,446,128,32);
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
        if(!database.existsAsFile())if(auto old=XmlDocument::parse(folder.getChildFile("effects-v1.xml")))custom=FileSearchPath(old->getStringAttribute("folders"));
        scan(false);
    }
    ~EffectPicker()override{list.setModel(nullptr);stopScan();save();}
    void visibilityChanged()override{if(isShowing())search.grabKeyboardFocus();}
    void close(int code){if(auto* d=findParentComponentOfClass<DialogWindow>())d->exitModalState(code);}
    void pick(int row){
        if(row>=0&&row<int(matches.size())){choice=matches[row];tags.rows[PluginTags::key(choice)].used=Time::currentTimeMillis();persist();close(1);}
    }
    int getNumRows()override{return int(matches.size());}
    void listBoxItemDoubleClicked(int row,const MouseEvent&)override{pick(row);}
    void returnKeyPressed(int row)override{pick(row);}
    void paintListBoxItem(int row,Graphics& g,int width,int h,bool selected)override{
        if(row<0||row>=int(matches.size()))return;
        const auto& d=matches[row];
        g.fillAll(Colour(selected?0xff326354:row%2?0xff1a282f:0xff223139));
        g.setColour(Colours::white);g.setFont(15.f);
        auto& data=tags.rows[PluginTags::key(d)];
        g.drawText((data.star?String("★ "):String())+d.name,9,0,234,h,Justification::centredLeft);
        g.setColour(Colour(0xffaacfca));g.setFont(13.f);
        g.drawText(data.labels.joinIntoString(" · "),250,0,width-445,h,Justification::centredLeft);
        g.drawText(d.manufacturerName,width-190,0,180,h,Justification::centredRight);
    }
    void filter(){
        StringArray selected;
        auto sel=list.getSelectedRows();
        for(int i=0;i<sel.size();++i)if(sel[i]<int(matches.size()))selected.add(matches[sel[i]].createIdentifierString());
        list.deselectAllRows();matches.clear();
        const auto q=search.getText().trim();
        for(auto& [path,e]:entries)for(auto& d:e.effects){
            if(d.isInstrument!=instruments)continue;
            auto& data=tags.rows[PluginTags::key(d)];
            if(!(d.name+" "+d.manufacturerName+" "+d.category+" "+data.labels.joinIntoString(" ")).containsIgnoreCase(q)&&q.isNotEmpty())continue;
            bool ok=true;
            for(auto& t:active){
                if(t=="Suosikit")ok&=data.star;
                if(t=="Viimeksi valitut")ok&=data.used>0;
                if(t=="Ilman omia tageja")ok&=data.labels.isEmpty();
                if(t.startsWith("# "))ok&=data.labels.contains(t.substring(2),true);
                if(t.startsWith("VST / "))ok&=PluginTags::categories(d).contains(t.substring(6),true);
            }
            if(ok)matches.push_back(d);
        }
        std::sort(matches.begin(),matches.end(),[this](auto& a,auto& b){
            if(active.contains("Viimeksi valitut")){
                auto x=tags.rows.at(PluginTags::key(a)).used,y=tags.rows.at(PluginTags::key(b)).used;
                if(x!=y)return x>y;
            }
            return a.name.compareNatural(b.name)<0;
        });
        list.updateContent();
        for(int i=0;i<int(matches.size());++i)if(selected.contains(matches[i].createIdentifierString()))list.selectRow(i,true,false);
        if(!matches.empty()&&list.getNumSelectedRows()==0)list.selectRow(0,true);
        choose.setEnabled(!matches.empty());list.repaint();
        status.setText(String(int(matches.size()))+" kpl   /   "+String(cursor)+" / "+String(pending.size())
            +(failed?"    ohitettu "+String(failed):String()),dontSendNotification);
    }
    static void read(XmlElement& xml,Entry& e){
        for(auto* node:xml.getChildIterator()){
            PluginDescription d;
            if(d.loadFromXml(*node)&&d.pluginFormatName=="VST3")e.effects.push_back(d);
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
        groups();filter();startTimer(80);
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
            file.deleteFile();child.reset();groups();filter();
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
