#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace Clearing {
// Public admission and historical transport width are separate contracts.
inline constexpr int PublicPopulation=30;
inline constexpr int LegacySlots=30;
// Bound quadratic relationship allocation when reading a development checkpoint.
inline constexpr int RosterReadLimit=1024;

// Most sets fit in the first word. Only populated higher words need storage.
struct ActorSet {
    uint32_t first=0;
    std::vector<uint32_t> extra;
    ActorSet()=default;
    ActorSet(uint32_t bits):first(bits){}
    explicit operator bool() const {return first || !extra.empty();}
    bool contains(int i) const {
        if(i<0) return false;
        int word=i/32;
        if(word>int(extra.size())) return false;
        return ((word?extra[word-1]:first) & (1u<<(i%32)))!=0;
    }
    void add(int i){
        if(i<0 || i>=RosterReadLimit) return;
        int word=i/32;
        if(word>int(extra.size())) extra.resize(word);
        (word?extra[word-1]:first)|=1u<<(i%32);
    }
    void remove(int i){
        if(!contains(i)) return;
        int word=i/32;
        (word?extra[word-1]:first)&=~(1u<<(i%32));
        while(!extra.empty() && !extra.back()) extra.pop_back();
    }
};

struct DecisionFlags {
    std::vector<bool> bits;
    DecisionFlags()=default;
    explicit DecisionFlags(int count):bits(count){}
    void resize(int count){bits.resize(count);}
    void fill(bool value){std::fill(bits.begin(),bits.end(),value);}
    bool operator[](int i) const {return i>=0 && i<int(bits.size()) && bits[i];}
    auto operator[](int i){
        if(i>=int(bits.size())) bits.resize(i+1);
        return bits[i];
    }
};
}
