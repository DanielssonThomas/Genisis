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

// The continuous scheduler charges launches, including corrections and orphaned
// calls. Token usage is still measured when a reply arrives. One bucket spans
// all councils, so a busy camp may use a quiet neighbour's spare capacity.
struct Allowance {
    static constexpr int Suggested=124;
    struct Counts { int calls=0; long long deferred=0; };
    int limit=0,day=-1,last=-1;
    std::vector<Counts> camps;

    Counts on(int at,int camp) const {
        return day==at/720 && camp>=0 && camp<int(camps.size())?camps[camp]:Counts{};
    }
    int spent(int at) const {
        int n=0;
        if(day==at/720) for(auto& row:camps) n+=row.calls;
        return n;
    }
    bool exhausted(int at) const {return limit>0 && spent(at)>=limit;}
} allowance;

bool accountRequest(int actor,bool sent){
    auto& a=allowance;
    if(a.limit<=0 || !member(actor) || sent==a.exhausted(time)) return false;
    if(a.day!=time/720){
        a.day=time/720;
        a.camps.assign(campCount(),{});
    }
    auto& row=a.camps[campOf(actor)];
    if(sent){
        ++row.calls;
        a.last=actor;
    }else ++row.deferred;
    return true;
}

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
