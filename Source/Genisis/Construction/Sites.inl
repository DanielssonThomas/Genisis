// M5 seam. Heights from Watershed are centimetres, positions are metres.
Construction::GroundAssessment assessGround(Point at) const {
    double x=at.x,y=at.y;
    double slope=std::min(1.,std::hypot(relief(x+2,y)-relief(x-2,y),relief(x,y+2)-relief(x,y-2))/400);
    double bank=std::min(lakeBank(at),fabs(y-channel(x))-2.8);
    double flood=std::clamp(1-bank/6.,0.,1.);
    bool marsh=region(at)==Marsh,rock=region(at)==Ridge;
    if(marsh) flood=std::max(flood,std::clamp(1-fabs(x)/9.,0.,1.));
    double wet=std::min(1.,(marsh?.68:rock?.1:.22)+mud*.18+flood*.3);
    return {rock?.95:marsh?.38:.81-.25*slope,wet,rock?.92:marsh?.26:.74,
        flood,slope,std::clamp(1-.55*slope-.35*flood-.25*wet,0.,1.)};
}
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
        if(q.pos.distance(at)<houseRadius) return false;
        if(!q.project.claimed() && !q.work && !q.wood) continue;
        if(q.site.distance(at)<2*houseRadius+1) return false;
        for(auto a:{door,pile,approach}){
            if(q.site.distance(a)<houseRadius+1) return false;
            if(!q.project.claimed()) continue;
            for(auto b:{q.project.entry(q.site),q.project.pile(q.site),q.project.local(q.site,3.8)})
                if(at.distance(b)<houseRadius+1 || a.distance(b)<2.1) return false;
        }
    }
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
Lot survey(int i,bool preview=false,const Point* exact=nullptr) const {
    auto& p=people[i];
    Lot best;
    int stand=nearestWood(i);
    if(!preview && (stand<0 || !p.skills[Branches] || p.bed>=0 || urgent(p))) return best;
    // Sample the observer's local disk only. Test the expensive approaches on contenders.
    for(int n=0;n<(exact?1:preview?512:144);++n){
        double angle=n*2.39996323+p.id*.37;
        double radius=4.5+(preview?20.:17.5)*(n%43)/42.;
        Point at=exact?*exact:Point{p.pos.x+radius*cos(angle),p.pos.y+radius*sin(angle)};
        if(!sees(p,at) || (preview?!openSite(i,at):at.distance({})<4) ||
            fabs(at.y-1.6*sin(.32*at.x))<2.7) continue;
        auto ground=assessGround(at);
        if(ground.slope>.46 || ground.flood>.78 || ground.suitability<.34) continue;
        double risk=ground.hazard(), caution=.25+p.skill*.016+p.forgive*.18;
        double walk=p.pos.distance(at);
        double haul=stand>=0?trees[stand].pos.distance(at):walk;
        double water=p.known[0]?at.distance(resources[0]):0;
        double path=fabs(at.y-1.6*sin(.32*at.x));
        double friends=0,nearest=19;
        int neighbour=-1;
        for(int j=0;j<size();j++){
            auto& q=people[j];
            if(i==j || (!q.project.claimed() && !q.work && !q.wood) || !sees(p,q.site)) continue;
            double distance=at.distance(q.site);
            if(distance<nearest){nearest=distance;neighbour=j;}
            friends+=std::max(0.,14.-distance)*(p.ties[j].trust-p.ties[j].anger+(p.proposal==j));
        }
        double danger=0;
        for(auto& b:beasts) if(!b.prey() && b.awayUntil<=time && sees(p,b.pos))
            danger+=std::max(0.,13.-at.distance(b.pos));
        double score=ground.suitability*9-caution*(risk*22+danger)-.17*walk
            -haul*(.66-.01*p.strength)-.13*water-.23*path+(1-2*p.social)*nearest+friends;
        if(score+2<=best.score) continue;
        Construction::Project lot;
        lot.design=preferred(i,risk);
        lot.risk=risk;
        lot.prepare=lot.design==Construction::Stilt || (risk>.26 && (p.skills[Masonry] || p.cold<.5));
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
bool claim(int i,const Lot& lot){
    auto& p=people[i];
    if(p.project.claimed() || p.work || p.wood || !fits(i,lot.location,lot.project) ||
        !sees(p,lot.location) || p.bed>=0 || urgent(p) || nearestWood(i)<0 ||
        !p.skills[Branches] || lot.project.design!=preferred(i,assessGround(lot.location).hazard())) return false;
    auto next=lot.project;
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
