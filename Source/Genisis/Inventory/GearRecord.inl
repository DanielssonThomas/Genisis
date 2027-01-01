// Appended by the gear schema only. The base person record already owns
// worn Pack and the active job. Load this into the journal's candidate world.
void recordGear(Record& r,int schema=CurrentSchema){
    auto validPoint=[this](Point point){
        return std::isfinite(point.x) && std::isfinite(point.y) &&
               validPlacement(point);
    };
    int residents=size();
    r(residents);
    if(!r.data || residents!=size()){
        r.data.setstate(std::ios::failbit);
        return;
    }
    for(auto& p:people){
        int owner=p.id;
        r(owner,p.basket,p.basketLearned,p.basketTrials);
        if(!r.data || owner!=p.id || (p.pack && p.basket) || p.basketTrials<0 ||
           (p.basketLearned && (!p.basketTrials || !p.skills[Rope])) ||
           (p.job.type==WeaveBasket && (!p.basketTrials || p.job.remaining<=0 ||
            p.job.remaining>basketSeconds || p.job.other!=-1 || p.job.skill!=0 || !p.skills[Rope]))){
            r.data.setstate(std::ios::failbit);
            return;
        }
        r.list(p.equipment,[&](Person::PlacedGear& piece){
            r(piece.item,piece.pos.x,piece.pos.y);
            if(!r.data || (piece.item!=Gear::Basket && piece.item!=Gear::Pack) || !validPoint(piece.pos))
                r.data.setstate(std::ios::failbit);
        },maxPlacements);
        if(!r.data) return;
        Inventory::Stock totals;
        r.list(p.deposits,[&](Person::PlacedGoods& placed){
            auto& b=placed.goods;
            r(placed.pos.x,placed.pos.y,b.kind,b.units,b.expiry,b.species.count);
            foodCounts(r,b.food,schema);
            r(b.drinks.count);
            if(!r.data || !validPoint(placed.pos) || !totals.validBatch(b)){
                r.data.setstate(std::ios::failbit);
                return;
            }
            // Separate bucket trips can leave more than two drinks on site.
            if(b.kind!=Good::Water) totals.receiveStock(b);
        },maxPlacements);
        if(!r.data) return;
    }
}
