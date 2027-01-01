// Included in Storm. Beds follow the place assignment. Work surfaces stay
// with their builder even when someone else has first use of a bed.
bool replayBeforeFurnishings=false;
bool installed(const Person& owner,Item fixture) const {
    return owner.work==180 && !owner.project.fire.active() && owner.project.safe() && !flooded(owner.site) && owner.furniture[fixture];
}
Point fittingSite(const Person& owner) const {
    return owner.project.claimed()?owner.project.entry(owner.site):owner.site;
}
bool atFitting(const Person& actor,const Person& site) const {
    return actor.pos.distance(site.site)<(fireside?houseRadius+.2:1.) && !flooded(actor.pos);
}
bool atFitting(const Person& owner) const {
    return atFitting(owner,owner);
}
bool replayBeforeSanitation=false;
static bool knowsPrivy(const Person& p){
    return p.skills[Masonry] && p.skills[Timber];
}
// Use the same 1.15 m collection ring as accessClear, even for direct walkers.
bool nearSpring(Point spot) const {
    return spot.distance(resources[0])<=houseRadius+1.15;
}
bool privySiteReady(const Person& p) const {
    return trackSupplies() && !replayBeforeSanitation && knowsPrivy(p) && p.work==180 &&
        !p.project.fire.active() && !flooded(p.site) && !nearSpring(p.site);
}
enum class PrivyService { Closed, TooClose, Empty, Ready };
PrivyService privyService(int host,int user) const {
    auto& owner=people[host];
    if(!installed(owner,Privy)) return PrivyService::Closed;
    if(nearSpring(owner.site)) return PrivyService::TooClose;
    return people[user].availableStock(Good::Fibre)?PrivyService::Ready:PrivyService::Empty;
}
bool usePrivy(int i){
    if(!member(i) || people[i].collapse) return false;
    int host=place(i);
    if(host<0 || !covered(i) || flooded(people[i].pos)) return false;
    if(privyService(host,i)==PrivyService::Ready){
        people[i].takeStock(Good::Fibre,1);
        note(i,"used the privy / one fibre for cover");
        return true;
    }
    if(nearSpring(people[host].site)){
        springWaste=true;
        note(i,"uncontained waste reached the spring");
    }
    return false;
}

