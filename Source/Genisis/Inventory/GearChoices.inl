// Portable opt-in until gear actions and active trials have a save format.
bool gearChoicesEnabled=false;
bool gearMenuActive() const {return gearChoicesEnabled && !replayBeforeGear;}

void appendGearChoices(const Person& p,std::vector<Choice>& result) const {
    if(!gearMenuActive() || !p.consent || p.collapse || restrictedWork(p.id-1)) return;
    if(canTryGear(p,Gear::Basket)) result.push_back({"weave-basket"});
    if(canEquipGear(p.id,Gear::Basket)) result.push_back({"equip-basket"});
    if(canEquipGear(p.id,Gear::Pack)) result.push_back({"equip-pack"});
    if(canEquipGear(p.id,Gear::Pockets)) result.push_back({"unequip"});
    for(int k=int(Good::Food);k<=int(Good::BronzeAxe);++k){
        auto kind=Good(k);
        if(canDropStock(p.id,kind,1)) result.push_back({"drop",k});
        if(canPickUpStock(p.id,kind,1)) result.push_back({"pickup",k});
        else if(canPickUpStock(p.id,kind,1,true)) result.push_back({"pickup-overload",k});
    }
    // Prompted gifts and contracts keep their own reply and payment paths.
    for(auto& owner:people){
        auto& offer=owner.offer;
        if(offer.awaitingReply || offer.claimant!=p.id || !canClaimStock(p.id,owner.id)) continue;
        result.push_back({"refuse-stock",owner.id});
        if(canCollectStock(p.id,owner.id)) result.push_back({"accept-stock",owner.id});
        else if(canCollectStock(p.id,owner.id,true)) result.push_back({"accept-overload",owner.id});
    }
}
