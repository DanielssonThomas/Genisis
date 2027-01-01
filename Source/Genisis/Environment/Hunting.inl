// Included by Wildlife. The encounter owns the reservation and the animal
// roster owns the debit. No resource is spent while a reply is outstanding.
bool historicalHunting=false;
// Legacy openings can opt directly into the pre-family wildlife roster.
bool gameRules() const {return !historicalWildlife && !historicalHunting;}
int quarryId=0;
bool hunting() const {
    return quarryId>0;
}
bool canSnare(const Person& p,const Beast& b) const {
    return b.kind==Hare && p.pos.distance(b.pos)<=4 && p.skills[Snaring] && p.hasMaterials(1,0,1);
}
bool clearShot(const Person& p,const Beast& b) const {
    return b.living() && !nursing(b) && b.keeper<0 && b.awayUntil<=time &&
        p.pos.distance(b.pos)<=niches[b.kind].avoid && sees(p,b.pos);
}
bool seeksGame(int i,const Beast& b) const {
    const auto& p=people[i];
    return readyForTurn(i) && !p.load && p.partner<0 && p.job.other<0 && trips[i].guide<0 &&
        (p.lastHunt<0 || time-p.lastHunt>=30) &&
        (canSnare(p,b) || (p.hunger>=.45 && !p.provisions && (controlled[i] || p.skills[StoneAxe]) &&
            canHunt(p,b))) && clearShot(p,b);
}
// Capacity includes the non-edible portion. Reserve enough room for at
// least one serving before making a lethal attempt available.
static double byproductSpace(const GameProduct& goods){
    return .3*goods.hides+.1*goods.bones;
}
bool canHunt(const Person& p,const Beast& b) const {
    const auto& goods=gameProducts[b.kind];
    return (p.tool || p.stone) && p.spaceLeft()>=.2+byproductSpace(goods);
}
std::string dressGame(Person& p,Beast& b){
    auto goods=gameProducts[b.kind];
    // A defensive strike leaves time to cut just one portion before leaving.
    if(!b.prey() && p.spaceLeft()<.2+byproductSpace(goods)) goods.hides=goods.bones=0;
    int servings=b.prey()?goods.servings:1;
    while(servings>0 && p.spaceLeft()<.2*servings+byproductSpace(goods)) --servings;
    if(servings<1) return "No room for game";
    loseAnimal(b,AnimalLoss::Harvest);
    auto batch=Inventory::serving(Inventory::FoodGroup::Meat,time+600,servings,PlantSpecies::Unknown,time);
    batch.lots.front().game=b.kind;
    p.receiveStock(batch);
    p.hides+=goods.hides;
    p.bones+=goods.bones;
    return std::string(b.species())+" / meat "+std::to_string(servings)+" / hides "+
        std::to_string(goods.hides)+" / bones "+std::to_string(goods.bones);
}
int huntingMargin(const Person& p,const Beast& b,bool snare=false) const {
    const int equipment=snare?3:1+int(p.tool)+int(p.tool && p.skills[StoneAxe]);
    const int aim=equipment+std::min(2,p.huntAttempts/2);
    // Range, cover and weather affect both tools and traps. A startled
    // animal gets a head start, a tired animal responds more slowly.
    const int escape=(b.kind==Hare?2:b.kind==Deer?3:4)+int(p.pos.distance(b.pos)>4)
        +int(b.activity=="Fleeing")+int(assessGround(b.pos).canopy>.55)+int(rain())
        -int(b.activity=="Resting" || b.fatigue>.65);
    return aim-escape;
}
bool spareGame(const Person& p,const Beast& b) const {
    return p.hunger<.75 && (p.poorHunts>=2 || accompanied(p,b));
}
std::string rulesHunt(int i,const Beast& b) const {
    auto& p=people[i];
    if(!readyForTurn(i) || spareGame(p,b)) return "withdraw";
    if(canSnare(p,b)) return spareHare(i)?"withdraw":"snare";
    return canHunt(p,b) && p.hunger>=.45?"hunt":"withdraw";
}
void finishHunt(){
    auto& p=people[combatant];
    auto& b=beasts[adversary];
    const bool live=stance=="snare",take=stance=="hunt";
    if(!encounterIntact() || (live && !canSnare(p,b)) || (take && !canHunt(p,b)) ||
       (!live && !take && stance!="withdraw")){
        interruptEncounter();
        return;
    }
    const Point site=b.pos;
    std::vector<std::pair<int,bool>> observers;
    for(int j=0;j<size();++j){
        auto& witness=people[j];
        if(j!=combatant && (!adult(j) || witness.collapse || !sees(witness,site) || !sees(witness,p.pos))) continue;
        observers.emplace_back(j,accompanied(witness,b));
    }
    bool caught=false;
    std::string result="Let pass";
    p.lastHunt=time;
    if(take || live){
        const int margin=huntingMargin(p,b,live);
        ++p.huntAttempts;
        p.tired=std::min(1.,p.tired+(live?.01:.035));
        if(live){
            p.spendMaterials(1,0,1,Willow);
            caught=margin>=0;
            if(caught){
                transferAnimal(b,combatant);
                result="Live hare / keeper "+p.name;
            }
        }else if(margin>=0){
            result=dressGame(p,b);
            caught=!b.living();
        }
        if(caught) ++p.huntCatches;
        else result="Miss / "+std::string(b.species())+" escaped";
    }
    instinct=p.name+" / "+b.species()+" #"+std::to_string(b.id)+" / "+stance+" / "+result;
    for(auto [j,sawYoung]:observers){
        auto& witness=people[j];
        if(take || live){
            witness.poorHunts=std::clamp(witness.poorHunts+(caught?-1:1),0,5);
            if(caught && sawYoung)
                witness.poorHunts=std::min(5,witness.poorHunts+2);
        }
        note(j,instinct);
        if(witness.poorHunts>=2) witness.remember(witness.hunger<.75?
            "Poor returns / let game recover":"Poor returns / still need food");
    }
    logEvent(combatant,Needs,instinct);
    if(live || (!take && canSnare(p,b))) explainSnare(combatant,live);
    if(!caught) scatter(b,p.pos);
    b.resolve=0;
    b.opponent=-1;
    stance.clear();
    quarryId=0;
    adversary=-1;
    turnRound=0;
}
void beginHunt(int actor,int index){
    auto& b=beasts[index];
    beginEncounter(actor,index,-1);
    // Keep an ordinary offline snare a single deterministic step.
    if(adversary==index && !controlled[actor] && canSnare(people[actor],b)){
        chooseTactic(actor,rulesHunt(actor,b));
        finishHunt();
    }
}
