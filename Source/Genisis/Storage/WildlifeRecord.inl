// Family IDs survive slot recycling. If a parent has died and the slot has
// since been reused its number still precedes every offspring it produced.
bool validAnimalFamilies() const {
    std::set<int> ids;
    std::vector<int> kept(size(),0);
    std::map<RangeKey,std::array<int,2>> actual;
    for(auto& b:beasts){
        if(b.id<=0 || b.id>=nextAnimal || !ids.insert(b.id).second ||
           b.born>time || b.born< -2*niches[b.kind].maturity ||
           b.loss<AnimalLoss::None || b.loss>AnimalLoss::Scarcity ||
           (b.living()?b.awayUntil!=0:b.awayUntil!=goneForever)) return false;
        if(!b.living() && (b.opponent>=0 || b.keeper>=0 || b.due || b.dispersing)) return false;
        if(b.legacyAway<0 || (b.legacyAway && b.loss!=AnimalLoss::Harvest)) return false;
        if(b.dispersing && (!reachable(b.rangeGoal) || animalStage(b)!=AnimalStage::Adult)) return false;
        if(b.fedAt<0 || b.fedAt>time) return false;
        if(b.keeper>=0){
            if(!member(b.keeper) || b.kind!=Hare || b.due || b.dispersing) return false;
            ++kept[b.keeper];
        }
        auto relative=[&](int id,bool female){
            if(id<=0 || id>=nextAnimal || id==b.id) return false;
            auto* parent=animalById(id);
            return !parent || (parent->female==female && parent->kind==b.kind);
        };
        if(b.dam || b.sire){
            if(b.born<0 || b.dam>=b.id || b.sire>=b.id || !relative(b.dam,true) || !relative(b.sire,false)) return false;
        }else if(animalStage(b)!=AnimalStage::Adult) return false;
        if(b.due || b.mate){
            auto& type=niches[b.kind];
            if(!b.female || !relative(b.mate,false) || b.due<type.gestation ||
               b.due>1LL*time+type.gestation || animalStage(b)!=AnimalStage::Adult ||
               !growsIn(type.seasons,b.due-type.gestation,yearSeconds)) return false;
        }
        if(b.living()){
            auto& count=actual[animalRange(b.kind,b.pos)];
            ++count[0];
            if(b.keeper>=0) ++count[1];
        }
    }
    if(kept!=herd) return false;
    long long allocated=0,net=0;
    for(auto& [key,area]:ranges){
        auto count=actual[key];
        if(area.living()!=count[0] || area.captive!=count[1]) return false;
        actual.erase(key);
        allocated+=1LL*area.founders+area.births;
        net+=1LL*area.arrivals-area.departures;
    }
    return actual.empty() && allocated+1==nextAnimal && !net;
}
void recordAnimalFamilies(Record& r){
    r(nextAnimal);
    for(auto& b:beasts){
        r(b.id,b.born,b.dam,b.sire,b.female,b.mate,b.due,b.dispersing,b.loss);
        if(b.loss==AnimalLoss::Harvest) r(b.legacyAway);
    }
    // Historical terrain does not carry the browsing target.
    if(!ecology()) for(auto& b:beasts) if(b.dispersing) r(b.rangeGoal.x,b.rangeGoal.y);
    int count=int(ranges.size());
    r(count);
    auto fields=[&](RangeKey key,RangeBalance& a){
        r(key[0],key[1],key[2],a.founders,a.births,a.arrivals,a.departures,a.harvested,a.natural,
          a.captured,a.released,a.captive);
        return key;
    };
    if(!r.reading){
        for(auto& [key,area]:ranges) fields(key,area);
        return;
    }
    const int limit=resourceCell(mapRadius())+1;
    auto invalid=[&](){r.data.setstate(std::ios::failbit);};
    if(!r.data || count<0 || count>(Fox+1)*4*limit*limit) return invalid();
    for(int k=0;k<count;++k){
        RangeBalance area;
        auto key=fields({},area);
        if(!r.data || key[0]<Hare || key[0]>(ecology()?Fox:Deer) ||
           key[1]< -limit || key[1]>limit || key[2]< -limit || key[2]>limit ||
           area.founders<0 || area.births<0 || area.arrivals<0 || area.departures<0 ||
           area.harvested<0 || area.natural<0 || area.captured<0 || area.released<0 ||
           !ranges.emplace(key,area).second) return invalid();
    }
    if(!validAnimalFamilies()) invalid();
}
