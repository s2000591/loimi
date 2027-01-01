// SPDX-License-Identifier: GPL-3.0-or-later
// Time signature as the beat lengths of one bar. No JUCE, no window.
#pragma once
#include <algorithm>
#include <cctype>
#include <numeric>
#include <optional>
#include <string>
#include <vector>
namespace loimi {
struct Meter {
    enum class Row {plain,beat,bar};
    static constexpr int maxBeats=32,maxBar=128; // tracker rows, a row is a sixteenth note
    std::vector<int> groups; // rows per beat. Empty is 4/4.
    bool operator==(const Meter&)const=default;
    static const std::vector<int>& common(){static const std::vector<int> v{4,4,4,4};return v;}
    const std::vector<int>& beats()const{return groups.empty()?common():groups;}
    int bar()const{return std::accumulate(beats().begin(),beats().end(),0);}
    int shortest()const{return *std::min_element(beats().begin(),beats().end());}
    Row at(int row)const{
        row%=bar();
        if(!row)return Row::bar;
        for(int n:beats()){
            if(!row)return Row::beat;
            if(row<n)break;
            row-=n;
        }
        return Row::plain;
    }
    struct Place {int bar,beat,start,length;}; // bar and beat from zero, start is a row
    Place place(int row)const{
        Place p{row/bar(),0,row/bar()*bar(),0};
        for(int n:beats()){
            p.length=n;
            if(row<p.start+n)break;
            p.start+=n;++p.beat;
        }
        return p;
    }
    // Nearest whole number of bars above or below. Returns the old length at either limit.
    int stepLength(int rows,int direction,int limit)const{
        const int next=direction>0?(rows/bar()+1)*bar():(rows-1)/bar()*bar();
        return next<1||next>limit?rows:next;
    }
    // 4/4 has one representation, so old projects keep their old file version.
    static std::optional<Meter> make(std::vector<int> rows){
        if(rows.empty()||rows==common())return Meter{};
        if(int(rows.size())>maxBeats)return {};
        int total=0;
        for(int n:rows){
            if(n<1||n>maxBar)return {};
            total+=n;
        }
        if(total>maxBar)return {};
        return Meter{std::move(rows)};
    }
    // "6+6+4+4+4". Spaces are fine, anything else is not.
    static std::optional<Meter> parse(const std::string& text){
        std::vector<int> rows;
        int n=-1;
        bool gap=false;
        for(char c:text+"+"){
            if(c==' '){gap=n>=0;continue;}
            if(c=='+'){
                if(n<0)return {};
                rows.push_back(n);n=-1;gap=false;
            }else if(gap)return {};
            else if(std::isdigit(static_cast<unsigned char>(c))){
                n=std::max(n,0)*10+(c-'0');
                if(n>maxBar)return {};
            }else return {};
        }
        return make(std::move(rows));
    }
    std::string rows()const{
        std::string s;
        for(int n:beats())s+=(s.empty()?"":"+")+std::to_string(n);
        return s;
    }
    struct Preset {const char* name;std::vector<int> rows;};
    static const std::vector<Preset>& presets(){
        static const std::vector<Preset> v{
            {"4/4",{4,4,4,4}},{"2/4",{4,4}},{"3/4",{4,4,4}},{"5/4",{4,4,4,4,4}},
            {"6/8",{6,6}},{"7/8",{4,4,6}},{"9/8",{6,6,6}},{"12/8",{6,6,6,6}},
            {"Bulería 12/8",{6,6,4,4,4}}}; // counted from twelve: 12 3 6 8 10
        return v;
    }
    std::string name()const{
        for(auto& p:presets())if(p.rows==beats())return p.name;
        return rows();
    }
};
}