double sleepRecovery(int i,int host) const {
    double recovery=ecology()?exposureAt(i).recovery:1.;
    auto& room=people[host];
    if(!replayBeforeFurnishings && room.furniture[Roll] && covered(i)) recovery*=1.+kit[Roll].comfort;
    return .025*recovery;
}
// Visiting cooks must already be on site. Only a personal hearth starts a trip.
int cookingSite(int i) const {
    auto& cook=people[i];
    auto canVisit=[&](int site){
        auto& room=people[site];
        return site!=i && atFitting(cook,room) && permits(site,i,UseSite) &&
               installed(room,Hearth) && !flooded(fittingSite(room));
    };
    for(auto& [site,title]:titles)
        if(canVisit(site)) return site;
    // An invitation can grant use before the host has a title record.
    if(cook.bed>=0 && cook.bed<size() && !titles.count(cook.bed) && canVisit(cook.bed)) return cook.bed;
    return permits(i,i,UseSite) && installed(cook,Hearth) && !flooded(fittingSite(cook))?i:-1;
}
#include "Campfire.inl"
#include "Preservation.inl"
bool canCook(const Person& p) const {
    if(!p.skills[Meal] || !p.sticks || !p.provisions) return false;
    if(!historicalTasting && p.spoiledUnits(time)) return false;
    if(replayBeforeFurnishings) return p.work==180 && p.project.safe() && p.furniture[Hearth];
    int site=cookingSite(p.id-1);
    return site>=0 && reachable(fittingSite(people[site]));
}
// Keep ingredients in the pack until completion so they age normally.
// A cancelled job leaves both lots available to their owner.
static constexpr int potBronze=1;
static constexpr int hearthSeconds=9;
bool historicalKitchens=false;
bool kitchenReady(const Person& p) const {
    if(historicalKitchens || !p.skills[Meal] || !p.metalworking || !p.sticks || p.lots.size()<2 ||
       (!p.bronzePot && p.bronze<potBronze) ||
       !installed(p,Hearth) || !permits(p.id-1,p.id-1,UseSite) || !atFitting(p)) return false;
    const auto& first=p.lots[0];
    const auto& second=p.lots[1];
    return first.harvested>=0 && second.harvested>=0 && first.expiry>time && second.expiry>time &&
        first.preparation==Preparation::Fresh && second.preparation==Preparation::Fresh &&
        Inventory::stewIngredient(first.group) && Inventory::stewIngredient(second.group) &&
        first.group!=second.group;
}
void finishStew(Person& p){
    if(!p.bronzePot){
        p.takeStock(Good::Bronze,potBronze);
        p.bronzePot=true;
    }
    p.spendSticks(1);
    p.cookingMethod=Preparation::Stewed;
    p.cookingStale=p.stale(time);
    // Combine one unit from each lot. Leave untouched units in expiry
    // order and carry the shorter deadline and worst exposure into the pot.
    p.exposure.settle(p.lots);
    auto& first=p.lots[0];
    auto& second=p.lots[1];
    auto packed=Inventory::serving(Inventory::FoodGroup::Stew,first.expiry,1,PlantSpecies::Unknown,
        std::min(first.harvested,second.harvested),Preparation::Stewed);
    auto& serving=packed.lots.front();
    serving.rot=std::max(first.rot,second.rot);
    serving.mold=std::max(first.mold,second.mold);
    --p.food.count[int(first.group)];
    --p.food.count[int(second.group)];
    p.provisions-=2;
    --first.units;
    --second.units;
    if(!second.units) p.lots.erase(p.lots.begin()+1);
    if(!p.lots.front().units) p.lots.erase(p.lots.begin());
    p.cooking=serving.group;
    p.receiveStock(packed);
}
bool startMeal(Person& p){
    if(p.job.type>=0 || !canCook(p)) return false;
    if(kitchenReady(p) && cookingSite(p.id-1)==p.id-1){
        p.simmering=true;
        p.job={80,-1,Meal,hearthSeconds};
        p.reason="Simmer roots and pulses";
        return true;
    }
    p.cookingStale=!p.historicalMeals && p.stale(time);
    auto ingredient=p.takeStock(Good::Food,1);
    p.cooking=ingredient.food.first();
    if(!p.historicalMeals){
        p.cookingMethod=ingredient.lots.empty()?Preparation::Unknown:ingredient.lots.front().preparation;
        if(p.cookingMethod!=Preparation::Dried && p.cookingMethod!=Preparation::Smoked &&
           p.cookingMethod!=Preparation::Stewed)
            p.cookingMethod=Preparation::FireCooked;
    }
    p.spendSticks(1);
    p.job={80,-1,Meal,hearthSeconds};
    return true;
}

bool workAtHearth(int i,int& site){
    auto& p=people[i];
    site=i;
    if(replayBeforeFurnishings){
        if(!p.project.safe()) cancelJob(i);
        return p.project.safe();
    }
    if(p.simmering){
        if(!kitchenReady(p)){
            cancelJob(i);
            return false;
        }
        return true;
    }
    site=cookingSite(i);
    if(site<0){
        cancelJob(i);
        return false;
    }
    if(site!=i) return true;
    if(!atFitting(p)) navigate(p,fittingSite(p),1.1);
    return atFitting(p);
}

bool historicalExposure=false;
void ageFood(Person& p){
    if(historicalExposure) return;
    if(p.cookingOutside()){
        Inventory::ExposureLedger heat;
        heat.rot=Inventory::StorageClimate{climateAt(p.pos).air,0}.rotRate();
        heat.apply(p.campInput);
        if(p.campInput.expiry<=time) cancelJob(p.id-1);
    }
    if(p.provisions || (p.offer.goods.kind==Good::Food && p.offer.goods.units)){
        auto local=climateAt(p.pos);
        Inventory::StorageClimate carried{local.air,0};
        p.exposure.advance(p.lots,p.foodExpiry,time,carried);
        auto& held=p.offer.goods;
        held.exposure.advance(held.lots,held.expiry,time,carried);
    }
    for(auto& d:p.deposits) if(d.goods.kind==Good::Food){
        auto local=climateAt(d.pos);
        d.goods.exposure.advance(d.goods.lots,d.goods.expiry,time,{local.air,local.rain});
        p.scheduleExpiry(d.goods.expiry);
    }
    ageRack(p);
}
void ageRack(Person& p){
    if(!p.rack.provisions && p.granary.empty()) return;
    auto local=climateAt(p.site);
    if(p.project.masonry && p.furniture[Rack]) local.air=cellarTemperature(p,local);
    auto& shell=p.project;
    double leak=unit((.9-shell.roof.condition)/.3);
    double wet=std::max({shell.moisture,shell.walls.moisture,shell.roof.moisture*leak,
                         local.rain*leak,shell.moldLevel(),double(flooded(p.site))});
    ageGranary(p,{local.air,wet});
    p.rack.exposure.advance(p.rack.lots,p.rack.foodExpiry,time,{local.air,wet});
}

