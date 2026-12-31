// A loss is permanent. News travels through local observation or a known
// witness. Family IDs and household agreements still refer to the same slot.
bool replayBeforeMortality=false;
static constexpr int rescueWindow=18;
static constexpr int mourningWindow=180;

static int annualRisk(int age){
    if(age<65) return 0;
    if(age>=97) return 8000;
    return int(100.*std::exp2((age-65)/5.));
}
// Compare both routes before an emergency. Crossing the ford in mud can
// cost more than the remaining time to drink, even at moderate thirst.
Task survivalTrip(const Person& p) const {
    if(p.thirst<.35 && p.hunger<.35) return Think;
    auto travel=[&](Point a,Point b){
        double distance=a.distance(b);
        if(a.x*b.x<0){
            Point ford{a.x<0?-4.:4.,8};
            distance=a.distance(ford)+8+Point{-ford.x,8}.distance(b);
        }
        return distance*(1+mud+p.cold*.4)/.8;
    };
    double waterTime=(1.18-p.thirst)/(.004+p.mass(replayBeforeGear)*.00008);
    double foodTime=(1.18-p.hunger)/(.003*p.familyDemand);
    double water=p.water?0:travel(p.pos,resources[0]);
    double food=p.provisions?0:travel(p.pos,resources[1]);
    double crossing=!p.water && !p.provisions?travel(resources[0],resources[1]):0;
    double waterFirst=std::min(waterTime-water,foodTime-(p.water?food:water+crossing));
    double foodFirst=std::min(foodTime-food,waterTime-(p.provisions?water:food+crossing));
    double reserve=rescueWindow;
    if(p.tired>=.72 || p.injury) reserve+=rescueWindow;
    if(p.task==Sleep && p.known[0] && p.known[1] && p.thirst>.72 && p.hunger>.75){
        if(p.pos.distance(resources[1])<=3 && p.hunger>p.thirst) return Eat;
        return waterFirst>=foodFirst?Drink:Eat;
    }
    if(!p.water && !p.provisions && rain() && std::min(p.thirst,p.hunger)>=.5 &&
       std::max(waterFirst,foodFirst)<=2*rescueWindow)
        return waterFirst>=foodFirst?Drink:Eat;
    if(std::min(waterTime-water,foodTime-food)>reserve) return Think;
    if(!p.water && !p.known[0]) return p.known[1] && p.hunger>=.75?Eat:Think;
    if(!p.provisions && !p.known[1]) return p.known[0] && p.thirst>=.72?Drink:Think;
    if(p.thirst<.35) return Eat;
    if(p.hunger<.35) return Drink;
    if(p.thirst>=.72 && p.hunger<.75) return Drink;
    if(p.hunger>=.75 && p.thirst<.72) return Eat;
    if(p.water || p.provisions) return p.water && (!p.provisions || p.thirst>=p.hunger)?Drink:Eat;
    return waterFirst>=foodFirst?Drink:Eat;
}

