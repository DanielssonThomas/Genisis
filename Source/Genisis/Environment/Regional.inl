// Included by Storm. These rules select ordinary stands, animals and veins
// on a new continent. Never repeat placement during chunk visits or migration.
bool regionalYields=false;
struct RegionalFruit {
    int stand;
    PlantSpecies fruit;
    Biome zone;
    Wood wood;
    const char* form;
};
static constexpr RegionalFruit orchard[]={
    {12,PlantSpecies::Apple,Forest,Oak,"Apple tree"},
    {13,PlantSpecies::Plum,Forest,Birch,"Plum tree"},
    {87,PlantSpecies::Coconut,Tropical,Willow,"Coconut palm"},
    {88,PlantSpecies::Banana,Tropical,Birch,"Banana herb"},
    {89,PlantSpecies::Mango,Tropical,Oak,"Mango tree"}
};
struct RegionalSite {
    Biome zone;
    Point center;
    int animal;
    Good ore;
    int units;
};
static constexpr RegionalSite outcrops[]={
    {Tropical,{-930,1120},Boar,Good::Copper,27},
    {Tundra,{0,-1260},Hare,Good::Tin,4}
};
// Use a private stream and rank a bounded set of candidates. Placement
// changes neither the settler RNG nor the order of historical openings.
Point yieldSite(std::mt19937& local,Biome zone,Point center,Habitat habitat) const {
    bool nearby=center.distance({})<1;
    double best=-1;
    Point result{};
    for(int n=0;n<512;++n){
        double angle=(local()%6283)*.001;
        double radius=nearby?11.+local()%11:12.+local()%350;
        if(nearby && n>=96) radius=34+local()%115;
        if(n>=256) radius=nearby?160+local()%450:360+local()%650;
        Point q{center.x+radius*cos(angle),center.y+radius*sin(angle)};
        if(region(q)!=zone || !dryTreeSite(q) || flooded(q) || corridor(q)) continue;
        if(std::any_of(trees.begin(),trees.end(),[&](const Tree& t){return q.distance(t.pos)<4;})) continue;
        auto ground=assessGround(q);
        double value=habitat==Habitat::Upland?ground.stone:
            habitat==Habitat::Shore?ground.moisture:
            habitat==Habitat::Woodland?ground.canopy:ground.fertility;
        double score=value+(ground.habitat==habitat?1.:0.)+(radius<24?3.:0.);
        if(score>best){best=score;result=q;}
        if(best>=0 && n>=96) break;
    }
    return result;
}
bool validYields() const {
    if(trees.size()<90 || deposits.size()!=4) return false;
    for(auto& site:orchard){
        auto& t=trees[site.stand];
        auto& spec=plantSpec(site.fruit);
        if(t.fruit!=site.fruit || !std::isfinite(t.pos.x) || !std::isfinite(t.pos.y) ||
           !withinMap(t.pos) || region(t.pos)!=site.zone || t.species!=site.wood ||
           t.crop.units<0 || t.crop.units>spec.capacity || t.crop.ready<0 ||
           (t.fruit==PlantSpecies::Banana && (t.stock || t.ready)) ||
           (t.standing()?(t.crop.units<spec.capacity)!=bool(t.crop.ready):(t.crop.units || t.crop.ready || t.ready)))
            return false;
    }
    for(int k=2;k<4;++k){
        auto& seam=deposits[k];
        if(!std::isfinite(seam.pos.x) || !std::isfinite(seam.pos.y) || !reachable(seam.pos) ||
           region(seam.pos)!=outcrops[k-2].zone || seam.units<0 || seam.units>outcrops[k-2].units) return false;
    }
    return true;
}
void placeRegionalYields(){
    std::mt19937 local(seed+33813);
    auto previous=trees;
    auto oldVeins=deposits;
    auto rollback=[&](){
        trees=std::move(previous);
        deposits=std::move(oldVeins);
        regionalYields=false;
    };
    for(auto& site:orchard){
        auto& spec=plantSpec(site.fruit);
        auto spot=yieldSite(local,site.zone,site.zone==Tropical?outcrops[0].center:Point{},spec.habitat);
        if(spot.distance({})<1) return rollback();
        auto& tree=trees[site.stand];
        tree={spot,site.fruit==PlantSpecies::Banana?0:timber(site.wood).yield,-1,site.wood};
        tree.fruit=site.fruit;
        tree.crop=growsIn(spec.seasonMask,time,yearSeconds)?Growth{spec.capacity,0}:Growth{0,spec.interval};
    }
    // Split the original ledger so that the same twelve bronze batches
    // are possible. Even an unvisited outcrop owns actual finite stock.
    for(auto& site:outcrops){
        auto spot=yieldSite(local,site.zone,site.center,Habitat::Upland);
        if(spot.distance({})<1) return rollback();
        deposits[site.ore==Good::Copper?0:1].units-=site.units;
        deposits.push_back({site.ore,spot,site.units});
    }
}
