// Eight cells per 64 m resource chunk. Legacy charts retain their original
// origin, centres, reveal radius and serialized bit order.
static constexpr int chartWidth=100;
static constexpr int continentWidth=Terrain::halfExtent*2/8;
int chartSize() const {return continental()?continentWidth:chartWidth;}
int chartScale() const {return continental()?8:10;}
struct ChartMask {
    std::vector<bool> bits=std::vector<bool>(chartWidth*chartWidth);
    void reset(){std::fill(bits.begin(),bits.end(),false);}
    void set(){std::fill(bits.begin(),bits.end(),true);}
    void set(int index){bits[index]=true;}
    bool operator[](int index) const {return bits[index];}
    bool operator==(const ChartMask&) const =default;
};
ChartMask explored;
void sizeChart(){
    const int side=chartSize();
    explored.bits.assign(side*side,false);
}
int chartCell(double v) const {
    // Offset after flooring so nextafter(2048,0) stays in column 511.
    if(!continental()) return std::clamp(int((v+500)/10),0,chartWidth-1);
    return std::clamp(int(std::floor(v/chartScale()))+chartSize()/2,0,chartSize()-1);
}
Point centreOfCell(int x,int y) const {
    double span=chartScale();
    return {span*(x+.5)-mapRadius(),span*(y+.5)-mapRadius()};
}
bool revealed(Point spot) const {
    if(continental() && !withinMap(spot)) return false;
    return explored[chartCell(spot.x)+chartSize()*chartCell(spot.y)];
}
void explore(Point spot){
    if(continental() && !withinMap(spot)) return;
    int cx=chartCell(spot.x),cy=chartCell(spot.y);
    int radius=continental()?3:2;
    int width=chartSize();
    for(int y=std::max(0,cy-radius);y<=std::min(width-1,cy+radius);++y)
        for(int x=std::max(0,cx-radius);x<=std::min(width-1,cx+radius);++x)
            if(spot.distance(centreOfCell(x,y))<=19) explored.set(x+y*width);
}

enum Species { Hare, Boar, Bear, Deer, Fox };
static_assert(std::size(gameProducts)==Fox+1);
enum class AnimalStage { Nursing, Juvenile, Adult };
enum class AnimalLoss { None, Harvest, Age, Orphaned, Scarcity };
struct Beast {
    Point pos;
    int kind=Hare,awayUntil=0,opponent=-1,resolve=0,keeper=-1;
    double hunger=0,thirst=0,fatigue=0;
    std::string activity="Roaming";
    Point rangeGoal{};
    int id=0,born=0,dam=0,sire=0,mate=0,due=0;
    bool female=false,dispersing=false;
    AnimalLoss loss=AnimalLoss::None;
    int fedAt=0;
    int legacyAway=0; // Preserved only for exact projection onto an earlier schema.
    bool living() const {return loss==AnimalLoss::None;}
    bool prey() const {return kind==Hare || kind==Deer || kind==Fox;}
    const char* species() const {return gameProducts[kind].species;}
    const char* threat() const {return kind==Bear?"Predator":kind==Boar?"Defends territory":"Flees";}
    const char* yieldName() const {return kind==Hare?"Live herd or meat, hide, bone":"Meat, hide, bone";}
};
std::vector<Beast> beasts;
int encounterAt=-1,combatant=-1;
std::string instinct;
std::vector<int> wound,herd;
static constexpr const char* wounds[]={"","Bleeding","Broken ribs","Infection","Concussion"};