bool naturalDeath(int i) const {
    auto age=ageSeconds(i);
    if(age<65LL*yearSeconds || age%yearSeconds) return false;
    int years=int(age/yearSeconds);
    // Birthday draws never consume policy, terrain or encounter randomness.
    std::mt19937 annual(seed+unsigned(i+1)*7919u+unsigned(years)*104729u);
    return std::uniform_int_distribution<int>(0,9999)(annual)<annualRisk(years);
}
static const char* causeOfDeath(int cause){
    switch(cause){
    case Person::Starvation: return "Hunger";
    case Person::Dehydration: return "Thirst";
    case Person::Trauma: return "Severe injury";
    case Person::OldAge: return "Natural causes";
    default: return "Unknown";
    }
}
int criticalCondition(int i) const {
    auto& p=people[i];
    if(p.thirst>1.18) return Person::Dehydration;
    if(p.hunger>1.18) return Person::Starvation;
    if(wound[i] && p.injury>30 && !p.careSeconds && !p.dressed) return Person::Trauma;
    return 0;
}
bool grieving(int i) const {
    auto& p=people[i];
    return member(i) && p.learnedAt>=0 && time-p.learnedAt<mourningWindow;
}
void learnLoss(int i,int lost){
    auto& p=people[i];
    auto& q=people[lost];
    if(!member(i) || !q.deathCause || p.losses.contains(lost)) return;
    p.losses.add(lost);
    if(!closeFamily(i,lost) && !std::any_of(agreements.begin(),agreements.end(),[&](auto& a){
        return a.kind==SharedHome && ((a.from==i && a.to==lost) || (a.from==lost && a.to==i));
    })) return;
    p.learnedAt=time;
    p.mourns=q.id;
    p.pauseDue=true;
    std::string thought="I miss "+q.name+". I need a moment.";
    p.remember(thought);
    recordReflection(i,"Grief",thought,lost);
    signalDecision(i);
}
void shareLosses(int lost){
    auto& departed=people[lost];
    for(int i=0;i<size();++i){
        auto& p=people[i];
        if(!member(i) || p.bornAt>departed.diedAt || p.collapse || p.task==Sleep || p.losses.contains(lost)) continue;
        if(p.pos.distance(departed.pos)<=3 && sees(p,departed.pos)){
            learnLoss(i,lost);
            continue;
        }
        for(int j=0;j<size();++j){
            auto& witness=people[j];
            if(adult(j) && witness.losses.contains(lost) && !witness.collapse && witness.task!=Sleep &&
               p.pos.distance(witness.pos)<=3 && sees(p,witness.pos)){
                learnLoss(i,lost);
                break;
            }
        }
    }
}
void die(int i,int cause){
    if(!member(i)) return;
    auto& p=people[i];
    if(talking() && (i==initiator || i==listener || i==third || participant(i))){
        closeChat("Conversation interrupted by a death");
        hold=turns=0;
        initiator=listener=third=-1;
        exchange=FreeChat;
        subject=0;
    }
    p.deathCause=cause;
    p.garden.clear();
    p.diedAt=time;
    p.collapse=p.careSeconds=p.rescue=p.carer=wound[i]=0;
    p.dressed=p.pauseDue=false;
    retireResident(i);
    p.task=Think;
    p.reason=std::string("Died / ")+causeOfDeath(cause);
    note(i,p.reason);
    logEvent(i,Needs,p.reason);
    shareLosses(i);
}
bool mourn(int i){
    auto& p=people[i];
    if(!p.pauseDue || !grieving(i) || p.task!=Think || urgent(p) || p.load ||
       p.obligation || scheduled(i) || awaitingAnswer(i) || waiting[i] || p.job.type>=0) return false;
    p.pauseDue=false;
    p.task=Rest;
    p.reason="Mourning "+people[p.mourns-1].name;
    decision(i,"Family",p.reason);
    return true;
}
bool validMortality(int i) const {
    auto& p=people[i];
    if(p.deathCause<0 || p.deathCause>Person::OldAge || p.diedAt>time ||
       (p.deathCause?(p.diedAt<p.bornAt || p.diedAt<0 || !p.departed || p.collapse || p.task!=Think):p.diedAt!=-1) ||
       p.rescue<0 || p.rescue>rescueWindow || (p.rescue && (p.collapse!=1 || p.departed)) ||
       (p.dressed && (!p.collapse || !wound[i])) ||
       p.mourns<0 || p.mourns>size() || p.learnedAt>time ||
       (p.mourns?(!p.losses.contains(p.mourns-1) || p.learnedAt<people[p.mourns-1].diedAt):
                 (p.learnedAt!=-1 || p.pauseDue))) return false;
    for(int j=0;j<size();++j)
        if(p.losses.contains(j) && (i==j || !people[j].deathCause || people[j].diedAt<p.bornAt)) return false;
    return true;
}
