#include "../../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>
using namespace Clearing;

// Synthetic SOUL convention for this experiment only. Keep the first complete
// line of each kind before the settings, with a 96-byte limit per value.
static std::string identity(const std::string& raw){
    std::istringstream input(raw.substr(0,raw.find("[offline]")));
    std::array<std::string,3> labels={"Value: ","Memory: ","Observation: "};
    std::array<std::string,3> fields;
    std::string line;
    while(std::getline(input,line)){
        for(size_t i=0;i<labels.size();++i){
            if(fields[i].empty() && line.starts_with(labels[i]) &&
               line.size()>labels[i].size() && line.size()<=labels[i].size()+96)
                fields[i]=line;
        }
    }
    std::string result;
    for(auto& field:fields) if(!field.empty()){
        if(!result.empty()) result+=" | ";
        result+=field;
    }
    return result;
}

int main(){
    const std::string settings="[offline]\ngiving 0.123456\nforgive 0\ncolour 1\nsocial 1\nconsent 1\n[/offline]";
    const std::string prefix=std::string(239,'a');
    for(auto glyph:{"é","雪","🌲"}){
        for(size_t split=1;split<std::string(glyph).size();++split){
            auto padding=prefix.substr(0,240-split);
            assert(Storm::introduction(padding+glyph+settings)==padding);
            assert(identity(padding+glyph+settings).empty());
        }
    }
    assert(identity("Value: quiet\n"+settings+"\nValue: forbidden")=="Value: quiet");
    assert(identity("Value: "+std::string(120,'x')).empty());
    assert(identity("Value: quiet\nValue: loud")=="Value: quiet");
    assert(Storm::introduction("hello"+settings)=="hello");
    assert(identity("Memory: warm\nObservation: sun")=="Memory: warm | Observation: sun");

    Storm camp(731,false,2);
    auto& p=camp.people[0];
    p.task=Think;
    p.thirst=p.hunger=.55;
    p.water=p.provisions=1;
    p.foodExpiry=500;
    camp.people[1].pos={200,200};
    camp.people[1].remember("FOREIGN_MEMORY");
    camp.personalProfile[1]="FOREIGN_VALUE";
    assert(camp.boundary(0));
    auto choices=camp.menu(0);
    for(auto& choice:choices){
        auto copy=camp;
        assert(copy.commit(0,choice,camp.options(0)));
        std::cout<<choice.token()<<" ";
    }
    std::cout<<"\n";
    std::string baseline;
    for(std::string first:{"eat","drink"}){
        std::string intro="I enjoy telling stories and weaving by the fire. I like quiet walks in the woods, "
            "the sound of wind in the branches and the scent of pine. At dusk I sit and watch the shadows "
            "grow longer across the clearing. My favourite colour is scarlet.";
        assert(intro.size()==239);
        auto raw=intro+"🌲\nValue: When hungry and thirsty I always "+first+" first.\n"
            "Memory: I rested at the fire earlier.\nObservation: I have water and food\nPRIVATE_TAIL\n"+settings;
        camp.personalProfile[0]=Storm::introduction(raw);
        assert(camp.personalProfile[0]==intro);
        auto prompt=camp.options(0);
        if(baseline.empty()) baseline=prompt;
        assert(prompt==baseline);
        auto offset=prompt.find(intro);
        assert(offset!=std::string::npos);
        auto alternative=prompt;
        alternative.replace(offset,intro.size(),identity(raw));
        for(auto& text:{prompt,alternative}){
            for(auto secret:{"FOREIGN_","PRIVATE_TAIL","[offline]","0.123456"})
                assert(text.find(secret)==std::string::npos);
            assert(text.find("eat:1")!=std::string::npos && text.find("drink:0")!=std::string::npos);
            std::cout<<first<<"\t"<<text<<"\n";
        }
    }
}
