// Storm owns mutable yields. The first 90 slots are persistent stands.
double density=1;
Growth harvest[ProductCount]{};
Point patches[2]{};
PlantSpecies plantIds[ProductCount]{};
PlantSpecies productSpecies(int kind) const {return plantIds[kind];}
const CropSpec& productSpec(int kind) const {
    auto id=productSpecies(kind);
    return id==PlantSpecies::Unknown?crops[kind]:plantSpec(id);
}
bool inSeason(int kind) const {
    // Berries are the primary staple in the closed village.
    // Keep that supply renewable throughout the year, as before species IDs.
    if(!fireside && kind==Berries) return true;
    return growsIn(productSpec(kind).seasonMask,time,yearSeconds);
}
PlantSpecies nativePlant(int kind) const {
    if(kind==Reeds) return PlantSpecies::CommonReed;
    if(kind==Herbs) return PlantSpecies::Yarrow;
    if(kind==Fungi){
        auto site=assessGround(productSite(kind));
        // The bitter cap grows in moist woodland. Other patches retain
        // the ready-to-eat foraging outcome used before woodland trials.
        return site.habitat==Habitat::Woodland && site.moisture>=.5?
            PlantSpecies::Embercap:PlantSpecies::Mossbell;
    }
    auto habitat=assessGround(productSite(kind)).habitat;
    for(int id=1;id<int(PlantSpecies::Apple);++id){
        auto& type=plantSpec(PlantSpecies(id));
        if(type.product==kind && type.habitat==habitat) return PlantSpecies(id);
    }
    return PlantSpecies::Unknown;
}
Point productSite(int kind) const {
    return kind<Herbs?resources[kind==Berries?1:3]:patches[kind-Herbs];
}
bool corridor(Point q) const {
    if(q.distance({})<5) return true;
    for(auto goal:resources){
        double u=unit((q.x*goal.x+q.y*goal.y)/std::max(1.,goal.x*goal.x+goal.y*goal.y));
        if(q.distance({u*goal.x,u*goal.y})<1.6) return true;
    }
    return false;
}
Wood speciesAt(Point q) const {
    return woodAt(assessGround(q),.5+.5*terrain().corner(int(q.x*20),int(q.y*20),93));
}
void placeStaples(Point origin){
    // Keep the spring and reeds on the near shore. The southeast berry
    // walk ends beyond the seasonal stream, inside the founders' sight.
    resources[0]=lakeEdge(0,1.08);
    resources[3]=lakeEdge(1.,1.16);
    double walk=10.+seed%9;
    double angle=-.8+.12*terrain().corner(0,0,97);
    resources[1]={origin.x+walk*cos(angle),origin.y+walk*sin(angle)};
}
void seedPlants(){
    scree=Loose;
    bankStone=scree+ShelfUnits*Shelves;
    // Keep near-bank staples in sight of the opening camp.
    if(terrainVersion==2) resources[3]={-16.,8.};
    for(int k=Herbs;k<ProductCount;++k){
        double best=-1;
        std::mt19937 local(seed+3021+k);
        for(int n=0;n<64;++n){
            Point q{int(local()%410)*.1-20,int(local()%410)*.1-20};
            if(!dryTreeSite(q) || corridor(q) || (k==Fungi && q.distance(patches[0])<3)) continue;
            auto land=assessGround(q);
            double score=k==Fungi?land.canopy+.4*land.moisture:land.planting;
            if(score>best){best=score;patches[k-Herbs]=q;}
        }
    }
    for(int k=0;k<ProductCount;++k){
        plantIds[k]=nativePlant(k);
        harvest[k].units=productSpec(k).capacity;
    }
    for(int i=0;i<90;++i){
        auto& tree=trees[i];
        std::mt19937 local(seed+7717+97*i);
        double best=-1;
        // Extend only a failed stand's local search in fresh camps.
        for(int n=0;n<16 || (terrainVersion>=CampTerrain && best<0 && n<64);++n){
            double radius=i<16?7.+local()%15:22.+local()%108;
            double a=local()%6283*.001;
            Point q{radius*cos(a),radius*sin(a)};
            if(!dryTreeSite(q) || corridor(q)) continue;
            if(terrainVersion>=CampTerrain && i==0 && radius>15) continue;
            bool open=true;
            for(int j=0;j<i;++j) if(trees[j].pos.distance(q)<3) open=false;
            for(auto p:patches) if(q.distance(p)<2) open=false;
            if(!open) continue;
            auto g=assessGround(q);
            double score=(i%9?g.canopy+.27*g.fertility:g.moisture)+.45*(local()%100)*.01;
            if(score>best){best=score;tree.pos=q;}
        }
        tree.species=speciesAt(tree.pos);
        auto& type=timber(tree.species);
        tree.stock=std::min(type.yield,3+int(local()%type.yield));
        if(tree.stock<type.yield) tree.ready=type.renew/type.yield;
    }
}
struct Regrowth {
    int delay,flush;
};
Regrowth regrowth(int kind) const {
    auto& type=productSpec(kind);
    // Closed village staple and generic checkpoints retain their original rates.
    if(!fireside || productSpecies(kind)==PlantSpecies::Unknown){
        int delay=rain() && (kind==Fungi || kind==Reeds)?type.interval/2:type.interval;
        return {delay,freeze()?type.flush/2:type.flush};
    }
    Point site=productSite(kind);
    auto local=climateAt(site);
    double water=local.moisture(assessGround(site));
    int delay=type.interval;
    if(local.rain>0 && (kind==Fungi || kind==Reeds)) delay/=2;
    else if(water<.15) delay*=2;
    return {delay,local.frozen?type.flush/2:type.flush};
}
void growPlants(){
    if(!ecology() || time%5) return;
    // Weathering replenishes hand pickups, never the exposed seams.
    if(time%(rain()?45:90)==0 && scree<Loose){++scree;++bankStone;}
    if(regionalYields && time%(yearSeconds/4)==0) ++stockRevision;
    for(int k=0;k<ProductCount;++k){
        if(!harvest[k].ready || time<harvest[k].ready || !inSeason(k)) continue;
        auto growth=regrowth(k);
        if(growth.flush && harvest[k].grow(time,productSpec(k).capacity,growth.delay,growth.flush)) ++stockRevision;
    }
    // The closed-inventory village scenario has no living woodland. Only
    // settled camps generate the surrounding forest and recruit new timber.
    if(!fireside) return;
    for(int k=0;k<90;k++){
        auto& tree=trees[k];
        if(tree.crop.ready && time>=tree.crop.ready && tree.standing()){
            auto& crop=plantSpec(tree.fruit);
            if(growsIn(crop.seasonMask,time,yearSeconds) &&
               tree.crop.grow(time,crop.capacity,crop.interval,crop.flush)) ++stockRevision;
        }
        if(!tree.ready || time<tree.ready) continue;
        auto& type=timber(tree.species);
        if(!growsIn(type.seasonMask,time,yearSeconds)) continue;
        tree.stock=std::min(type.yield,tree.stock+1);
        tree.ready=tree.stock<type.yield?time+type.renew/type.yield:0;
        ++stockRevision;
    }
}
void extract(Tree& tree,int count,Person& worker){
    tree.stock-=count;
    // A loose branch picked up by hand carries no lasting evidence.
    if(count>0 && (worker.tool || worker.bronzeAxes) && &tree<trees.data()+90)
        recordExtraction(worker.id-1,tree.pos);
    ++stockRevision;
    if(!ecology() || &tree>=trees.data()+90) return;
    auto& type=timber(tree.species);
    if(!tree.stock && tree.bearsFruit()){
        tree.crop={};
        tree.ready=0; // A felled orchard stand cannot renew its yield.
    }else if(!tree.ready) tree.ready=time+type.renew/type.yield;
    worker.tired=unit(worker.tired+.011*type.effort*count*(worker.tool?.55:1.));
}
bool canSeason(int i) const {
    const auto& p=people[i];
    return fireside && !p.historicalMeals && !p.seasoning && p.skills[Meal] &&
        productSpecies(Herbs)==PlantSpecies::Yarrow && harvest[Herbs].units>0 &&
        p.pos.distance(productSite(Herbs))<=1.8 && available(i) && canWork(i,Study);
}
bool gatherSeasoning(int i){
    if(!canSeason(i) || !harvest[Herbs].take(time,productSpec(Herbs).interval)) return false;
    people[i].seasoning=true;
    ++stockRevision;
    note(i,"picked yarrow for seasoning");
    return true;
}
bool historicalTasting=false;
void tasteWoodland(int i){
    auto& p=people[i];
    p.tired=std::min(1.,p.tired+.06);
    p.triedWoodland=true;
    note(i,"bitter woodland sample / still hungry");
    for(int j=0;j<size();++j){
        auto& witness=people[j];
        if(i==j || !member(j) || witness.triedWoodland || witness.collapse || witness.task==Sleep ||
           witness.pos.distance(p.pos)>3 || !sees(witness,p.pos)) continue;
        witness.triedWoodland=true;
        note(j,"saw "+p.name+" reject a bitter woodland sample");
        signalDecision(j);
    }
}
int nearbyFruit(const Person& actor) const {
    if(!regionalYields || actor.provisions || !actor.harvestRoom()) return -1;
    double best=actor.known[1]?actor.pos.distance(resources[1]):sightRange;
    int index=-1;
    for(int k:actor.discovered){
        auto& tree=trees[k];
        double d=actor.pos.distance(tree.pos);
        if(d>best || !sees(actor,tree.pos) || !tree.ripe(time,yearSeconds) || flooded(tree.pos)) continue;
        best=d;
        index=k;
    }
    return index;
}
void gatherNearby(int i){
    auto& p=people[i];
    if(regionalYields && p.harvestRoom()) for(int k:p.discovered){
        auto& tree=trees[k];
        if(!tree.ripe(time,yearSeconds) || p.pos.distance(tree.pos)>1.8 || !sees(p,tree.pos)) continue;
        auto& type=plantSpec(tree.fruit);
        int picked=std::min({type.yield,tree.crop.units,p.harvestRoom()});
        auto lot=Inventory::serving(Inventory::FoodGroup::Fruit,time+(p.hasBarrel()?1800:600),picked,tree.fruit,time);
        if(p.hasBarrel()){
            if(!p.fillBarrel(lot)) continue;
        }else p.receiveStock(lot);
        tree.crop.take(time,type.interval,picked);
        ++stockRevision;
        note(i,std::string("picked ")+type.name);
        break;
    }
    for(int k=Herbs;k<=Fungi;++k){
        if((k==Herbs?p.tired:p.hunger)<.38 || p.pos.distance(productSite(k))>1.8) continue;
        if(k==Fungi && !historicalTasting && productSpecies(k)==PlantSpecies::Embercap){
            if(p.triedWoodland){
                if(!historicalCampMeal && startWoodlandMeal(i)) ++stockRevision;
                continue;
            }
            if(!harvest[k].take(time,productSpec(k).interval)) continue;
            ++stockRevision;
            tasteWoodland(i);
            continue;
        }
        if(!harvest[k].take(time,productSpec(k).interval)) continue;
        if(productSpec(k).preparation==Preparation::Restorative) p.tired-=.14;
        else {
            if(!trackSupplies() || p.historicalMeals) p.hunger-=.33;
            if(trackSupplies()){
                if(p.historicalMeals){
                    p.intake.eat(Inventory::FoodGroup::Fungi);
                    ++p.supplies.eaten;
                }else p.consumeFood(Inventory::FoodGroup::Fungi,productSpec(k).preparation);
                ++p.supplies.work;
            }
        }
        ++stockRevision;
        note(i,k==Herbs?"picked restorative herbs":"gathered edible fungi");
    }
}