#include "Environment/Regional.inl"
#include "Environment/Fauna.inl"
#include "Environment/AnimalFamilies.inl"
void stockWilds(){
    explore({});
    if(ecology()){populate();seedWildlife();return;}
    std::mt19937 habitat(seed+817);
    for(int k=0;k<80;k++){
        double angle=k*2.39996;
        double radius=k<16?23+habitat()%15:50+habitat()%440;
        Point spot{radius*cos(angle),radius*sin(angle)};
        if(dryTreeSite(spot)) beasts.push_back({spot,k%4==0?Bear:k%3==0?Boar:k%5==1?Deer:Hare});
    }
    seedWildlife();
}
int adversary=-1,rival=-1,helper=-1,turnRound=0,truceUntil=0;
std::string stance,assistance;
bool tactical() const {return adversary>=0 || rival>=0;}
int turnActor() const {
    if(!tactical()) return -1;
    if(stance.empty()) return combatant;
    if(assistance.empty()) return rival>=0?rival:helper;
    return -1;
}
void wildRecord(Record& r,int schema,int width){
    if(r.reading) sizeChart();
    if(continental()){
        // One fixed-width hex digit per four discoveries. Reject truncation
        // before consuming any of the following encounter fields.
        std::string mask;
        if(!r.reading){
            mask.reserve(continentWidth*continentWidth/4);
            for(int i=0;i<continentWidth*continentWidth;i+=4){
                unsigned digit=0;
                for(int bit=0;bit<4;++bit) if(explored[i+bit]) digit|=1u<<bit;
                mask.push_back("0123456789abcdef"[digit]);
            }
        }
        r(mask);
        if(r.reading){
            if(mask.size()!=continentWidth*continentWidth/4){
                r.data.setstate(std::ios::failbit);
                return;
            }
            int i=0;
            for(char c:mask){
                int digit=c>='0' && c<='9'?c-'0':c>='a' && c<='f'?10+c-'a':-1;
                if(digit<0){r.data.setstate(std::ios::failbit);return;}
                for(int bit=0;bit<4;++bit) explored.bits[i++]=(digit&(1<<bit))!=0;
            }
        }
    } else {
        std::bitset<chartWidth*chartWidth> old;
        if(!r.reading) for(int i=0;i<int(old.size());++i) old[i]=explored[i];
        r(old);
        if(r.reading) for(int i=0;i<int(old.size());++i) explored.bits[i]=old[i];
    }
    r(encounterAt,combatant,instinct);
    r.slots(wound,width);
    r.slots(herd,width);
    const unsigned limit=schema>=WildlifeSchema?animalLimit:80;
    r.list(beasts,[&](Beast& b){
        int& away=!r.reading && schema<WildlifeSchema && b.legacyAway?b.legacyAway:b.awayUntil;
        r(b.pos.x,b.pos.y,b.kind,away,b.opponent,b.resolve,b.keeper);
    },limit);
    if(schema>=14){
        r(adversary,rival,helper,turnRound,truceUntil,stance,assistance);
        for(auto& b:beasts) r(b.hunger,b.thirst,b.fatigue,b.activity);
    } else if(r.reading){
        // Older saves could have multiple partially resolved attacks. Resume the first.
        for(int k=0;k<int(beasts.size());++k){
            auto& b=beasts[k];
            if(b.opponent<0) continue;
            if(adversary<0){adversary=k;combatant=b.opponent;turnRound=1;}
            else {b.opponent=-1;b.resolve=0;}
        }
    }
    if(schema>=18 && ecology()) for(auto& b:beasts) r(b.rangeGoal.x,b.rangeGoal.y);
    if(schema>=HuntingSchema) r(quarryId);
    if(schema>=KeeperSchema) for(auto& b:beasts) if(b.keeper>=0) r(b.fedAt);
    if(!r.reading) return;
    auto validIndex=[&](int i){return i>=-1 && i<size();};
    bool ok=validIndex(combatant) && beasts.size()<=limit && validIndex(rival) && validIndex(helper) &&
        adversary>=-1 && adversary<int(beasts.size()) && turnRound>=0 && turnRound<=4;
    if(tactical()) ok=ok && combatant>=0 && turnRound>0 && rival!=combatant && helper!=combatant &&
        (adversary<0 || (rival<0 && beasts[adversary].opponent==combatant)) &&
        (rival<0 || helper<0);
    if(hunting()){
        ok=ok && schema>=HuntingSchema && adversary>=0 && adversary<int(beasts.size()) &&
            beasts[adversary].prey() && helper<0 && turnRound==1 && assistance.empty() &&
            (stance.empty() || stance=="withdraw" || stance=="hunt" || stance=="snare");
    }else if(tactical()){
        ok=ok && (stance.empty() || stance=="guard" || stance=="strike" || stance=="withdraw" ||
                 (rival>=0 && stance=="calm"));
        if(!assistance.empty()) ok=ok && !stance.empty() && (rival>=0?
            assistance=="guard" || assistance=="strike" || assistance=="withdraw" || assistance=="calm":
            helper>=0 && (assistance=="cover" || assistance=="distract" || assistance=="stand-clear"));
    } else ok=ok && helper<0 && stance.empty() && assistance.empty() && turnRound==0;
    for(auto& b:beasts) ok=ok && reachable(b.pos) && b.kind>=Hare && b.kind<=(ecology()?Fox:Deer) && reachable(b.rangeGoal) &&
        ((b.kind!=Deer && b.kind!=Fox) || (b.keeper==-1 && (b.opponent==-1 || hunting()))) &&
        b.hunger>=0 && b.hunger<=1 && b.thirst>=0 && b.thirst<=1 && b.fatigue>=0 && b.fatigue<=1 &&
        validIndex(b.opponent) && (b.opponent<0 || (adversary>=0 && &b==&beasts[adversary] && b.resolve>0)) && validIndex(b.keeper) && b.resolve>=0 && b.resolve<=6;
    for(int i=0;i<size();i++) ok=ok && wound[i]>=0 && wound[i]<=4 && herd[i]>=0 && herd[i]<=int(limit);
    if(!ok) r.data.setstate(std::ios::failbit);
}
bool canAid(int j,int i) const {
    auto& q=people[j];
    if(!adult(i) || !adult(j) || i==j) return false;
    if(!replayBeforeCare && household(i) && household(i)==household(j)) return mayOfferCare(j,i);
    if(!replayBeforeCare && people[i].careSeconds) return false;
    return wound[i] && people[i].collapse>=5 && q.pos.distance(people[i].pos)<=3 &&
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
    if(!replayBeforeMortality) people[i].dressed=true;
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
#include "Environment/Hunting.inl"
#include "Environment/Keeping.inl"
#include "Encounters.inl"

void animalMove(Beast& b,Point goal,double speed){
    Point next=b.pos;
    next.walk(goal,speed);
    if(dryTreeSite(next)){moveAnimal(b,next);return;}
    // Drink on the dry side of a lake or seasonal channel, then turn along its edge.
    if(b.activity=="Seeking water" && (lakeBank(b.pos)<2.5 ||
       fabs(b.pos.y-channel(b.pos.x))<5.5 || (biome==Marsh && fabs(b.pos.x)<waterWidth(b.pos.y)+2))){
        b.thirst=0;
        b.activity="Drinking";
        return;
    }
    double heading=atan2(goal.y-b.pos.y,goal.x-b.pos.x);
    for(double offset:{1.2,-1.2,2.,-2.,3.14}){
        Point alternative{b.pos.x+speed*cos(heading+offset),b.pos.y+speed*sin(heading+offset)};
        if(dryTreeSite(alternative)){moveAnimal(b,alternative);return;}
    }
}
void scatter(Beast& b,Point danger){
    b.activity="Fleeing";
    double direction=atan2(b.pos.y-danger.y,b.pos.x-danger.x);
    for(double offset:{0.,1.4,-1.4,2.4,-2.4}){
        Point next{b.pos.x+5*cos(direction+offset),b.pos.y+5*sin(direction+offset)};
        if(dryTreeSite(next)){moveAnimal(b,next);return;}
    }
}
void forageWild(Beast& b,int index){
    bool tame=b.keeper>=0;
    auto niche=niches[b.kind];
    double cycle=cos((time%720-niche.peak*30)*.00872664626);
    double activity=ecology()?.85+.32*cycle:1.;
    b.hunger=std::min(1.,b.hunger+(ecology()?niche.food*activity:b.kind==Bear?.006:.003));
    b.thirst=std::min(1.,b.thirst+(ecology()?niche.water*activity:b.kind==Boar?.008:.004));
    if(b.fatigue>=(ecology()?.77+.13*cycle:.9) || (b.activity=="Resting" && b.fatigue>.05)){
        b.activity="Resting";
        b.fatigue-=.04;
        return;
    }
    b.fatigue+=ecology()?niche.tire/activity:b.kind==Hare?.009:.005;
    if(!tame && b.dispersing){
        b.activity="Dispersing";
        animalMove(b,b.rangeGoal,niche.pace);
        if(b.pos.distance(b.rangeGoal)<2) b.dispersing=false;
        return;
    }
    double heading=(index+time/18)*2.39996;
    Point home=tame?people[b.keeper].site:b.pos;
    double radius=tame?2.:b.kind==Bear?16.:7.;
    Point goal{home.x+radius*cos(heading),home.y+radius*sin(heading)};
    b.activity=tame?"Grazing near home":"Roaming";
    if(ecology() && !tame && b.thirst<=.6) goal=browse(b,index,b.hunger>.48);
    if(b.thirst>.6){
        b.activity="Seeking water";
        goal={b.pos.x,channel(b.pos.x)+(b.pos.y>channel(b.pos.x)?4.5:-4.5)};
        if(b.pos.distance(resources[0])<b.pos.distance(goal)) goal=resources[0];
        if(b.pos.distance(goal)<2){b.thirst=0;b.activity="Drinking";return;}
    } else if(b.hunger>.48){
        b.activity="Foraging";
        if(ecology() && !tame){
            if(b.pos.distance(goal)<2 || (time+index)%37==0){feedWild(b);return;}
            animalMove(b,goal,niche.pace*activity);
            return;
        }
        if(!tame && b.pos.distance(resources[1])<20) goal=resources[1];
        if(b.pos.distance(goal)<2 || (time+index)%23==0){
            b.hunger=0;
            b.activity=b.kind==Bear?"Eating berries":"Grazing";
            return;
        }
    }
    animalMove(b,goal,ecology()?niche.pace*activity:b.kind==Hare?.65:b.kind==Boar?.38:.5);
}
void wildlifeStep(DecisionFlags* busy=nullptr){
    reviewWildlife();
    for(int i=0;i<size();++i){
        if(!adult(i) || committedToTurn(i)) continue;
        explore(people[i].pos);
        if(wound[i]) aidWounded(i);
    }
    if(!tactical() && time>=truceUntil){
        for(int i=0;i<size();++i) for(int j=0;j<size();++j){
            if(!adult(i) || !adult(j) || i==j || people[i].ties[j].anger<.45 || people[i].collapse || people[j].collapse) continue;
            if(people[i].pos.distance(people[j].pos)<=2 && sees(people[i],people[j].pos)){
                beginEncounter(j,-1,i);
                return;
            }
        }
    }
    for(int k=0;k<int(beasts.size());++k){
        auto& b=beasts[k];
        if(k==adversary || !b.living() || time<b.awayUntil) continue;
        if(historicalWildlife && b.awayUntil){
            for(int n=0;n<12;n++){
                double angle=(time+n)*2.39996;
                Point site{38*cos(angle),38*sin(angle)};
                if(dryTreeSite(site)){b.pos=site;break;}
            }
            b.awayUntil=0;
        }
        if(b.keeper>=0){
            if(!historicalKeepers && !historicalWildlife){
                reviewKeeper(b,busy);
                continue;
            }
            if(committedToTurn(b.keeper)) continue;
            auto& farmer=people[b.keeper];
            if(time%120==0 && farmer.pos.distance(b.pos)<4 && farmer.hunger>.25 && b.hunger<.5){
                farmer.hunger=0;
                b.hunger=.55;
                note(b.keeper,"fed from the herd");
            }
            forageWild(b,k);
            continue;
        }
        if(nursing(b)){
            const auto* mother=animalById(b.dam);
            if(mother && mother->living() && mother->keeper<0){
                b.activity="Following";
                auto goal=followPoint(b,*mother);
                if(b.pos.distance(goal)>.4) animalMove(b,goal,niches[b.kind].pace*1.6);
            }else b.activity="Calling";
            continue;
        }
        int closest=-1;
        double range=ecology()?niches[b.kind].avoid:b.kind==Bear?8:b.kind==Boar?4:6;
        for(int i=0;i<size();++i){
            if(!adult(i) || committedToTurn(i)) continue;
            double d=b.pos.distance(people[i].pos);
            if(d<range){closest=i;range=d;}
        }
        if(b.prey()){
            Point danger=b.pos;
            double distance=range;
            for(auto& predator:beasts){
                if((predator.kind!=Bear && !(b.kind==Hare && predator.kind==Fox)) || predator.awayUntil>time || nursing(predator) || predator.activity=="Resting") continue;
                double d=b.pos.distance(predator.pos);
                if(d<distance){danger=predator.pos;distance=d;}
            }
            if(distance<range){scatter(b,danger);continue;}
        }
        if(closest<0){forageWild(b,k);continue;}
        auto& p=people[closest];
        if(gameRules() && b.prey() && !tactical() && seeksGame(closest,b)){
            beginHunt(closest,k);
            return;
        }
        if(!gameRules() && b.kind==Hare && p.skills[Snaring] && p.fibre && p.sticks && !p.collapse && !spareHare(closest)){
            p.spendMaterials(1,0,1,Willow);
            transferAnimal(b,closest);
            if(!councilFor(closest).gameLimit.witnesses.contains(closest) || !limitActive(closest))
                note(closest,"snared hare / began raising livestock");
            logEvent(closest,Learning,"snared hare / began raising livestock");
        } else if(b.prey() || p.collapse || trips[closest].guide>=0 || p.job.other>=0 ||
                  (b.kind==Boar && range>3) || (b.kind==Bear && range>4 && b.hunger<.45)){
            scatter(b,p.pos);
        } else if(tactical()){
            // A second threat can approach but cannot take over an occupied turn.
            if(range>=2) animalMove(b,p.pos,1.8);
        } else if(range<2 || b.kind==Boar){
            beginEncounter(closest,k,-1);
            return;
        } else {
            b.activity="Charging";
            animalMove(b,p.pos,1.8);
        }
    }
}
