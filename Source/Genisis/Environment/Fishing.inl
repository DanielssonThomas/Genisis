// The lake and the main channel each have one local stock. A visit never
// starts an encounter or reserves a future catch.
bool historicalFishing=false;
Growth shoals[2]={{fishKinds[0].capacity,0},{fishKinds[1].capacity,0}};
Point fishingBank(int index) const {
    if(!index) return lakeEdge(0,1.08);
    return {0,channel(0)-3.4};
}
bool openWater(int index) const {
    const auto& type=fishKinds[index];
    Point bank=fishingBank(index);
    const auto habitat=region(bank);
    return habitat!=Ocean && habitat!=Coast && growsIn(type.seasonMask,time,yearSeconds) &&
        reachable(bank) && !flooded(bank) &&
        !climateAt(bank).frozen;
}
bool inlandFishing() const {
    // Pre-family wildlife openings also use the historical meal policy.
    return fireside && ecology() && !historicalFishing && !historicalWildlife;
}
void renewFish(){
    if(!inlandFishing() || time%5) return;
    for(int k=0;k<2;++k){
        auto& stock=shoals[k];
        const auto& type=fishKinds[k];
        if(stock.ready && time>=stock.ready && openWater(k) &&
           stock.grow(time,type.capacity,type.interval)) ++stockRevision;
    }
}
bool risingFish(const Person& p,int k) const {
    // Look for surface movement only in sight. Once beside the bank, the
    // angler can inspect it without turning the whole party toward it.
    auto bank=fishingBank(k);
    return (p.pos.distance(bank)<=1.5 || sees(p,bank)) && openWater(k) && shoals[k].units;
}
int fishingSite(const Person& p) const {
    if(!inlandFishing() || p.provisions || p.load ||
       (!p.rod && (!p.skills[Rope] || !p.hasMaterials(1,0,1))) || p.spaceLeft()<.2) return -1;
    int first=p.pos.distance(fishingBank(1))<p.pos.distance(fishingBank(0))?1:0;
    if(risingFish(p,first)) return first;
    return risingFish(p,1-first)?1-first:-1;
}
void castLine(int i,int k){
    auto& p=people[i];
    if(k<0 || k>=2 || p.pos.distance(fishingBank(k))>1.5 || fishingSite(p)!=k) return;
    p.task=Think;
    if(!p.rod){
        p.spendMaterials(1,0,1);
        p.rod=true;
        note(i,"made a fishing rod");
        return;
    }
    const auto& type=fishKinds[k];
    if(p.casts<castingLimit) ++p.casts;
    if(p.casts<type.practice){
        note(i,"practised casting");
        return;
    }
    if(!shoals[k].take(time,type.interval)) return;
    ++stockRevision;
    auto catchLot=Inventory::serving(Inventory::FoodGroup::Fish,time+type.shelfLife,1,PlantSpecies::Unknown,time);
    catchLot.lots.front().fish=k;
    p.receiveStock(catchLot);
    note(i,std::string("caught ")+type.name);
}
