// Navigation keeps the original marker for rescue. The same saved beat
// drives contact, threshold clearance and which side a resident occupies.
struct Doorway {
    enum Phase { Idle,Opening,Crossing,Closing };
    static constexpr int turn=2,stride=2,clear=turn+stride,total=clear+turn;
    int actor=-1,item=-1;
    Phase phase=Idle;
    int level=0,step=0;
    bool leaving=false,blocked=false,damaged=false;
};
struct Passage {
    int owner=-1,actor=-1,beat=0;
    bool leaving=false;
    bool moving() const {return actor>=0 && beat<Doorway::total;}
    bool inside() const {return actor>=0 && (leaving?beat<Doorway::clear:beat>=Doorway::clear);}
};
// One record per moving resident or admitted sleeper. An unused home
// requires no queue. Stable roster slots also identify late arrivals.
std::vector<Passage> passages;
bool historicalDoors=false;

bool usesDoor(int actor,int owner) const {
    return !historicalDoors && owner>=0 && hasEntrance(people[owner]) &&
           people[owner].project.extension.guest!=actor;
}
int threshold(int actor) const {
    for(auto& d:passages) if(d.actor==actor && d.moving()) return d.owner;
    return -1;
}
bool insideDoor(int actor) const {
    for(auto& d:passages) if(d.actor==actor) return d.inside();
    return false;
}
const Passage* operatingDoor(int owner) const {
    for(auto& d:passages) if(d.owner==owner && d.moving()) return &d;
    return nullptr;
}
Point doorStance(int owner) const {
    auto& host=people[owner];
    const auto& a=host.project;
    // Older constrained entrances use a pull cord from the approach.
    if(host.furniture[PivotDoor] && !doorPlatform(owner)) return a.local(host.site,3.71);
    const double scale=a.spacious?1.:2./3.;
    // The operator stands clear of the latch tip throughout the turn.
    return a.local(host.site,a.spacious?2.25:1.86,
                   scale*(host.furniture[PivotDoor]?1.12:.35));
}
Point doorPosition(int owner) const {
    auto* active=operatingDoor(owner);
    auto& host=people[owner];
    if(!active) return host.project.entry(host.site);
    auto& lot=host.project;
    const int progress=std::clamp(active->beat-Doorway::turn,0,Doorway::stride);
    const int at=active->leaving?Doorway::stride-progress:progress;
    if(!at) return doorStance(owner);
    if(at==Doorway::stride){
        // Keep 40 cm body clearance inside the jamb. The hanging lift
        // cord projects another 10 cm towards the resident.
        if(host.furniture[PivotDoor]) return lot.local(host.site,lot.spacious?1.41:.79,lot.spacious?.25:.17);
        return lot.local(host.site,lot.spacious?1.34:.69,lot.spacious?.30:.20);
    }
    return lot.local(host.site,lot.spacious?1.85:1.20);
}
bool inDoorSweep(int owner,Point at) const {
    auto& host=people[owner];
    const auto& lot=host.project;
    auto q=Construction::Footprint{host.site,lot,false}.relative(at);
    const double scale=lot.spacious?1.:2./3.;
    const double x=q.x-(lot.spacious?1.85:1.20);
    const double y=q.y+.72*scale;
    // The jamb side and landing bound the quarter circle. Include the
    // projecting latch and half of a walker's standing clearance.
    const double radius=spacing*.5;
    if(host.furniture[PivotDoor])
        return x>=-radius && y>=-radius &&
            std::hypot(std::max(0.,x),std::max(0.,y))<1.48*scale+radius;
    return std::abs(x)<radius+.10 && std::abs(q.y)<.64*scale+radius;
}
bool doorReserved(int actor,Point from,Point to) const {
    // A previous collision permit only relaxes person sweeps. It cannot
    // waive a moving fitting. Permit a blocker to walk out of the arc.
    for(auto& d:passages){
        if(!d.moving() || d.actor==actor || !member(d.owner)) continue;
        auto& host=people[d.owner];
        if(unsafeDoor(d.owner)) continue;
        if(from.distance(host.site)>4+from.distance(to)) continue;
        if(inDoorSweep(d.owner,from)){
            if(!inDoorSweep(d.owner,to) || to.distance(host.site)>from.distance(host.site)) continue;
            return true;
        }
        // Sample at most 10 cm apart even for a crowd detour. The sweep
        // includes 40 cm clearance and the outer edge of the latch.
        int n=std::max(1,int(std::ceil(from.distance(to)/.1)));
        for(int k=1;k<=n;++k){
            const double t=double(k)/n;
            Point sample{from.x+t*(to.x-from.x),from.y+t*(to.y-from.y)};
            if(inDoorSweep(d.owner,sample) || sample.distance(doorPosition(d.owner))<spacing) return true;
        }
    }
    return false;
}
bool doorBlocked(int owner,int actor) const {
    auto& host=people[owner];
    Point entry=host.project.entry(host.site);
    for(int j=0;j<size();++j){
        if(!member(j) || j==actor || insideDoor(j)) continue;
        auto at=people[j].pos;
        if(at.distance(entry)<spacing || at.distance(doorStance(owner))<spacing || inDoorSweep(owner,at)) return true;
    }
    return false;
}
bool unsafeDoor(int owner) const {
    auto& host=people[owner];
    return !host.project.safe() || host.project.fire.active() || flooded(host.site);
}
Doorway doorway(int owner) const {
    Doorway view;
    auto& host=people[owner];
    if(!hasEntrance(host)){
        view.level=Doorway::turn;
        return view;
    }
    view.item=host.furniture[PivotDoor]?PivotDoor:WovenFlap;
    auto& lot=host.project;
    view.damaged=!lot.safe();
    if(historicalDoors || unsafeDoor(owner)){
        view.level=Doorway::turn;
        return view;
    }
    auto* d=operatingDoor(owner);
    view.blocked=doorBlocked(owner,d?d->actor:-1) || (d && people[d->actor].collapse);
    if(!d) return view;
    view.actor=d->actor;
    view.leaving=d->leaving;
    view.phase=d->beat<Doorway::turn?Doorway::Opening:
        d->beat<Doorway::clear?Doorway::Crossing:Doorway::Closing;
    view.level=std::min({d->beat,Doorway::total-d->beat,Doorway::turn});
    view.step=std::clamp(d->beat-Doorway::turn,0,Doorway::stride);
    return view;
}

