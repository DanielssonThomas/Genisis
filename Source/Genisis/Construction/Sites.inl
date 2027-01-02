bool historicalRooms=false;
struct Lot {
    Point location{};
    Construction::Project project{};
    double score=-1.e8;
};
bool accessClear(Point pos,double radius) const {
    if(!reachable(pos) || flooded(pos) || lakeBank(pos)<radius ||
        fabs(pos.y-channel(pos.x))<2.8+radius || pos.distance({})<1.3+radius) return false;
    for(auto node:resources) if(pos.distance(node)<radius+1.15) return false;
    if(!historicalRooms){
        for(auto& seam:deposits) if(seam.units>0 && pos.distance(seam.pos)<radius) return false;
        for(auto& person:people){
            for(auto& drop:person.deposits) if(drop.goods.units && pos.distance(drop.pos)<radius) return false;
            for(auto& item:person.equipment) if(pos.distance(item.pos)<radius) return false;
        }
    }
    for(int k=0;k<90;k++) if(pos.distance(trees[k].pos)<radius+trunk) return false;
    // Recoverable drops share the stand index. A solid lot would block pickup.
    for(int x=cell(pos.x-radius);x<=cell(pos.x+radius);++x){
        for(int y=cell(pos.y-radius);y<=cell(pos.y+radius);++y){
            auto bucket=cells.find({x,y});
            if(bucket==cells.end()) continue;
            for(int id:bucket->second){
                const auto& stand=trees[id];
                if(id>=90 && stand.stock>0 && stand.pos.distance(pos)<radius) return false;
            }
        }
    }
    bool free=true;
    nearbyTrunks(pos,radius+trunk,[&](Point t){if(t.distance(pos)<radius+trunk) free=false;});
    return free;
}
bool timberClear(Point center,const Construction::Project& lot,double depth,double width) const {
    if(historicalRooms) return true;
    using Construction::DroppedLog;
    Point extent=lot.out().x?Point{depth,width}:Point{width,depth};
    double dx=extent.x+DroppedLog::reach,dy=extent.y+DroppedLog::reach;
    for(int x=cell(center.x-dx);x<=cell(center.x+dx);++x){
        for(int y=cell(center.y-dy);y<=cell(center.y+dy);++y){
            auto bucket=cells.find({x,y});
            if(bucket==cells.end()) continue;
            for(int id:bucket->second){
                const auto& stand=trees[id];
                // Grove draws timber at original stands as well as drops.
                if(stand.stock<=0 || stand.bearsFruit()) continue;
                Point delta{stand.pos.x-center.x,stand.pos.y-center.y};
                if(fabs(delta.x)>dx || fabs(delta.y)>dy) continue;
                for(int j=0;j<stand.stock;++j)
                    if(DroppedLog{j}.overlaps(delta,extent)) return false;
            }
        }
    }
    return true;
}
bool landingClear(Point at,const Construction::Project& lot,bool bay=false) const {
    Construction::Footprint room{at,lot,bay};
    using Plan=Interiors::Layout;
    double length=(Plan::landing+Plan::stairRun(lot.design==Construction::Stilt))*.01;
    auto center=lot.local(at,room.front+length*.5);
    return accessClear(center,std::hypot(length*.5,.64)+.01) && timberClear(center,lot,length*.5,.64);
}
// The recorded site, orientation and terrain determine the labour on reload.
// Each pass spans the same 18 units of preparation before the first footing.
int drainagePasses(Point at,const Construction::Project& lot,bool bay) const {
    if(bay || !lot.spacious || !lot.prepare) return 1;
    Construction::Footprint room{at,lot,false};
    for(int f:{-1,1}) for(int r:{-1,1})
        if(assessGround(lot.local(at,f*room.front,r*room.side)).marginalCorner()) return 2;
    return 1;
}
bool roomClear(int i,Point at,const Construction::Project& lot,bool bay) const {
    using namespace Construction;
    Interiors::Layout plan{bay};
    if(!plan.valid()) return false;
    Footprint room{at,lot,bay};
    // Test the corners against the terrain and cover the entire foundation
    // with overlapping clearances, including the space between the posts.
    double quarterRadius=std::hypot(room.front,room.side)*.5;
    for(int forward:{-1,1}) for(int right:{-1,1}){
        auto corner=lot.local(at,forward*room.front,right*room.side);
        auto quarter=lot.local(at,forward*room.front*.5,right*room.side*.5);
        auto ground=assessGround(corner);
        if(!ground.supports(lot.prepare) && (bay || !lot.prepare || !ground.marginalCorner())) return false;
        if(!accessClear(corner,.4) ||
           !accessClear(quarter,quarterRadius+.01)) return false;
    }
    // Cover the full width and length, from the sill to the bottom step.
    if(!timberClear(at,lot,room.front,room.side) || !landingClear(at,lot,bay)) return false;
    if(!bay){
        if(!accessClear(lot.local(at,-plan.rack.x*.01),1.) ||
           !accessClear(lot.local(at,-plan.rackStop.x*.01),1.) ||
           !accessClear(lot.local(at,-plan.privy.x*.01,plan.privy.y*.01),.9)) return false;
    }
    for(int j=0;j<size();++j){
        auto& neighbour=people[j];
        // The builder can claim at their own feet and walk out of the survey.
        if(member(j) && (j!=i || bay) && room.contains(neighbour.pos,.08)) return false;
        if(doorPlatform(j)){
            // A sleeping bay can belong to the same builder as the deck.
            const auto platform=DoorDeck::center(neighbour.site,neighbour.project);
            const double radius=DoorDeck::clearance();
            if(room.distance(platform)<radius || room.onLanding(platform,radius) ||
               lot.pile(at).distance(platform)<radius+pileClearance) return false;
        }
        if(j==i || (!neighbour.project.claimed() && !neighbour.work && !neighbour.wood)) continue;
        auto blocked=[&](Point site,bool extra){
            // Legacy sites and bays retain their historical working circle.
            if(room.distance(site)<houseRadius+1) return true;
            if(!neighbour.project.claimed()) return false;
            auto& other=neighbour.project;
            auto stops=[](Point center,const Project& project,bool services){
                std::vector<Point> result{project.entry(center),project.pile(center),project.local(center,3.8)};
                if(services){
                    auto rack=Interiors::Layout::rackStop,privy=Interiors::Layout::privy;
                    result.push_back(project.local(center,-rack.x*.01,rack.y*.01));
                    result.push_back(project.local(center,-privy.x*.01,privy.y*.01));
                }
                return result;
            };
            const auto theirs=stops(site,other,!extra && other.spacious);
            const bool enlarged=extra?other.extension.spacious:other.spacious;
            Footprint adjacent{site,other,extra};
            for(auto target:theirs) if(room.distance(target)<1.05) return true;
            for(auto target:stops(at,lot,!bay)){
                if(site.distance(target)<houseRadius+1 || (enlarged && adjacent.distance(target)<1.05)) return true;
                for(auto existing:theirs) if(target.distance(existing)<2.1) return true;
            }
            return false;
        };
        if(blocked(neighbour.site,false) ||
           (neighbour.project.extension.side && blocked(neighbour.project.bay(neighbour.site),true))) return false;
    }
    return true;
}
bool fits(int i,Point at,const Construction::Project& lot,bool bay=false) const {
    if(!lot.claimed() || lot.design>=Construction::Designs || lot.orientation<0 || lot.orientation>3) return false;
    auto door=lot.entry(at),pile=lot.pile(at),approach=lot.local(at,3.8);
    if(!accessClear(at,std::max(2.,kit[lot.plan().room].footprint*.5)) ||
       !accessClear(door,.65) || !accessClear(approach,.78) || !accessClear(pile,Construction::pileClearance)) return false;
    for(int j=0;j<size();++j){
        if(i==j) continue;
        auto& q=people[j];
        if(member(j) && q.pos.distance(at)<houseRadius) return false;
        if(!q.project.claimed() && !q.work && !q.wood) continue;
        auto overlaps=[&](Point site){
            if(site.distance(at)<2*houseRadius+1) return true;
            for(auto a:{door,pile,approach}){
                if(site.distance(a)<houseRadius+1) return true;
                if(!q.project.claimed()) continue;
                for(auto b:{q.project.entry(site),q.project.pile(site),q.project.local(site,3.8)})
                    if(at.distance(b)<houseRadius+1 || a.distance(b)<2.1) return true;
            }
            return false;
        };
        if(overlaps(q.site) || (q.project.extension.side && overlaps(q.project.bay(q.site)))) return false;
    }
    return historicalRooms || roomClear(i,at,lot,bay);
}
// A survey is advisory. Recompute it at reservation, including the answer
// and actual sleeping place of the particular partner or child being helped.
bool historicalFamilySpace=false;
struct BaySurvey {
    int side;
    const char* reason;
};
BaySurvey surveyBay(int i,int resident=-1) const {
    auto& p=people[i];
    auto& a=p.project;
    if(!fireside || replayBeforeBays || !a.claimed() || a.extension.side || p.work!=180 ||
       p.house!=Hut || a.design!=Construction::Lodge || p.guest<0 || p.bed>=0)
        return {0,"Full / need bed"};
    auto room=dwellingOccupancy(i);
    if(room.owner!=i || room.guest<0 || room.occupants()!=room.capacity || p.patching())
        return {0,"Stay / check existing beds"};
    if(!p.consent || !permits(i,i,Alter)) return {0,"Stay / alteration declined"};
    if(!canWork(i,Build) || !available(i) || urgent(p)) return {0,"Stay / builder busy"};
    if(!p.skills[Timber]) return {0,"Stay / need timber skill"};
    if(!p.furniture[Roll] || kit[Roll].capacity<1) return {0,"Stay / need bedding"};

    // Care and household reviews are about one person. A different passer-by
    // must not stand in for someone who found a bed or declined to share.
    auto* home=household(i);
    bool need=false,declined=false;
    for(int j=0;j<size();++j){
        if(!historicalFamilySpace && resident>=0 && j!=resident) continue;
        auto& q=people[j];
        if(!member(j) || j==i || q.bed>=0 || q.work>=180 || p.pos.distance(q.pos)>6 ||
           !sees(p,q.pos) || place(j)>=0) continue;
        if(!historicalFamilySpace && home && (home->from==j || home->to==j) &&
           (!willingToShare(i,j) || !willingToShare(j,i) || separateHome(i) || separateHome(j))){
            declined=true;
            continue;
        }
        need=true;
        break;
    }
    if(!need) return {0,declined?"Stay / sharing declined":"Full / no nearby request"};
    if(nearestWood(i)<0) return {0,"Stay / no timber route"};
    for(int side:{-1,1}){
        auto site=a.local(p.site,0,side*Construction::Extension::offset);
        auto ground=assessGround(site);
        // The two doors share the original stockpile. Keep the route between
        // their approach points clear, including the host's own reserved pile.
        if(!sees(p,site) || site.distance(p.site)<2*houseRadius || site.distance(a.pile(p.site))<houseRadius+1 ||
           a.entry(site).distance(a.pile(p.site))<2.1 ||
           !accessClear(a.local(site,3.8,-side*Construction::Extension::offset/2),.78)) continue;
        if(ground.supports(a.prepare) && fits(i,site,a,true)) return {side,"Full / sleeping bay fits"};
    }
    return {0,"Stay / no clear bay site"};
}
int extensionSide(int i) const {return surveyBay(i).side;}
bool startExtension(int i,int resident=-1){
    auto& p=people[i];
    int side=surveyBay(i,resident).side;
    if(!side) return false;
    auto& a=p.project;
    a.extension.side=side;
    a.extension.spacious=!historicalRooms;
    a.lastChange=time;
    if(replayBeforeSections) a.risk=std::max(a.risk,assessGround(a.bay(p.site)).hazard());
    explore(a.bay(p.site));
    p.task=Build;
    if(historicalFamilySpace || resident<0) logEvent(i,Shelter,"Sleeping bay / footprint reserved");
    else logEvent(i,Shelter,"Sleeping bay / full home, one more bed needed",resident);
    return true;
}
int preferred(int i,double risk) const {
    using namespace Construction;
    auto& p=people[i];
    for(int design:{Stilt,Lodge}){
        auto& plan=plans[design];
        auto& bill=kit[plan.room];
        if(p.skills[plan.knowledge] && p.skills[Rope] && p.sticks>=bill.wood &&
            p.stone>=bill.stone && p.fibre>=bill.fibre && (design!=Stilt || risk>.22)) return design;
    }
    return p.cold>.52 || p.stamina+p.strength<40 || (p.social<.42 && risk<.25)?Bough:Byre;
}
Lot survey(int i,bool preview=false,const Point* exact=nullptr,bool leaving=false) const {
    auto& p=people[i];
    Lot best,foundation;
    // An opening marker is a visible clearing to investigate, never a reservation.
    double outlook=-1;
    int stand=nearestWood(i);
    if(!preview && (stand<0 || !p.skills[Branches] || (p.bed>=0 && !leaving) || urgent(p))) return best;
    // The observer and neighbouring sites stay fixed while this survey scores lots.
    std::vector<int> visibleNeighbours;
    for(int j=0;j<size();++j){
        auto& q=people[j];
        if(i!=j && (q.project.claimed() || q.work || q.wood) && sees(p,q.site))
            visibleNeighbours.push_back(j);
    }
    // Sample the observer's local disk only. Test the expensive approaches on contenders.
    // Leaving a host requires a viable destination before releasing the bed.
    constexpr int surveySize=144;
    const int initial=exact?1:preview?512:leaving && !historicalRooms?2*surveySize:surveySize;
    // Before paying for extra drainage, search the same disk more densely.
    const int samples=exact || preview || historicalRooms?initial:4*surveySize;
    for(int n=0;n<samples;++n){
        if(n==initial && (best.project.claimed() || !foundation.project.claimed())) break;
        double angle=n*2.39996323+p.id*.37;
        double radius=4.5+(preview?20.:17.5)*(n%43)/42.;
        Point at=exact?*exact:Point{p.pos.x+radius*cos(angle),p.pos.y+radius*sin(angle)};
        if(!sees(p,at) || (preview?!openSite(i,at):at.distance({})<4) ||
            fabs(at.y-1.6*sin(.32*at.x))<2.7) continue;
        auto ground=assessGround(at);
        if(preview && !best.project.claimed() && ground.suitability>outlook){
            outlook=ground.suitability;
            best.location=at;
        }
        double risk=ground.hazard(), caution=.25+p.skill*.016+p.forgive*.18;
        if(!ground.supports(true)) continue;
        double walk=p.pos.distance(at);
        double haul=stand>=0?trees[stand].pos.distance(at):walk;
        double water=p.known[0]?at.distance(resources[0]):0;
        double path=fabs(at.y-1.6*sin(.32*at.x));
        double friends=0,nearest=19;
        int neighbour=-1;
        for(int j:visibleNeighbours){
            auto& q=people[j];
            double distance=at.distance(q.site);
            if(distance<nearest){nearest=distance;neighbour=j;}
            friends+=std::max(0.,14.-distance)*(p.ties[j].trust-p.ties[j].anger+(p.proposal==j));
        }
        double danger=0;
        for(auto& b:beasts) if(!b.prey() && !nursing(b) && b.awayUntil<=time && sees(p,b.pos))
            danger+=std::max(0.,13.-at.distance(b.pos));
        double score=ground.suitability*9-caution*(risk*22+danger+ground.preparation)-.17*walk
            -haul*(.66-.01*p.strength)-.13*water-.23*path+(1-2*p.social)*nearest+friends;
        if(score+2<=best.score) continue;
        Construction::Project lot;
        lot.spacious=!historicalRooms;
        lot.design=preferred(i,risk);
        lot.risk=risk;
        lot.prepare=lot.design==Construction::Stilt || (risk>.26 && (p.skills[Masonry] || p.cold<.5));
        if(!ground.supports(lot.prepare)) continue;
        for(int d=0;d<4;++d){
            lot.orientation=d;
            double value=score+2-.08*lot.entry(at).distance({});
            if(value<=best.score || (!preview && !fits(i,at,lot))) continue;
            // Spend the second drainage pass only if no ordinary site fits.
            auto& candidate=drainagePasses(at,lot,false)>1?foundation:best;
            if(value<=candidate.score) continue;
            lot.choice=neighbour>=0 && (p.social>.56 || friends>0)?"Near "+people[neighbour].name:
                p.social<.38?"Quiet edge":haul<10?"Short timber haul":water>0 && water<11?"Near water":"Easy access";
            lot.choice+=risk>.26?(lot.prepare?" / drain":" / soft"):haul>14?" / long haul":" / firm";
            candidate={at,lot,value};
        }
    }
    return !best.project.claimed() && foundation.project.claimed()?foundation:best;
}
bool claim(int i,const Lot& lot,bool leaving=false){
    auto& p=people[i];
    auto ground=assessGround(lot.location);
    if(p.project.claimed() || p.work || p.wood || !fits(i,lot.location,lot.project) ||
        !sees(p,lot.location) || (p.bed>=0 && (!leaving || !p.consent || !hosts(p.bed,i))) || urgent(p) || nearestWood(i)<0 ||
        !p.skills[Branches] || !ground.supports(lot.project.prepare) ||
        lot.project.design!=preferred(i,ground.hazard())) return false;
    if(p.bed>=0) leaveBed(i);
    auto next=lot.project;
    next.spacious=!historicalRooms;
    next.risk=ground.hazard();
    next.practice=p.project.practice;
    next.trips=p.project.trips;
    next.lastChange=time;
    p.project=next;
    p.site=lot.location;
    explore(p.site);
    logEvent(i,Shelter,std::string(next.plan().label)+" / "+next.choice);
    return true;
}
bool chooseSite(int i){
    auto& p=people[i];
    if(!fireside || p.project.claimed() || p.work || p.wood) return true;
    if(time<p.project.revisit) return false;
    if(claim(i,survey(i))) return true;
    if(!p.project.revisit || time-p.project.lastChange>=180){
        logEvent(i,Shelter,p.bed>=0?"Sharing a bed / building deferred":nearestWood(i)<0?
            "Waiting for visible timber":"Postponed / no safe lot with clear access");
        p.project.lastChange=time;
    }
    p.project.revisit=time+20;
    return false;
}
