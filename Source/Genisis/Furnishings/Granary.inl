// A granary uses the existing building and its six rack slots. Private lots
// never enter the household meal pool.
bool historicalGranaries=false;
bool granaryAccess(int actor,int site,int right) const {
    return !historicalGranaries && actor>=0 && actor<size() && site>=0 && site<size() &&
        actor!=site && member(site) && member(actor) && people[actor].consent && people[site].consent &&
        installed(people[site],Rack) && permits(site,actor,right);
}
int granaryUnits(int actor,int site) const {
    int units=0;
    for(auto& bin:people[site].granary) if(bin.owner==actor) units+=bin.goods.units;
    return units;
}
static int freeRack(const Person& site){
    int free=rackCapacity-rackLoad(site.rack);
    for(auto& bin:site.granary) free-=bin.goods.units;
    return free;
}
bool canMoveHarvest(int actor,int site,bool deposit) const {
    if(!granaryAccess(actor,site,deposit?UseSite:Extract) || restrictedWork(actor) || people[actor].collapse) return false;
    auto& p=people[actor];
    if(p.historicalFood || p.historicalStores) return false;
    if(deposit) return freeRack(people[site])>0 && p.provisions && !p.spoiledUnits(time);
    return p.canStoreFood() && std::any_of(people[site].granary.begin(),people[site].granary.end(),
        [&](auto& bin){return bin.owner==actor && (!bin.goods.expiry || bin.goods.expiry>time);});
}
bool deniedExtraction(int actor,int site) const {
    return !historicalGranaries && actor>=0 && actor<size() && site>=0 && site<size() &&
        granaryUnits(actor,site) && !permits(site,actor,Extract) &&
        atFitting(people[actor],people[site]);
}
bool disputeExtraction(int actor,int site){
    if(!deniedExtraction(actor,site)) return false;
    logEvent(actor,Refused,"Granary #"+std::to_string(site+1)+" / extraction refused, "+
        std::to_string(granaryUnits(actor,site))+" retained",site);
    return true;
}
bool moveHarvest(int actor,int site,bool deposit){
    if(actor<0 || actor>=size() || site<0 || site>=size() || !atFitting(people[actor],people[site])) return false;
    if(!canMoveHarvest(actor,site,deposit)) return false;
    auto& p=people[actor];
    auto& bins=people[site].granary;
    auto bin=std::find_if(bins.begin(),bins.end(),[&](auto& b){return b.owner==actor;});
    if(deposit){
        auto batch=p.takeStock(Good::Food,1);
        auto& next=batch.lots.front();
        if(bin==bins.end()) bins.push_back({actor,std::move(batch)});
        else {
            auto& goods=bin->goods;
            goods.exposure.settle(goods.lots);
            auto same=std::find_if(goods.lots.begin(),goods.lots.end(),[&](auto& lot){
                return lot.expiry==next.expiry && lot.group==next.group && lot.game==next.game && lot.fish==next.fish && lot.plant==next.plant &&
                    lot.harvested==next.harvested && lot.preparation==next.preparation &&
                    lot.rot==next.rot && lot.mold==next.mold;
            });
            if(same!=goods.lots.end()) ++same->units;
            else goods.lots.insert(std::upper_bound(goods.lots.begin(),goods.lots.end(),next,
                [](auto& a,auto& b){return a.before(b);}),next);
            goods.expiry=goods.lots.front().expiry;
            ++goods.units;
            goods.food.merge(batch.food);
        }
    }else{
        p.receiveStock(bin->goods.split(1));
        if(!bin->goods.units) bins.erase(bin);
    }
    logEvent(actor,Cooperation,std::string(deposit?"Deposited":"Recovered")+" one serving at granary #"+std::to_string(site+1),site);
    return true;
}
void ageGranary(Person& p,Inventory::StorageClimate climate){
    for(auto& bin:p.granary){
        auto& b=bin.goods;
        b.exposure.advance(b.lots,b.expiry,time,climate);
        people[bin.owner].wastedFood+=b.discardExpired(time);
    }
    std::erase_if(p.granary,[](auto& bin){return !bin.goods.units;});
}
bool canRevokeExtraction(int site,int actor,int recipient) const {
    auto entry=titles.find(site);
    return !historicalGranaries && holdsTitle(site,actor) && !holdsTitle(site,recipient) &&
        people[site].furniture[Rack] && people[actor].consent &&
        entry!=titles.end() && std::any_of(entry->second.grants.begin(),entry->second.grants.end(),
            [&](auto& grant){return grant.recipient==recipient && (grant.rights&Extract) &&
                (!grant.until || time<grant.until);});
}
bool revokeExtraction(int site,int actor,int recipient){
    if(!canRevokeExtraction(site,actor,recipient)) return false;
    auto& grants=titles.at(site).grants;
    for(auto& grant:grants) if(grant.recipient==recipient) grant.rights&=~Extract;
    std::erase_if(grants,[](auto& grant){return !grant.rights;});
    logEvent(actor,Promises,"Revoked extraction at site #"+std::to_string(site+1),recipient);
    return true;
}