// Fitting an entrance leaves a guest already resting behind it in bed.
// The same rule assigns sides on initial migration from a parked sleeper.
void admitPriorSleepers(int owner){
    if(historicalDoors || !hasEntrance(people[owner])) return;
    for(int i=0;i<size();++i){
        auto& p=people[i];
        if(!member(i) || p.task!=Sleep || place(i)!=owner || !usesDoor(i,owner) ||
           insideDoor(i) || threshold(i)>=0 || p.pos.distance(fittingSite(people[owner]))>=.32) continue;
        passages.push_back({owner,i,Doorway::total,false});
    }
}
bool usingRoom(int actor,int owner) const {
    return people[actor].task==Sleep && place(actor)==owner && usesDoor(actor,owner);
}
bool approachingDoor(int actor,int owner,double speed){
    if(insideDoor(actor)) return true;
    if(unsafeDoor(owner) || threshold(actor)>=0) return false;
    auto& host=people[owner];
    auto& p=people[actor];
    const auto& lot=host.project;
    // Leave the swing and the exit free. A newly arriving guest waits
    // beside the landing while a returning housemate operates the door.
    if(operatingDoor(owner)){
        auto queue=lot.local(host.site,3.8,1.);
        if(p.pos.distance(queue)>spacing) navigate(p,queue,speed);
        return false;
    }
    const auto front=lot.entry(host.site);
    if(!navigate(p,front,speed) || doorBlocked(owner,actor)) return false;
    passages.push_back({owner,actor});
    return false;
}
void releaseDoor(int owner){
    std::erase(doorDecks,owner);
    std::erase_if(passages,[owner](const Passage& d){return d.owner==owner;});
}
// Only an actual threshold operator can reserve a passage. Keep the
// authoritative assignment with the bed owner. Release the reservation
// before the existing emergency handlers navigate from the working ring.
void advanceDoors(DecisionFlags& busy){
    if(passages.empty()) return;
    for(auto& d:passages){
        const int i=d.actor,home=d.owner;
        auto& p=people[i];
        if(!member(i) || !member(home) || !hasEntrance(people[home]) || unsafeDoor(home) ||
           (urgent(p) && (p.task==Drink || p.task==Eat))){
            d={};
            continue;
        }
        // A collapsed operator holds the current aperture. Body clearance
        // still protects the sill while care and rescue proceed as usual.
        if(busy[i] || p.collapse) continue;
        const bool sleeping=usingRoom(i,home);
        if(!d.moving()){
            if(sleeping) continue;
            busy[i]=true;
            if(operatingDoor(home) || doorBlocked(home,i)) continue;
            d={home,i,0,true};
            continue;
        }
        busy[i]=true;
        if(!d.leaving && !sleeping && d.beat<Doorway::clear){
            // Before the sill an interrupted arrival can shut the fitting
            // from the outside. At the sill retrace the same open passage.
            if(!d.beat){d={};continue;}
            d.beat=Doorway::total-d.beat;
            d.leaving=true;
            continue;
        }
        if(!doorBlocked(home,i)) ++d.beat;
        // The inside stop is already past the sill before the closing
        // turn. Recovery can run there while a blocker holds up the turn.
        if(d.leaving && !d.moving()) d={};
        else if(!d.leaving && sleeping && d.inside()) busy[i]=false;
    }
    std::erase_if(passages,[](const Passage& d){return d.actor<0;});
}
