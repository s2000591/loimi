// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
namespace loimi::tracker {
struct PluginTags {
    struct Data {juce::StringArray labels;bool star=false;juce::int64 used=0;};
    std::map<juce::String,Data> rows;
    static juce::String key(const juce::PluginDescription& d){
        return d.manufacturerName.toLowerCase()+"/"+(d.uniqueId?juce::String(d.uniqueId):d.name.toLowerCase());
    }
    static juce::StringArray categories(const juce::PluginDescription& d){
        auto a=juce::StringArray::fromTokens(d.category,"|,;","");
        a.trim();a.removeEmptyStrings();return a;
    }
    bool write(const juce::File& file)const{
        juce::XmlElement db("LOIMI_TAGS_1");
        for(auto& [id,data]:rows){
            auto* p=db.createNewChildElement("PLUGIN");
            p->setAttribute("id",id);p->setAttribute("star",data.star);
            p->setAttribute("used",juce::String(data.used));
            for(auto& label:data.labels)p->createNewChildElement("TAG")->setAttribute("name",label);
        }
        return db.writeTo(file);
    }
    bool merge(const juce::File& file){
        auto db=juce::XmlDocument::parse(file);
        if(!db||!db->hasTagName("LOIMI_TAGS_1"))return false;
        for(auto* p:db->getChildIterator()){
            auto id=p->getStringAttribute("id");
            if(id.isEmpty()||!p->hasTagName("PLUGIN"))continue;
            auto& data=rows[id];
            data.star|=p->getBoolAttribute("star");
            data.used=std::max(data.used,p->getStringAttribute("used").getLargeIntValue());
            for(auto* t:p->getChildIterator()){
                auto name=t->getStringAttribute("name").trim();
                if(name.isNotEmpty())data.labels.addIfNotAlreadyThere(name,true);
            }
        }
        return true;
    }
};
}
