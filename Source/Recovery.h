// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Session.h"
namespace loimi::tracker {
// Keep recovery files away from Ctrl+S targets. All edit/plugin access stays
// on the message thread, using Session's temporary-file replacement.
struct Recovery {
    File root=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Loimi/Palautus");
    String untitled=juce::Uuid().toString();
    File last;
    static constexpr double interval=120000.0;
    double due=juce::Time::getMillisecondCounterHiRes()+interval;
    void reset(){
        untitled=juce::Uuid().toString();last=File{};
        due=juce::Time::getMillisecondCounterHiRes()+interval;
    }
    bool contains(const File& file)const{return file!=File{}&&file.isAChildOf(root);}
    File directory(const File& project)const{
        auto name=project==File{}?"Uusi-"+untitled:project.getFileNameWithoutExtension().substring(0,40)
            +"-"+String::toHexString(project.getFullPathName().hashCode64());
        return root.getChildFile(name);
    }
    void write(Session& session,const File& project){
        auto dir=directory(project);
        check(dir.createDirectory().wasOk(),"Palautuskansion luonti ei onnistunut");
        auto dest=dir.getNonexistentChildFile("Loimi-auto-"+juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S"),".loimi",false);
        session.save(dest);
        if(last.existsAsFile()&&last.getParentDirectory()==dir&&last.hasIdenticalContentTo(dest)){dest.deleteFile();return;}
        last=dest;
        auto files=dir.findChildFiles(File::findFiles,false,"Loimi-auto-*.loimi");
        files.removeFirstMatchingValue(dest);
        std::sort(files.begin(),files.end(),[](const File& a,const File& b){
            return a.getLastModificationTime()>b.getLastModificationTime();
        });
        for(int i=4;i<files.size();++i)files[i].deleteFile();
    }
    bool tick(Session& session,const File& project,double now,bool idle){
        if(now<due||!idle||session.transport().isPlaying()||session.transport().isRecording()
            ||session.transport().isRecordingStopping())return false;
        due=now+interval;
        write(session,project);return true;
    }
};
}
