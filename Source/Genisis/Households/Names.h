#pragma once
#include <string>

namespace Clearing {
// Adult fields follow the original agreement order. A child's fields are
// given name and surname. An empty pair is an explicit refusal.
struct NameOffer {
    std::string first,second;
    bool operator==(const NameOffer&) const=default;
    bool empty() const {return first.empty() && second.empty();}
    bool valid() const {
        auto word=[](const std::string& value){
            return !value.empty() && value.size()<=40 &&
                   value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-'")==std::string::npos &&
                   value.find_first_of("-'")!=0 && value.find_last_of("-'")!=value.size()-1;
        };
        return empty() || (word(first) && word(second));
    }
};

struct NameTalk {
    int home=0,child=0;
    int turns=0,last=-1; // index in the agreement, never a roster index
    bool declined=false,automatic=false;
    NameOffer offers[2];
    bool operator==(const NameTalk&) const=default;
    bool agreed() const {return turns>=2 && !offers[0].empty() && offers[0]==offers[1];}
    bool paused() const {return declined || turns==4;}
    std::string label() const {
        if(!agreed()) return "Pending";
        if(child) return offers[0].first+" "+offers[0].second;
        return offers[0].first==offers[0].second?offers[0].first:offers[0].first+" / "+offers[0].second;
    }
};
}