static constexpr int rackCapacity=6;
static constexpr Good rackGoods[]={Good::Stone,Good::Fibre,Good::Stick};
static int rackLoad(const Inventory::Stock& rack){
    return rack.stone+rack.fibre+rack.sticks+rack.provisions;
}
static bool validRack(const Person& p){
    auto& rack=p.rack;
    if(rack.stone<0 || rack.stone>rackCapacity || rack.fibre<0 || rack.fibre>rackCapacity ||
       rack.sticks<0 || rack.sticks>rackCapacity || !rack.packWood.valid(rack.sticks)) return false;
    if(rack.provisions<0 || rack.provisions>rackCapacity || !rack.food.valid(rack.provisions) ||
       rack.foodExpiry<0 || (p.mealAgreement && !p.furniture[Rack])) return false;
    int units=rackCapacity-freeRack(p);
    return units<=rackCapacity && (!units || (p.work==180 && p.furniture[Rack]));
}
#include "Granary.inl"

// An explicit sharing decision names the live household agreement. A bed
// or a right to use the building never grants custody of private provisions.
int mealPeer(int site) const {
    if(site<0 || site>=size()) return -1;
    auto* home=household(site);
    return !home?-1:home->from==site?home->to:home->from;
}
bool mealAccess(int actor,int site) const {
    if(actor<0 || site<0 || actor>=size() || site>=size() || !available(actor)) return false;
    auto& owner=people[site];
    auto& user=people[actor];
    if(user.historicalStores || !user.consent || !owner.consent || restrictedWork(actor) || !installed(owner,Rack) ||
       !atFitting(user,owner) || !permits(site,site,Extract|UseSite)) return false;
    if(actor==site) return true;
    return actor==mealPeer(site) && owner.mealAgreement==household(site)->id &&
           permits(site,actor,Extract|UseSite);
}
bool shareMeals(int site,int peer,bool share){
    if(peer<0 || mealPeer(site)!=peer) return false;
    auto& owner=people[site];
    if(share && (!mealAccess(site,site) || !people[peer].consent)) return false;
    if(share==bool(owner.mealAgreement)) return false;
    owner.mealAgreement=share?household(site)->id:0;
    logEvent(site,Cooperation,share?"Shared household food rack":"Closed household food rack",peer);
    return true;
}
bool canMoveMeal(int actor,int site,bool store) const {
    if(!mealAccess(actor,site)) return false;
    auto& p=people[actor];
    auto& rack=people[site].rack;
    // The free count excludes promised food, which still occupies pack space.
    if(store) return p.provisions && !p.spoiledUnits(time) && freeRack(people[site])>0;
    return rack.provisions && !rack.spoiledUnits(time) && p.canStoreFood();
}
bool moveMeal(int actor,int site,bool store){
    if(!canMoveMeal(actor,site,store)) return false;
    Inventory::Stock& carrier=people[actor];
    auto& rack=people[site].rack;
    auto& source=store?carrier:rack;
    auto& target=store?rack:carrier;
    target.receiveStock(source.takeStock(Good::Food,1));
    if(!rack.provisions) rack.foodExpiry=0;
    logEvent(actor,Cooperation,store?"Stored one serving":"Withdrew one serving",site);
    return true;
}
bool canMoveStock(int i,Good kind,bool store) const {
    if(kind==Good::Food) return canMoveMeal(i,i,store);
    if(replayBeforeFurnishings || !available(i)) return false;
    if(std::find(std::begin(rackGoods),std::end(rackGoods),kind)==std::end(rackGoods)) return false;
    auto& owner=people[i];
    auto& rack=owner.rack;
    if(!permits(i,i,store?UseSite:Extract) || !installed(owner,Rack) || !atFitting(owner)) return false;
    if(store) return owner.availableStock(kind)>0 && freeRack(owner)>0;
    return rack.availableStock(kind)>0 && owner.canCarry(kind,1);
}
bool moveStock(int i,Good kind,bool store){
    if(kind==Good::Food) return moveMeal(i,i,store);
    if(!canMoveStock(i,kind,store)) return false;
    auto& owner=people[i];
    Inventory::Stock& pack=owner;
    auto& from=store?pack:owner.rack;
    auto& to=store?owner.rack:pack;
    to.receiveStock(from.takeStock(kind,1));
    return true;
}
