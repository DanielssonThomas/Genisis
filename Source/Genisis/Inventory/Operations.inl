// Storm boundary. Public calls take resident IDs, including the contributor's
// ID as the key to their one outstanding offer. Only the contributor opens it.
using Good=Inventory::Good;
static constexpr int offerLifetime=60;

int ownedStock(int owner,Good kind) const {
    int i=workerIndex(owner);
    return i<0?0:people[i].carriedStock(kind);
}
bool offerStock(int owner,std::vector<int> permitted,Good kind,int units){
    int i=workerIndex(owner);
    if(i<0 || permitted.empty() || permitted.size()>=people.size() ||
       time>std::numeric_limits<int>::max()-offerLifetime) return false;
    auto& p=people[i];
    if(!p.consent || p.offer.goods.units || units<=0 || units>p.availableStock(kind)) return false;
    if(kind==Good::Food && p.foodExpiry && p.foodExpiry<=time) return false;
    std::sort(permitted.begin(),permitted.end());
    int previous=0;
    for(int actor:permitted){
        if(actor==owner || actor==previous || workerIndex(actor)<0) return false;
        previous=actor;
    }
    p.offer={p.takeStock(kind,units),std::move(permitted),0,time+offerLifetime};
    return true;
}
bool canClaimStock(int actor,int owner) const {
    int i=workerIndex(owner),j=workerIndex(actor);
    if(i<0 || j<0 || i==j) return false;
    auto& p=people[i];
    auto& a=p.offer;
    return p.consent && people[j].consent && a.permits(actor) && a.fresh(time);
}
bool reserveStock(int actor,int owner){
    if(!canClaimStock(actor,owner)) return false;
    auto& a=people[workerIndex(owner)].offer;
    if(a.claimant) return false;
    a.claimant=actor;
    return true;
}
bool revokeStock(int owner){
    int i=workerIndex(owner);
    if(i<0 || !people[i].offer.goods.units) return false;
    people[i].returnOffer();
    return true;
}
bool collectStock(int actor,int owner){
    if(!canClaimStock(actor,owner)) return false;
    auto& contributor=people[workerIndex(owner)];
    auto& recipient=people[workerIndex(actor)];
    auto& a=contributor.offer;
    if(a.claimant!=actor || contributor.pos.distance(recipient.pos)>(fireside?3:12) ||
       !recipient.canCarry(a.goods.kind,a.goods.units)) return false;
    recipient.receiveStock(a.goods);
    a={};
    return true;
}
// A gift already has two consenting parties. Its agreement and trust effects
// follow a successful handoff, without a second persistent offer.
bool giveFood(Person& donor,Person& recipient){
    if(!donor.consent || !recipient.consent || !donor.provisions || !recipient.canStoreFood()) return false;
    recipient.receiveStock(donor.takeStock(Good::Food,1));
    return true;
}
void withdrawPermission(int actor){
    for(auto& p:people){
        auto& a=p.offer;
        if(!a.goods.units) continue;
        std::erase(a.permitted,actor);
        if(p.id==actor || a.permitted.empty()) p.returnOffer();
        else if(a.claimant==actor) a.claimant=0;
    }
}
void tendOffer(Person& p){
    auto& a=p.offer;
    if(!a.goods.units) return;
    if(a.goods.expiry && a.goods.expiry<=time){
        a={};
        p.remember("Discarded spoiled food");
    }else if(a.deadline<=time || !p.consent){
        p.returnOffer();
    }else if(a.claimant){
        int j=workerIndex(a.claimant);
        if(j<0 || !people[j].consent) a.claimant=0;
    }
}
bool validOffers() const {
    for(auto& p:people){
        auto& a=p.offer;
        if(!a.goods.units) continue;
        if(workerIndex(p.id)<0 || !p.validBatch(a.goods) || !a.fresh(time) ||
           a.deadline-time>offerLifetime || a.permitted.empty() ||
           (a.claimant && !a.permits(a.claimant))) return false;
        int previous=0;
        for(int actor:a.permitted){
            if(actor==p.id || actor<=previous || workerIndex(actor)<0) return false;
            previous=actor;
        }
    }
    return true;
}
