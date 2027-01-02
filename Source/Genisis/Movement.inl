// Positions are in metres. Sweep the whole visible step, including the relative
// motion of anyone who has already moved in this tick.
static constexpr double spacing=.80, trunk=.75, houseRadius=2.32;
// Direct walkers travel to the exact point. Camp crowds stop in a working ring.
double resourceReach() const {return fireside?1.15:.06;}
std::vector<Point> tickStart{};
bool replayBeforeSupplyDetours=false;
struct CrowdState {
    Point goal{};
    double best=1.e9;
    int blocked=0,pass=0;
};
std::vector<CrowdState> crowds{};
std::map<std::pair<int,int>,std::vector<Point>> woodland;
void scatterTrunks(){
    woodland.clear();
    if(!fireside) return;
    std::mt19937 stream(seed+19283);
    auto coordinate=[&](int radius){return (int(stream()%(radius*200))-radius*100)*.01;};
    for(int k=0;k<11000;k++){
        int radius=k<3000?128:500;
        Point spot{coordinate(radius),coordinate(radius)};
        if(ecology()){
            if(!dryTreeSite(spot) || corridor(spot) || (fabs(spot.x)<15 && fabs(spot.y)<14)) continue;
            auto land=assessGround(spot);
            double shade=land.canopy;
            double chance=land.habitat==Habitat::Shore?.18:land.habitat==Habitat::Upland?.04:.035+.92*shade;
            if(k<3000) chance*=1-Terrain::ramp(40,132,spot.distance({}));
            if((terrain().corner(k,0,37)+1)*.5>=chance*density) continue;
            bool clear=true;
            nearbyTrunks(spot,3.,[&](Point other){if(spot.distance(other)<2.6) clear=false;});
            for(int j=0;j<90 && clear;++j) if(spot.distance(trees[j].pos)<2.8) clear=false;
            for(auto q:patches) if(spot.distance(q)<2) clear=false;
            if(clear) woodland[{cell(spot.x),cell(spot.y)}].push_back(spot);
            continue;
        }
        if((fabs(spot.x)<15 && fabs(spot.y)<14) || !dryTreeSite(spot) || region(spot)!=Forest) continue;
        if(terrainVersion && spot.distance({})>32){
            if(k<3000 && terrain().corner(k,0,38)+1.<2*Terrain::ramp(39,126,spot.distance({}))) continue;
            auto land=terrain().sample(spot.x,spot.y);
            if(terrain().corner(k,0,37)>.13+land.canopy) continue;
        }
        bool clear=true;
        for(auto node:resources) if(node.distance(spot)<2) clear=false;
        if(clear) woodland[{cell(spot.x),cell(spot.y)}].push_back(spot);
    }
}
template<class Visit> void nearbyTrunks(Point pos,double range,Visit visit) const {
    for(int x=cell(pos.x-range);x<=cell(pos.x+range);x++)
        for(int y=cell(pos.y-range);y<=cell(pos.y+range);y++){
            auto it=woodland.find({x,y});
            if(it!=woodland.end()) for(auto spot:it->second)
                if(fabs(spot.x-pos.x)<range && fabs(spot.y-pos.y)<range) visit(spot);
        }
}
static bool misses(Point a,Point b,Point center,double radius){
    double x=a.x-center.x,y=a.y-center.y,dx=b.x-a.x,dy=b.y-a.y;
    double d=dx*dx+dy*dy;
    double t=d>1.e-10?std::clamp(-(x*dx+y*dy)/d,0.,1.):0.;
    double nx=x+t*dx,ny=y+t*dy;
    // Allow escape from an overlap in an old save, never go deeper.
    return nx*nx+ny*ny+1.e-8>=std::min(radius*radius,x*x+y*y) &&
        (x*x+y*y>=radius*radius || b.distance(center)>a.distance(center));
}
// Scratch for one simulation step. Direct path queries outside it carry no exposure.
std::vector<double> stockExposure;
bool travel(Person& p,Point goal,double speed){
    const Point tripOrigin=p.pos;
    const bool arrived=travelRoute(p,goal,speed);
    if(!stockExposure.empty() && !replayBeforeGear && !p.load && p.partner<0 && p.overloaded()){
        const double metres=tripOrigin.distance(p.pos);
        const int i=workerIndex(p.id);
        if(metres>0 && i>=0){
            auto& exposure=stockExposure[i];
            exposure=std::min(1.,exposure+metres*p.risk(0,sin(tripOrigin.x*.14)*.16,false));
        }
    }
    return arrived;
}
void resolveStockStrain(){
    for(int i=0;i<size();++i){
        auto& p=people[i];
        if(stockExposure[i]<=0 || !member(i) || p.injury>=14) continue;
        const double rollValue=trialsRng()%10000/10000.;
        if(rollValue<stockExposure[i]*.16){
            p.injury=14;
            note(i,"strained shoulder / overloaded");
        }
    }
    stockExposure.clear();
}
bool travelRoute(Person& p,Point goal,double speed){
    // A replacement plan can be selected on the same tick as indoor
    // recovery. The outdoor marker belongs to the exit until it completes.
    // Emergency release removes the passage before evacuation routes run.
    if(!passages.empty() && (insideDoor(p.id-1) || threshold(p.id-1)>=0)) return false;
    const double loadFactor=!replayBeforeGear && p.overloaded()?.48:1.;
    if(continental() && !validPlacement(goal)) return false;
    if(!fireside) return p.pos.walk(goal,speed*loadFactor);
    int index=p.id-1;
    facing[index]=atan2(goal.y-p.pos.y,goal.x-p.pos.x);
    double reach=.06;
    auto& crowd=crowds[index];
    if(crowd.goal.distance(goal)>1.) crowd={};
    crowd.goal=goal;
    crowd.best=std::min(crowd.best,p.pos.distance(goal));
    const bool supplyTrip=!replayBeforeMortality && (p.task==Drink || p.task==Eat);
    bool hitResident=false;
    // A short recovery window only relaxes person-to-person sweeps.
    bool passing=crowd.pass>0;
    std::vector<std::pair<Point,double>> obstacles;
    std::vector<Construction::Footprint> walls;
    auto progress=[&](){
        double remaining=p.pos.distance(goal);
        if(remaining<=reach){crowd={};return true;}
        if(passing){
            bool separated=true;
            for(int j=0;j<size();j++) if(j!=index && member(j) && people[j].pos.distance(p.pos)<spacing) separated=false;
            if(!--crowd.pass || (separated && remaining+.35<crowd.best)) crowd={};
        } else if(remaining+.15<crowd.best){
            crowd.best=remaining;crowd.blocked=0;
        } else if(!hitResident && supplyTrip && !replayBeforeSupplyDetours &&
                  !obstacles.empty() && survivalTrip(p)!=Think){
            // A legal sidestep can undo the last one against a wall or tree.
            // Request a detour, but reserve passing for resident collisions.
            crowd.blocked=std::min(3,crowd.blocked+1);
        } else if(hitResident && ++crowd.blocked>=4){
            crowd.pass=6;crowd.blocked=0;
        }
        return false;
    };
    if(passing) speed=std::max(speed,3.2);
    speed*=loadFactor;
    auto collectObstacles=[&](double range){
        obstacles.clear();
        walls.clear();
        auto obstacle=[&](Point center,double radius){
            if(center.distance(p.pos)<range+radius+.01) obstacles.emplace_back(center,radius);
        };
        obstacle({},1.02);
        for(int k=0;k<std::min(90,int(trees.size()));k++){
            obstacle(trees[k].pos,trunk);
            if(trees[k].pos.distance(goal)<.01) reach=trunk+.16;
        }
        nearbyTrunks(p.pos,range+trunk+.1,[&](Point spot){obstacle(spot,trunk);});
        for(auto& q:people){
            if(q.departed && !q.project.claimed() && !q.work && !q.wood) continue;
            if(q.site.distance(goal)<.01) reach=houseRadius+.16;
            if(q.project.claimed() || q.work || q.wood || q.site.distance(goal)<.01) obstacle(q.site,houseRadius);
            if(q.project.extension.side) obstacle(q.project.bay(q.site),houseRadius);
            // Preserve the working ring for sleep, rescue and repairs. New
            // wall corners project beyond it, even on a diagonal stride.
            if(q.project.spacious && q.site.distance(p.pos)<range+3)
                walls.emplace_back(q.site,q.project,false);
            if(q.project.extension.spacious && q.project.bay(q.site).distance(p.pos)<range+3)
                walls.emplace_back(q.project.bay(q.site),q.project,true);
        }
    };
    // A reclaimed pole has no standing trunk. Its two carriers need the
    // same working ring as a standing source to keep their spacing at pickup.
    if(p.task==Lift && p.partner>=0){
        int source=p.source>=0?p.source:people[p.partner].source;
        if(source>=90 && source<int(trees.size()) && trees[source].pos.distance(goal)<.01)
            reach=trunk+.16;
    }
    collectObstacles(speed);
    for(auto node:resources) if(node.distance(goal)<.01) reach=resourceReach();
    auto clear=[&](Point endpoint){
        if(passing) for(int step=1;step<12;step++){
            double t=step/12.;
            Point sample{p.pos.x+t*(endpoint.x-p.pos.x),p.pos.y+t*(endpoint.y-p.pos.y)};
            if(!reachable(sample) || (flooded(sample) && !flooded(p.pos))) return false;
        }
        if(!reachable(endpoint) || (flooded(endpoint) && !flooded(p.pos))) return false;
        for(auto& [center,r]:obstacles) if(!misses(p.pos,endpoint,center,r)) return false;
        for(auto& wall:walls) if(!wall.clears(p.pos,endpoint)) return false;
        if(!passages.empty() && doorReserved(index,p.pos,endpoint)) return false;
        for(int j=0;j<size();j++){
            if(j==index || !member(j)) continue;
            // A sleeping resident's outdoor marker cannot occupy the queue.
            if(!passages.empty() && insideDoor(j)) continue;
            Point from=tickStart[j],to=people[j].pos;
            if(to.distance(p.pos)>speed+spacing+2) continue;
            if(passing){
                // Do not finish a trip on top of a resident or stop overlapping on the last tick.
                if(endpoint.distance(to)<spacing) return false;
            } else if(!misses({p.pos.x-from.x,p.pos.y-from.y},{endpoint.x-to.x,endpoint.y-to.y},{},spacing)){
                hitResident=true;
                return false;
            }
        }
        return true;
    };
    double distance=p.pos.distance(goal);
    if(distance<=reach){crowd={};return true;}
    double angle=atan2(goal.y-p.pos.y,goal.x-p.pos.x);
    // Keep a consistent passing side until clear. A short stride fits narrow gaps.
    int side=(p.id%2?1:-1)*((time/13)%2?1:-1);
    // A trunk beside a wall may force several steps away from the destination.
    // Probe a bounded neighbourhood only after a stall. The first step still
    // uses the ordinary resident, flood and static collision sweeps.
    auto detour=[&](){
        constexpr int span=21, middle=span*span/2;
        double pitch=std::min(.7,speed*.7);
        // Include obstacles outside this tick's stride for the look-ahead.
        collectObstacles(pitch*(span/2)*std::sqrt(2.));
        std::array<int,span*span> first{},queue{};
        int front=0,back=0;
        queue[back++]=middle;
        first[middle]=middle+1; // Store index + 1 so cell zero is a valid first step.
        auto point=[&](int n){
            return Point{p.pos.x+pitch*(n%span-span/2),p.pos.y+pitch*(n/span-span/2)};
        };
        while(front<back){
            int node=queue[front++];
            Point origin=point(node);
            for(int dx=-1;dx<=1;dx++) for(int dy=-1;dy<=1;dy++){
                if(node%span+dx<0 || node%span+dx>=span) continue;
                int next=node+dx+span*dy;
                if(next<0 || next>=span*span || first[next]) continue;
                Point at=point(next);
                if(node==middle){
                    if(!clear(at)) continue;
                }else{
                    if(!reachable(at) || flooded(at)) continue;
                    bool open=true;
                    for(auto& [center,r]:obstacles) if(!misses(origin,at,center,r)){open=false;break;}
                    for(auto& wall:walls) if(!wall.clears(origin,at)){open=false;break;}
                    if(!open) continue;
                }
                first[next]=node==middle?next+1:first[node];
                if(at.distance(goal)+.25<crowd.best || at.distance(goal)<=reach){
                    crowd.blocked=3;
                    p.pos=point(first[next]-1);
                    return true;
                }
                queue[back++]=next;
            }
        }
        return false;
    };
    const bool rescueTrip=supplyTrip && urgent(p);
    // Near a corner a blocked approach can alternate up and down the same wall.
    // Within one stride of the end of the facade, favour rounding that corner.
    if(supplyTrip && !replayBeforeSupplyDetours && !walls.empty() && survivalTrip(p)!=Think){
        Point direct=p.pos;
        direct.walk(goal,speed);
        for(auto& wall:walls) if(!wall.clears(p.pos,direct)){
            double cross=(goal.x-p.pos.x)*(wall.site.y-p.pos.y)-(goal.y-p.pos.y)*(wall.site.x-p.pos.x);
            side=cross>0?-1:1;
            auto local=wall.relative(p.pos);
            if(fabs(local.x)>wall.front && fabs(local.y)>wall.side-speed) angle+=side*(4*.245);
            break;
        }
    }
    if((crowd.blocked==3 || (rescueTrip && crowd.best+.15<distance)) && !passing &&
       !obstacles.empty() && detour()) return progress();
    for(double fraction:{1.,.52,.24}){
        double stride=std::min(speed*fraction,distance-std::max(0.,reach-.07));
        for(int offset:{0,1,-1,2,-2,3,-3,4,-4,5,-5,6,-6,7,-7,8,-8}){
            double direction=angle+side*offset*.245;
            Point endpoint{p.pos.x+stride*cos(direction),p.pos.y+stride*sin(direction)};
            if(!clear(endpoint)) continue;
            p.pos=endpoint;
            return progress();
        }
    }
    if(!hitResident && !crowd.blocked && !obstacles.empty() && detour()) return progress();
    // An urgent trip can start in a closing gap between two walls and a
    // tree. Extend the fan behind the traveller without relaxing any sweep.
    if(rescueTrip){
        for(double fraction:{1.,.52,.24}) for(int offset:{9,-9,10,-10,11,-11,12,-12,13}){
            double direction=angle+side*offset*.245;
            Point next{p.pos.x+speed*fraction*cos(direction),p.pos.y+speed*fraction*sin(direction)};
            if(!clear(next)) continue;
            p.pos=next;
            return progress();
        }
    }
    // Every heading and stride failed. Crowd recovery already handles temporary queues.
    if(!hitResident && index>=0 && index<size() && time>=warned[index]){
        signalDecision(index);
        p.remember("No clear step toward my goal");
    }
    return progress();
}
