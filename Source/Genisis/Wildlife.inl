static constexpr int chartWidth=100;
std::bitset<chartWidth*chartWidth> explored;
static int chartCell(double v){return std::clamp(int((v+500)/10),0,chartWidth-1);}
static Point centreOfCell(int x,int y){return {10.*x-495,10.*y-495};}
bool revealed(Point spot) const {
    return explored[chartCell(spot.x)+chartWidth*chartCell(spot.y)];
}
void explore(Point spot){
    int cx=chartCell(spot.x),cy=chartCell(spot.y);
    for(int y=std::max(0,cy-2);y<=std::min(chartWidth-1,cy+2);++y)
        for(int x=std::max(0,cx-2);x<=std::min(chartWidth-1,cx+2);++x)
            if(spot.distance(centreOfCell(x,y))<=19) explored.set(x+y*chartWidth);
}

enum Species { Hare, Boar, Bear };
struct Beast {
    Point pos;
    int kind=Hare,awayUntil=0,opponent=-1,resolve=0,keeper=-1;
};
std::vector<Beast> beasts;
int encounterAt=-1,combatant=-1;
std::string instinct;
int wound[30]{},herd[30]{};
static constexpr const char* wounds[]={"","Bleeding","Broken ribs","Infection","Concussion"};

void stockWilds(){
    explore({});
    std::mt19937 habitat(seed+817);
    for(int k=0;k<80;k++){
        double angle=k*2.39996;
        double radius=k<16?23+habitat()%15:50+habitat()%440;
        Point spot{radius*cos(angle),radius*sin(angle)};
        if(dryTreeSite(spot)) beasts.push_back({spot,k%4==0?Bear:k%3==0?Boar:Hare});
    }
}
void wildRecord(Record& r){
    r(explored,encounterAt,combatant,instinct,wound,herd);
    r.list(beasts,[&](Beast& b){r(b.pos.x,b.pos.y,b.kind,b.awayUntil,b.opponent,b.resolve,b.keeper);});
    if(!r.reading) return;
    auto validIndex=[&](int i){return i>=-1 && i<size();};
    bool ok=validIndex(combatant) && beasts.size()<=80;
    for(auto& b:beasts) ok=ok && reachable(b.pos) && b.kind>=Hare && b.kind<=Bear &&
        validIndex(b.opponent) && validIndex(b.keeper) && b.resolve>=0 && b.resolve<=6;
    for(int i=0;i<30;i++) ok=ok && wound[i]>=0 && wound[i]<=4 && herd[i]>=0 && herd[i]<=80;
    if(!ok) r.data.setstate(std::ios::failbit);
}
bool canAid(int j,int i) const {
    auto& q=people[j];
    return i!=j && wound[i] && people[i].collapse>=5 && q.pos.distance(people[i].pos)<=3 &&
        q.partner<0 && !q.load && !q.collapse && q.job.other<0 && trips[j].guide<0 &&
        !urgent(q) && q.task!=Sleep;
}
void giveAid(int j,int i){
    auto& q=people[j];
    cancelJob(j);
    if(q.source>=0) release(j);
    q.task=Rest;
    q.helped=i;
    q.helpedAt=time;
    people[i].collapse-=4;
    recordReflection(j,"First aid","My work can wait. They need someone here.",i);
    note(j,"helped dress a wound");
}
void aidWounded(int i){
    if(!people[i].collapse){wound[i]=0;return;}
    for(int j=0;j<size();j++){
        if(controlled[j] || !canAid(j,i) || people[j].assist(i)<.45) continue;
        giveAid(j,i);
        break;
    }
}
void defend(int i,Beast& b){
    auto& p=people[i];
    if(b.opponent<0){
        cancelJob(i);
        release(p.partner>=0 && p.source<0?p.partner:i);
        encounterAt=time;
        combatant=b.opponent=i;
        wound[i]=1+(seed+i+time/60)%4;
        b.resolve=b.kind==Bear?6:4;
        instinct=b.kind==Bear?"A bear! Protect my head. ":"Boar! Stay clear of those tusks. ";
        instinct+=p.skills[StoneAxe]?"Swing my stone axe.":p.tool?"Strike with my stone tool.":p.stone?"Use this rock.":"Only my fists. Guard and strike.";
        recordReflection(i,"Defend",instinct);
        note(i,instinct);
    }
    b.resolve-=1+int(p.tool || p.stone)+int(p.skills[Defence])+int(p.skills[StoneAxe]);
    p.task=Rest;
    p.collapse=18;
    p.injury=30;
    p.symptom=wounds[wound[i]];
    if(b.resolve>0) return;
    b.resolve=0;
    b.opponent=-1;
    b.awayUntil=time+300;
    if(p.spaceLeft()>=.2){
        if(!p.provisions) p.foodExpiry=time+600;
        ++p.provisions;
    }
    note(i,"survived attack / "+p.symptom);
    logEvent(i,Needs,p.last);
}
void wildlifeStep(){
    for(int i=0;i<size();++i){
        explore(people[i].pos);
        if(wound[i]) aidWounded(i);
    }
    for(auto& b:beasts){
        if(b.keeper>=0){
            auto& farmer=people[b.keeper];
            if(time%120==0 && farmer.pos.distance(b.pos)<4 && farmer.hunger>.25){
                farmer.hunger=0;
                note(b.keeper,"fed from the herd");
            }
            continue;
        }
        if(b.opponent>=0){defend(b.opponent,b);continue;}
        if(b.awayUntil && time==b.awayUntil){
            for(int n=0;n<12;n++){
                double a=(time+n)*2.39996;
                Point site{38*cos(a),38*sin(a)};
                if(dryTreeSite(site)){b.pos=site;break;}
            }
        }
        if(time<b.awayUntil) continue;
        int closest=-1;
        double range=6;
        for(int i=0;i<size();++i){
            double d=b.pos.distance(people[i].pos);
            if(d<range){closest=i;range=d;}
        }
        if(closest<0) continue;
        auto& p=people[closest];
        if(b.kind==Hare && p.skills[Snaring] && p.fibre && p.sticks && !p.collapse){
            --p.fibre;
            --p.sticks;
            b.keeper=closest;
            ++herd[closest];
            note(closest,"snared hare / began raising livestock");
            logEvent(closest,Learning,p.last);
        } else if(b.kind==Hare || p.collapse || trips[closest].guide>=0 || p.job.other>=0){
            Point escape=b.pos;
            double direction=atan2(b.pos.y-p.pos.y,b.pos.x-p.pos.x);
            for(double offsetAngle:{0.,1.4,-1.4,2.4,-2.4}){
                Point next{escape.x+5*cos(direction+offsetAngle),escape.y+5*sin(direction+offsetAngle)};
                if(dryTreeSite(next)){b.pos=next;break;}
            }
        } else if(range<2) defend(closest,b);
        else {
            Point next=b.pos;
            next.walk(p.pos,1.8);
            if(dryTreeSite(next)) b.pos=next;
        }
    }
}
