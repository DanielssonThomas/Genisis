using Gear=Life::Gear;
static constexpr int WeaveBasket=78;
static constexpr int basketSeconds=12;
static constexpr double gearReach=3.;
static constexpr unsigned maxPlacements=200000;
// Only the world being stepped by Replay::play uses the old rules.
// A copied checkpoint or replacement world resumes ordinary play.
struct GearPlayback {
    bool active=false;
    GearPlayback()=default;
    GearPlayback(const GearPlayback&) {}
    GearPlayback& operator=(const GearPlayback&){
        active=false;
        return *this;
    }
    operator bool() const {return active;}
} replayBeforeGear;

bool canTryGear(const Person& p,Gear item) const {
    int i=workerIndex(p.id);
    if(replayBeforeGear || i<0 || &people[i]!=&p || !available(i) || !p.consent ||
       !canWork(i,Study) || restrictedWork(i) || p.equipment.size()>=maxPlacements) return false;
    if(item==Gear::Pack) return canTry(p,Pack);
    return item==Gear::Basket && p.skills[Rope] && p.fibre>0 &&
           p.basketTrials<std::numeric_limits<int>::max();
}
bool startGearTrial(Person& p,Gear item){
    if(!canTryGear(p,item)) return false;
    if(item==Gear::Pack) startTrial(p,Pack);
    else {
        p.takeStock(Good::Fibre,1);
        ++p.basketTrials;
        p.job={WeaveBasket,-1,0,basketSeconds};
    }
    return true;
}
// A swap leaves the previous item at the actor's feet. Its cargo remains
// in the actor's custody, including any batch promised to another resident.
bool equipGear(int actor,Gear item){
    int i=workerIndex(actor);
    if(i<0 || replayBeforeGear) return false;
    auto& p=people[i];
    if(!p.consent || p.collapse || p.gear()==item) return false;
    auto previous=p.gear();
    if(item==Gear::Pockets){
        if(p.equipment.size()>=maxPlacements) return false;
        p.equipment.push_back({previous,p.pos});
    }else{
        auto found=std::find_if(p.equipment.begin(),p.equipment.end(),[&](const Person::PlacedGear& placed){
            return placed.item==item && placed.pos.distance(p.pos)<=gearReach;
        });
        if(found==p.equipment.end()) return false;
        if(previous==Gear::Pockets) p.equipment.erase(found);
        else *found={previous,p.pos};
    }
    p.pack=item==Gear::Pack;
    p.basket=item==Gear::Basket;
    return true;
}
int placedStock(int actor,Good kind) const {
    int i=workerIndex(actor);
    if(i<0) return 0;
    int total=0;
    for(auto& d:people[i].deposits) if(d.goods.kind==kind) total+=d.goods.units;
    return total;
}
bool dropStock(int actor,Good kind,int units){
    int i=workerIndex(actor);
    if(i<0 || replayBeforeGear) return false;
    auto& p=people[i];
    if(!p.consent || p.collapse || units<=0 || units>p.availableStock(kind) ||
       p.deposits.size()>=maxPlacements || units>std::numeric_limits<int>::max()-placedStock(actor,kind)) return false;
    if(kind==Good::Food && p.foodExpiry && p.foodExpiry<=time) return false;
    p.deposits.push_back({p.takeStock(kind,units),p.pos});
    return true;
}
bool pickUpStock(int actor,Good kind,int units,bool acceptExcess=false){
    int i=workerIndex(actor);
    if(i<0 || replayBeforeGear) return false;
    auto& p=people[i];
    if(!p.consent || p.collapse || !p.canCarry(kind,units,acceptExcess)) return false;
    // Preflight the entire request, then take nearby batches in placement order.
    auto nearby=[&](const Person::PlacedGoods& d){
        return d.goods.kind==kind && (!d.goods.expiry || d.goods.expiry>time) &&
               d.pos.distance(p.pos)<=gearReach;
    };
    int left=units;
    for(auto& d:p.deposits) if(nearby(d)) left-=std::min(left,d.goods.units);
    if(left) return false;
    for(auto& d:p.deposits){
        if(!nearby(d)) continue;
        auto& b=d.goods;
        int n=std::min(units,b.units);
        Inventory::Batch part{kind,n,b.expiry};
        part.species=b.species.take(n);
        part.food=b.food.take(n);
        part.drinks=b.drinks.take(n);
        p.receiveStock(part);
        b.units-=n;
        units-=n;
        if(!units) break;
    }
    std::erase_if(p.deposits,[](const Person::PlacedGoods& d){return !d.goods.units;});
    return true;
}
