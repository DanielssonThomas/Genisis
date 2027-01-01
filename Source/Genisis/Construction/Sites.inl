struct Lot {
    Point location{};
    Construction::Project project{};
    double score=-1.e8;
};
bool accessClear(Point pos,double radius) const {
    if(!reachable(pos) || flooded(pos) || lakeBank(pos)<radius ||
        fabs(pos.y-channel(pos.x))<2.8+radius || pos.distance({})<1.3+radius) return false;
    for(auto node:resources) if(pos.distance(node)<radius+1.15) return false;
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
bool fits(int i,Point at,const Construction::Project& lot) const {
    if(!lot.claimed() || lot.design>=Construction::Designs || lot.orientation<0 || lot.orientation>3) return false;
    auto door=lot.entry(at),pile=lot.pile(at),approach=lot.local(at,3.8);
    if(!accessClear(at,std::max(2.,kit[lot.plan().room].footprint*.5)) ||
       !accessClear(door,.65) || !accessClear(approach,.78) || !accessClear(pile,1.05)) return false;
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
    return true;
}
int extensionSide(int i) const {
    auto& p=people[i];
    auto& a=p.project;
    if(!permits(i,i,Alter) || !canWork(i,Build) || replayBeforeBays || !fireside || !a.claimed() || a.extension.side || p.work!=180 || p.house!=Hut || a.design!=Construction::Lodge ||
       p.guest<0 || p.bed>=0 || !p.consent || !p.skills[Timber] || !p.furniture[Roll] ||
       p.patching() || !available(i) || urgent(p) || kit[Roll].capacity<1) return 0;
    auto room=dwellingOccupancy(i);
    if(room.owner!=i || room.guest<0 || room.occupants()!=room.capacity || nearestWood(i)<0) return 0;
    bool need=false;
    for(int j=0;j<size();++j){
        auto& q=people[j];
        if(member(j) && i!=j && q.bed<0 && q.work<180 && p.pos.distance(q.pos)<=6 && sees(p,q.pos) && place(j)<0){
            need=true;
            break;
        }
    }
    if(!need) return 0;
    for(int side:{-1,1}){
        auto site=a.local(p.site,0,side*Construction::Extension::offset);
        auto ground=assessGround(site);
        // The two doors share the original stockpile. Keep the route between
        // their approach points clear, including the host's own reserved pile.
        if(!sees(p,site) || site.distance(p.site)<2*houseRadius || site.distance(a.pile(p.site))<houseRadius+1 ||
           a.entry(site).distance(a.pile(p.site))<2.1 ||
           !accessClear(a.local(site,3.8,-side*Construction::Extension::offset/2),.78)) continue;
        if(ground.supports(a.prepare) && fits(i,site,a)) return side;
    }
    return 0;
}
bool startExtension(int i){
    auto& p=people[i];
    int side=extensionSide(i);
    if(!side) return false;
    auto& a=p.project;
    a.extension.side=side;
    a.lastChange=time;
    if(replayBeforeSections) a.risk=std::max(a.risk,assessGround(a.bay(p.site)).hazard());
    explore(a.bay(p.site));
    p.task=Build;
    logEvent(i,Shelter,"Sleeping bay / footprint reserved");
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
    Lot best;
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
    for(int n=0;n<(exact?1:preview?512:144);++n){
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
        lot.design=preferred(i,risk);
        lot.risk=risk;
        lot.prepare=lot.design==Construction::Stilt || (risk>.26 && (p.skills[Masonry] || p.cold<.5));
        if(!ground.supports(lot.prepare)) continue;
        for(int d=0;d<4;++d){
            lot.orientation=d;
            double value=score+2-.08*lot.entry(at).distance({});
            if(value<=best.score || (!preview && !fits(i,at,lot))) continue;
            lot.choice=neighbour>=0 && (p.social>.56 || friends>0)?"Near "+people[neighbour].name:
                p.social<.38?"Quiet edge":haul<10?"Short timber haul":water>0 && water<11?"Near water":"Easy access";
            lot.choice+=risk>.26?(lot.prepare?" / drain":" / soft"):haul>14?" / long haul":" / firm";
            best={at,lot,value};
        }
    }
    return best;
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
