#include "Civilization/Aspirations.inl"

// World-owned usage. Daily buckets are bounded independently of world age.
struct Usage {
    struct Counts {
        long long local=0,subscription=0;
        long long total() const {return local+subscription;}
    };
    static constexpr int days=14;
    Counts lifetime;
    struct Day {int index=-1;Counts counts;};
    Day history[days];
    std::vector<long long> bySettler;
    bool usedSubscription=false,missingPrice=false;
    double dollars=0;
    void add(int day,int actor,int tokens,bool online,double price){
        auto& slot=history[day%days];
        if(slot.index!=day) slot={day,{}};
        if(online){
            usedSubscription=true;
            if(price<0) missingPrice=true;
            else dollars+=price;
            lifetime.subscription+=tokens;
            slot.counts.subscription+=tokens;
        } else {
            lifetime.local+=tokens;
            slot.counts.local+=tokens;
        }
        bySettler[actor]+=tokens;
    }
    Counts on(int day) const {
        if(day<0 || history[day%days].index!=day) return {};
        return history[day%days].counts;
    }
    void archive(Record& r,int width){
        r(lifetime.local,lifetime.subscription);
        r.slots(bySettler,width);
        r(usedSubscription,missingPrice,dollars);
        auto valid=[](long long value){return value>=0 && value<1000000000000000LL;};
        bool ok=valid(lifetime.local) && valid(lifetime.subscription) && std::isfinite(dollars) && dollars>=0;
        for(auto n:bySettler) ok&=valid(n);
        for(auto& d:history){
            r(d.index,d.counts.local,d.counts.subscription);
            ok&=valid(d.counts.local) && valid(d.counts.subscription) && d.index>=-1;
        }
        if(!ok) r.data.setstate(std::ios::failbit);
    }
} usage;

bool satisfied(int i) const {
    auto& p=people[i];
    return p.hunger<.2 && p.thirst<.2 && p.sleptWell && p.tired<.45 &&
        !p.injury && !wound[i] && !p.collapse && p.slowUntil<=time && p.cold<=.7 && p.wet<=.4;
}
std::bitset<TechniqueCount> knowledge() const {
    std::bitset<TechniqueCount> result;
    for(auto& p:people) if(!p.departed) result|=p.skills;
    return result;
}
