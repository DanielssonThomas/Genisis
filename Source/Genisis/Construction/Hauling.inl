// Timber work uses personally observed landmarks. Local collision checks still
// own every stride. Historical tapes preserve the original straight-line policy.
bool replayBeforeJourneys=false;
bool routeTimber() const {return terrainVersion>=CampTerrain && !replayBeforeJourneys;}
double walkingSpeed(const Person& p,Point pos) const {
    return 1.3*(legacy?1.:.77+p.stamina*.004-p.tired*.15)/(1+mud*(pos.y>0?.7:.15)+p.cold*.4);
}
static double returnPace(bool paired){return paired?.9:.65;}
static double slopeCost(double rise){
    // Relief uses centimetres. Climbing costs more than descending.
    return rise>0?rise*.055:-rise*.012;
}
double gradeCost(Point from,Point to) const {
    return 1+slopeCost(relief(to.x,to.y)-relief(from.x,from.y))/std::max(.01,from.distance(to));
}
struct TimberLeg {
    double metres=0,seconds=0;
    int via=-1;
    double steepest=0; // Absolute rise in metres per horizontal metre.
};
TimberLeg walkingLeg(const Person& p,Point from,Point to,double pace) const {
    const double length=from.distance(to);
    const int steps=std::max(1,int(std::ceil(length/4)));
    double height=relief(from.x,from.y);
    double seconds=0;
    double steepest=0;
    const double stepMetres=length/steps;
    for(int k=1;k<=steps;++k){
        double t=double(k)/steps;
        Point sample{from.x+t*(to.x-from.x),from.y+t*(to.y-from.y)};
        if(flooded(sample) || !reachable(sample)) return {length,std::numeric_limits<double>::infinity()};
        double next=relief(sample.x,sample.y);
        if(stepMetres>0) steepest=std::max(steepest,std::abs(next-height)*.01/stepMetres);
        seconds+=(stepMetres+slopeCost(next-height))/(walkingSpeed(p,sample)*pace);
        height=next;
    }
    return {length,seconds,-1,steepest};
}
TimberLeg timberLeg(const Person& p,Point from,Point to,double pace) const {
    auto best=walkingLeg(p,from,to,pace);
    // Compare the direct walk with one bend at a remembered landmark. This
    // bounds the work independently of map area, without a per-step search.
    for(int k=0;k<int(resources.size());++k){
        if(!p.known[k]) continue;
        auto at=resources[k];
        if(from.distance(at)<2 || at.distance(to)<2 ||
            from.distance(at)+at.distance(to)>=best.seconds*1.6*pace) continue;
        auto first=walkingLeg(p,from,at,pace);
        auto last=walkingLeg(p,at,to,pace);
        if(first.seconds+last.seconds<best.seconds)
            best={first.metres+last.metres,first.seconds+last.seconds,k,std::max(first.steepest,last.steepest)};
    }
    return best;
}
Person::TimberJourney estimateHaul(const Person& p,int source,int units) const {
    Point stand=trees[source].pos;
    Point home=p.project.claimed()?p.project.pile(p.site):p.site;
    auto outward=timberLeg(p,p.pos,stand,1.);
    auto back=timberLeg(p,stand,home,returnPace(units==3));
    if(!std::isfinite(outward.seconds+back.seconds)) return {};
    int seconds=std::max(1,int(std::ceil(outward.seconds)+std::ceil(back.seconds)));
    return {source,time,-1,seconds,units,0,outward.metres+back.metres,outward.via,back.via};
}
int preferredStand(const Person& p,bool includeRemembered) const {
    int best=-1;
    double cost=std::numeric_limits<double>::infinity();
    for(int k:p.discovered){
        const auto& stand=trees[k];
        // A map entry says where to look. Only a visible stand confirms the
        // current reservation and how many logs remain there.
        const bool visible=sees(p,stand.pos);
        if(!visible && !includeRemembered) continue;
        if(visible && !availableTimber(stand)) continue;
        auto route=estimateHaul(p,k,visible?haulUnits(p,stand):1);
        if(!route.units) continue;
        double perLog=double(route.seconds)/route.units;
        if(perLog<cost){cost=perLog;best=k;}
    }
    return best;
}
bool beginJourney(int i,int k){
    auto& p=people[i];
    if(routeTimber()) p.journey=estimateHaul(p,k,haulUnits(p,trees[k]));
    return !routeTimber() || p.journey.units>0;
}
void cancelJourney(Person& p) const {
    if(p.journey.started>=0 && p.journey.finished<0) p.journey.finished=time;
}
bool walkHaul(Person& p,Point goal,double speed,int& via){
    if(via>=0){
        if(!flooded(resources[via]) && !navigate(p,resources[via],speed)) return false;
        via=-1;
        return false;
    }
    return navigate(p,goal,speed);
}
bool validJourney(const Person& p) const {
    const auto& j=p.journey;
    if(j.started==-1) return j.source==-1 && j.finished==-1 && !j.seconds && !j.units &&
        !j.delivered && j.metres==0 && j.outbound==-1 && j.inbound==-1;
    auto known=[&](int k){return k==-1 || (k>=0 && k<int(resources.size()) && p.known[k]);};
    if(j.finished<0 && !(p.task==Deliver || ((p.task==Gather || p.task==Lift || p.task==Carry) && j.source==p.source))) return false;
    return j.source>=0 && j.source<int(trees.size()) && j.started>=0 && j.started<=time &&
        (j.finished==-1 || (j.finished>=j.started && j.finished<=time)) &&
        j.seconds>0 && j.units>=1 && j.units<=3 && std::isfinite(j.metres) && j.metres>=0 &&
        (j.delivered==0 || (j.finished>=0 && j.delivered==j.units)) && known(j.outbound) && known(j.inbound);
}
