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
bool canCook(const Person& p) const {
    if(!p.skills[Meal] || !p.sticks || !p.provisions) return false;
    if(replayBeforeFurnishings) return p.work==180 && p.project.safe() && p.furniture[Hearth];
    int site=cookingSite(p.id-1);
    return site>=0 && reachable(fittingSite(people[site]));
}
bool startMeal(Person& p){
    if(p.job.type>=0 || !canCook(p)) return false;
    p.cooking=p.takeStock(Good::Food,1).food.first();
    p.spendSticks(1);
    p.job={80,-1,Meal,9};
    return true;
}

bool workAtHearth(int i,int& site){
    auto& p=people[i];
    site=i;
    if(replayBeforeFurnishings){
        if(!p.project.safe()) cancelJob(i);
        return p.project.safe();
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

static constexpr int rackCapacity=6;
static constexpr Good rackGoods[]={Good::Stone,Good::Fibre,Good::Stick};
static bool validRack(const Person& p){
    auto& rack=p.rack;
    if(rack.stone<0 || rack.stone>rackCapacity || rack.fibre<0 || rack.fibre>rackCapacity ||
       rack.sticks<0 || rack.sticks>rackCapacity || !rack.packWood.valid(rack.sticks)) return false;
    int units=rack.stone+rack.fibre+rack.sticks;
    return units<=rackCapacity && (!units || (p.work==180 && p.furniture[Rack]));
}
bool canMoveStock(int i,Good kind,bool store) const {
    if(replayBeforeFurnishings || !available(i)) return false;
    if(std::find(std::begin(rackGoods),std::end(rackGoods),kind)==std::end(rackGoods)) return false;
    auto& owner=people[i];
    auto& rack=owner.rack;
    if(!permits(i,i,store?UseSite:Extract) || !installed(owner,Rack) || !atFitting(owner)) return false;
    if(store) return owner.availableStock(kind)>0 && rack.stone+rack.fibre+rack.sticks<rackCapacity;
    return rack.availableStock(kind)>0 && owner.canCarry(kind,1);
}
bool moveStock(int i,Good kind,bool store){
    if(!canMoveStock(i,kind,store)) return false;
    auto& owner=people[i];
    Inventory::Stock& pack=owner;
    auto& from=store?pack:owner.rack;
    auto& to=store?owner.rack:pack;
    to.receiveStock(from.takeStock(kind,1));
    return true;
}
