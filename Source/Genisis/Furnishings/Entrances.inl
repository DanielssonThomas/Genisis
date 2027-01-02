// The site builder spends personal stock. A bed assignment grants no
// alteration rights. Check site authority separately from household consent.
bool replayBeforeEntrances=false;
static bool entranceItem(int item){
    return item==WovenFlap || item==PivotDoor;
}
bool entranceAgreement(int i) const {
    if(!adult(i) || !people[i].consent) return false;
    auto* home=household(i);
    return !home || (people[home->from].consent && people[home->to].consent);
}
static bool knowsEntrance(const Person& p,int item){
    return p.skills[Rope] && (item!=PivotDoor || p.skills[Timber]);
}
static bool hasEntranceWork(const Person& p){
    return p.job.type>=100 && entranceItem(p.job.type-100);
}
static bool hasEntrance(const Person& p){
    return p.furniture[WovenFlap] || p.furniture[PivotDoor];
}
bool validEntrance(const Person& p) const {
    const bool pending=hasEntranceWork(p);
    if(!hasEntrance(p) && !pending) return true;
    if(p.work!=180 || !p.project.claimed()) return false;
    if((p.furniture[WovenFlap] && p.furniture[PivotDoor]) || (pending && hasEntrance(p))) return false;
    if(pending){
        const int item=p.job.type-100;
        return p.job.remaining<=kit[item].fittingSeconds() && knowsEntrance(p,item);
    }
    auto& bill=kit[p.furniture[PivotDoor]?PivotDoor:WovenFlap];
    return p.project.cord>=bill.fibre && p.project.fitted>=bill.wood;
}
// A completed fitting records the paid deck with the site. Subsequent
// traffic, dropped goods and weather cannot move a resident mid-turn.
std::vector<int> doorDecks;
bool doorPlatform(int owner) const {
    return std::find(doorDecks.begin(),doorDecks.end(),owner)!=doorDecks.end();
}
bool platformClear(int owner) const {
    auto& host=people[owner];
    auto& lot=host.project;
    // The 80 cm legacy opening retains its original straight approach.
    if(!lot.spacious) return true;
    using Deck=Construction::DoorDeck;
    const auto center=Deck::center(host.site,lot);
    const double radius=Deck::clearance();
    if(!accessClear(center,radius) || !timberClear(center,lot,Deck::depth*.5,Deck::width*.5)) return false;
    for(int x:{-1,1}) for(int y:{-1,1}){
        const auto corner=lot.local(center,x*Deck::depth*.5,y*Deck::width*.5);
        if(!assessGround(corner).supports(lot.prepare)) return false;
    }
    for(int j=0;j<size();++j){
        auto& next=people[j];
        const auto& project=next.project;
        if(!project.claimed() && !next.work && !next.wood) continue;
        auto conflict=[&](Point site,bool bay){
            if(center.distance(site)<houseRadius+radius) return true;
            if(!project.claimed()) return false;
            Construction::Footprint room{site,project,bay};
            return room.distance(center)<radius || room.onLanding(center,radius) ||
                   project.pile(site).distance(center)<radius+Construction::pileClearance;
        };
        if(j!=owner && conflict(next.site,false)) return false;
        if(project.extension.side && conflict(project.bay(next.site),true)) return false;
    }
    return true;
}
// Shared by proposal, reservation and each work tick. After reservation the
// bill is in the job, so the builder need not carry a second set of inputs.
bool entranceReady(int i,int item) const {
    auto& p=people[i];
    auto& a=p.project;
    if(replayBeforeEntrances || !entranceAgreement(i) || !permits(i,i,Alter) || !canWork(i,Build) || p.collapse ||
       !a.claimed() || p.work!=180 || hasEntrance(p) ||
       !knowsEntrance(p,item)) return false;
    if(item==PivotDoor && !historicalDoors && !platformClear(i)) return false;
    Point entry=fittingSite(p);
    return a.safe() && !a.fire.active() && !flooded(p.site) && reachable(p.site) &&
           reachable(entry) && !flooded(entry) && dwellingOccupancy(i).owner==i;
}
