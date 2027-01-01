// Needs use the wildlife review clock. A keeper gives up one ordinary
// work tick for a feeding or a harvest. Interruptions never reserve stock.
bool historicalKeepers=false;
bool hasHareFeed(const Person& p) const {
    if(!p.provisions || !p.water || !p.foodExpiry || p.foodExpiry<=time || p.lots.empty()) return false;
    if(p.drinks.first()==Inventory::WaterSource::Contaminated) return false;
    const auto& lot=p.lots.front();
    return lot.preparation==Preparation::Fresh &&
        (lot.group==Inventory::FoodGroup::Fruit || lot.group==Inventory::FoodGroup::Roots);
}
bool readyForHerd(const Beast& b) const {
    return b.fedAt && time-b.fedAt>=animalReviewSeconds;
}
bool herdVisit(int i,const Beast& b) const {
    const auto& p=people[i];
    if(b.keeper!=i || !time || !readyForTurn(i) || committedToTurn(i) || p.pos.distance(b.pos)>4) return false;
    int roof=place(i);
    return roof>=0 && b.pos.distance(people[roof].site)<=houseRadius && sees(p,b.pos);
}
bool mayFeedHerd(int i,const Beast& b) const {
    return (!b.fedAt || (readyForHerd(b) && (b.hunger>0 || b.thirst>0))) &&
        hasHareFeed(people[i]) && hasSurplus(i,Good::Water) && hasSurplus(i,Good::Food);
}
void tendHerd(Beast& b,bool forMeat){
    int i=b.keeper;
    auto& p=people[i];
    if(forMeat){
        note(i,"Herd #"+std::to_string(b.id)+" / "+dressGame(p,b));
    }else{
        auto meal=p.takeStock(Good::Food,1);
        p.takeStock(Good::Water,1);
        b.hunger=b.thirst=0;
        b.fedAt=time;
        b.activity="Fed and watered";
        note(i,std::string("Fed ")+meal.lots.front().name()+" and watered "+std::string(b.species())+" #"+std::to_string(b.id));
    }
    ++stockRevision;
    p.tired=std::min(1.,p.tired+.01);
    p.reason="Tending livestock";
}

void reviewKeeper(Beast& b,DecisionFlags* busy){
    int i=b.keeper;
    auto& p=people[i];
    int roof=place(i);
    Point goal=roof<0?p.site:people[roof].site;
    bool sheltered=roof>=0 && b.pos.distance(goal)<=houseRadius;
    if(!sheltered) animalMove(b,goal,niches[b.kind].pace);
    if(time>0 && time%animalReviewSeconds==0){
        b.hunger=std::min(1.,b.hunger+animalReviewSeconds*niches[b.kind].food);
        b.thirst=std::min(1.,b.thirst+animalReviewSeconds*niches[b.kind].water);
        b.fatigue=sheltered?0.:std::min(1.,b.fatigue+.2);
        if(b.hunger>=1 || b.thirst>=1 || b.fatigue>=1){
            note(i,"Lost "+std::string(b.species())+" #"+std::to_string(b.id)+" / unmet care needs");
            loseAnimal(b,AnimalLoss::Scarcity);
            return;
        }
    }
    if(!sheltered){
        b.fedAt=0;
        b.activity="Seeking shelter";
        return;
    }
    const bool ready=readyForHerd(b);
    if(b.fedAt && !ready){
        b.activity="Fed and watered";
        return;
    }
    b.activity=ready?"Fed / ready for harvest":"Needs feed and water";
    bool forMeat=ready && p.hunger>=.45 && !p.provisions && canHunt(p,b);
    if((busy && (*busy)[i]) || !freeForHome(i,forMeat) || !herdVisit(i,b)) return;
    if(!forMeat && !mayFeedHerd(i,b)) return;
    tendHerd(b,forMeat);
    if(busy) (*busy)[i]=true;
}
