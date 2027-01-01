// A provider reservation is transient. A restored turn gets a new identity
// even when every saved gameplay field is identical to the dispatched prompt.
unsigned long long encounterGeneration=0;
bool continuousTurnWait() const {
    const int actor=turnActor();
    return actor>=0 && controlled[actor] && waiting[actor] && !fallback[actor];
}
bool committedToTurn(int i) const {
    return tactical() && (i==combatant || i==rival || i==helper);
}
bool readyForTurn(int i) const {
    return adult(i) && !people[i].collapse && !urgent(people[i]) && !restrictedWork(i);
}
bool encounterIntact() const {
    if(!adult(combatant) || people[combatant].collapse) return false;
    auto& defender=people[combatant];
    if(rival>=0) return adult(rival) && !people[rival].collapse &&
        defender.pos.distance(people[rival].pos)<=2 && sees(people[rival],defender.pos) &&
        sees(defender,people[rival].pos);
    if(adversary<0 || adversary>=int(beasts.size())) return false;
    auto& b=beasts[adversary];
    double distance=defender.pos.distance(b.pos);
    if(hunting()) return b.id==quarryId && b.prey() && b.opponent==combatant && b.resolve>0 &&
        readyForTurn(combatant) && clearShot(defender,b);
    return b.opponent==combatant && b.resolve>0 && b.awayUntil<=time &&
        distance<=(b.kind==Boar?3.:2.) && (distance<=2 || seesThreat(defender,b));
}
void interruptEncounter(){
    if(adversary>=0 && adversary<int(beasts.size())){
        auto& b=beasts[adversary];
        if(!hunting() || b.id==quarryId){
            b.opponent=-1;
            b.resolve=0;
            if(!hunting() && b.living() && b.keeper<0) b.activity="Roaming";
        }
    }
    quarryId=0;
    combatant=rival=helper=adversary=-1;
    turnRound=0;
    stance.clear();
    assistance.clear();
    instinct="Encounter interrupted";
}
bool helperAvailable() const {
    if(helper<0 || !readyForTurn(helper) || adversary<0 || adversary>=int(beasts.size())) return false;
    auto& q=people[helper];
    auto& b=beasts[adversary];
    double distance=q.pos.distance(b.pos);
    return q.partner<0 && !q.load && q.job.other<0 && trips[helper].guide<0 &&
        distance<5 && (distance<=2 || sees(q,b.pos));
}
std::string threatName() const {
    return rival>=0?people[rival].name:beasts[adversary].species();
}
void beginEncounter(int i,int beastIndex,int aggressor){
    if(tactical() || !adult(i) || (aggressor>=0 && (!adult(aggressor) || aggressor==i))) return;
    if(aggressor<0 && (beastIndex<0 || beastIndex>=int(beasts.size()) ||
       !beasts[beastIndex].living() || nursing(beasts[beastIndex]) || beasts[beastIndex].keeper>=0)) return;
    if(aggressor>=0 && beastIndex>=0) return;
    if(encounterGeneration==~0ULL) return;
    if(beastIndex>=0 && gameRules() && beasts[beastIndex].prey()){
        prepareWildlife();
        if(!clearShot(people[i],beasts[beastIndex])) return;
    }
    ++encounterGeneration;
    combatant=i;
    rival=aggressor;
    adversary=beastIndex;
    encounterAt=time;
    turnRound=1;
    stance.clear();
    assistance.clear();
    auto& p=people[i];
    helper=-1;
    if(adversary>=0){
        auto& b=beasts[adversary];
        b.opponent=i;
        b.resolve=b.kind==Bear?6:4;
        if(gameRules() && b.prey()){
            quarryId=b.id;
            instinct=p.name+" spotted "+b.species()+" #"+std::to_string(b.id)+" / "+b.activity;
            if(accompanied(p,b)) instinct+=" / young following";
            note(i,instinct);
            logEvent(i,Needs,instinct);
            return;
        }
        b.activity=b.kind==Bear?"Attacking":"Threatening";
        double distance=5;
        for(int j=0;j<size();++j){
            auto& q=people[j];
            double d=q.pos.distance(b.pos);
            if(!adult(j) || restrictedWork(j) || i==j || q.collapse || q.partner>=0 || q.load || q.job.other>=0 ||
               trips[j].guide>=0 || d>=distance || (d>2 && !sees(q,b.pos))) continue;
            helper=j;
            distance=d;
        }
    }
    instinct=threatName()+" threatens "+p.name;
    if(helper>=0) instinct+=" / "+people[helper].name+" nearby";
    instinct+=p.skills[StoneAxe]?" / stone axe":p.tool?" / stone tool":p.stone?" / rock":" / fists";
    recordReflection(i,"Danger",instinct);
    note(i,instinct);
    logEvent(i,Needs,instinct);
}
std::vector<Choice> tacticalMenu(int i) const {
    if(i<0 || i!=turnActor()) return {};
    if(restrictedWork(i)) return {{"withdraw",0}};
    if(hunting()){
        if(!encounterIntact()) return {};
        std::vector<Choice> choices={{"withdraw",0}};
        const auto& b=beasts[adversary];
        if(canHunt(people[i],b)) choices.push_back({"hunt",0});
        if(canSnare(people[i],b)) choices.push_back({"snare",0});
        return choices;
    }
    if(i==helper) return {{"cover",0},{"distract",0},{"stand-clear",0}};
    if(rival>=0) return {{"calm",0},{"withdraw",0},{"guard",0},{"strike",0}};
    return {{"guard",0},{"withdraw",0},{"strike",0}};
}
std::string tacticalPrompt(int i) const {
    if(i<0 || i!=turnActor()) return {};
    auto& p=people[i];
    std::ostringstream data;
    if(hunting()){
        if(!encounterIntact()) return {};
        auto& b=beasts[adversary];
        data<<"You are "<<p.name<<". "<<instinct<<". Hunger "<<p.hunger<<". "
            <<(p.tool?"Stone tool":p.stone?"Rock":"Empty hands")<<" / attempts "<<p.huntAttempts
            <<" / caught "<<p.huntCatches<<" / poor returns "<<p.poorHunts
            <<". "<<(spareGame(p,b)?"Consider letting game recover. ":"")
            <<"Withdraw leaves it free.";
        if(canHunt(p,b)) data<<" Hunt risks a miss.";
        if(canSnare(p,b)) data<<" A live snare costs one stick and fibre.";
        data<<" Choices:";
        for(auto& c:tacticalMenu(i)) data<<" "<<c.token();
        return data.str();
    }
    data<<"You are "<<p.name<<" (#"<<personNumber(i,i)<<"). Round "<<turnRound<<". "<<(rival>=0?knownAs(i,rival):threatName())<<" threatens "
        <<knownAs(i,combatant)<<". "<<(localContacts()?std::string{}:instinct)<<". You have "
        <<(p.skills[StoneAxe]?"a stone axe":p.tool?"a tool":p.stone?"a rock":"only fists")
        <<(p.skills[Defence]?" and defence training.":".");
    if(adversary>=0){
        data<<" Resistance "<<beasts[adversary].resolve<<".";
        if(accompanied(p,beasts[adversary])) data<<" Young are following it.";
    }
    if(!stance.empty()) data<<" "<<knownAs(i,combatant)<<" chose "<<stance<<".";
    data<<" Available choices:";
    for(auto& c:tacticalMenu(i)) data<<" "<<c.token();
    return data.str();
}
void chooseTactic(int i,const std::string& action){
    (i==combatant?stance:assistance)=action;
    auto msg=people[i].name+" chose "+action;
    instinct+=" / "+msg;
    note(i,msg);
    logEvent(i,Strategy,msg);
}
void injureParticipant(int i){
    auto& p=people[i];
    cancelJob(i);
    release(p.partner>=0 && p.source<0?p.partner:i);
    wound[i]=1+(seed+i+time/60)%4;
    p.task=Rest;
    p.collapse=18;
    // A second blow before the previous injury heals compounds the trauma.
    p.injury=(!replayBeforeMortality && p.injury>0)?31:30;
    p.careSeconds=p.rescue=0;
    p.dressed=false;
    p.symptom=wounds[wound[i]];
    note(i,"wounded / "+p.symptom);
    logEvent(i,Needs,p.last);
}
void resolveTactics(){
    if(hunting()){finishHunt();return;}
    auto& p=people[combatant];
    bool withdraw=stance=="withdraw" || assistance=="withdraw";
    std::string outcome;
    if(rival>=0){
        if(withdraw) outcome="Separated";
        else if(stance=="calm" || assistance=="calm") outcome="De-escalated";
        else if(stance=="strike" && assistance=="strike"){
            injureParticipant(combatant);
            injureParticipant(rival);
            outcome="Both injured";
        } else outcome="Blows blocked";
        truceUntil=time+300;
        for(int i:{combatant,rival}){
            int other=i==rival?combatant:rival;
            people[i].ties[other].anger*=.5;
            if(stance=="strike" || assistance=="strike") people[i].ties[other].trust-=.1;
            logEvent(i,Needs,outcome+" / "+people[other].name);
        }
    } else {
        auto& b=beasts[adversary];
        int force=stance=="strike"?2+int(p.tool || p.stone)+int(p.skills[StoneAxe]):1+int(p.skills[Defence]);
        b.resolve=std::max(0,b.resolve-force-int(assistance=="distract")*2);
        if(withdraw || b.resolve==0 || turnRound==4){
            if(!withdraw && stance=="strike" && assistance!="cover" && !p.skills[Defence]){
                injureParticipant(combatant);
                outcome=p.name+" suffered "+p.symptom+" / ";
            }
            if(!withdraw && !b.resolve && stance=="strike" && p.spaceLeft()>=.2){
                // Hunters can identify a defensive cut. Others still recover
                // the unidentified portion from the original survival rules.
                if(gameRules() && (p.huntAttempts || p.skills[Snaring])) outcome+=dressGame(p,b);
                else {
                    if(p.historicalFood){
                        if(!p.provisions) p.foodExpiry=time+600;
                        ++p.provisions;
                    }else p.receiveStock(Inventory::serving(Inventory::FoodGroup::Unknown,time+600,1,PlantSpecies::Unknown,time));
                    outcome+="Recovered provisions";
                    if(historicalWildlife) b.awayUntil=time+300;
                    else loseAnimal(b,AnimalLoss::Harvest);
                    b.activity="Gone";
                }
            } else {
                scatter(b,p.pos);
                outcome+=std::string(b.species())+" fled";
            }
            b.resolve=0;
            b.opponent=-1;
        } else {
            outcome=std::string(b.species())+" presses forward / resistance "+std::to_string(b.resolve);
            ++turnRound;
        }
    }
    instinct=p.name+" "+stance;
    if(!assistance.empty()) instinct+=" / "+people[rival>=0?rival:helper].name+" "+assistance;
    instinct+=" / "+outcome;
    note(combatant,instinct);
    logEvent(combatant,Needs,instinct);
    stance.clear();
    assistance.clear();
    if(rival>=0 || beasts[adversary].opponent<0){
        rival=helper=adversary=-1;
        turnRound=0;
    }
}
void tacticalStep(){
    int i=turnActor();
    if((hunting() || (i>=0 && fallback[i])) && !encounterIntact()){
        interruptEncounter();
        return;
    }
    if(i<0){resolveTactics();return;}
    if(controlled[i] && !fallback[i]) return;
    auto& p=people[i];
    std::string action;
    if(hunting()) action=rulesHunt(i,beasts[adversary]);
    else if(restrictedWork(i)) action="withdraw";
    else if(fallback[i] && !readyForTurn(i)) action=i==helper?"stand-clear":"withdraw";
    else if(rival>=0) action=p.ties[i==combatant?rival:combatant].anger>.45?"strike":"calm";
    else if(i==helper) action=p.assist(combatant)>.45?"cover":"distract";
    else if(urgent(p) || p.injury) action="withdraw";
    else action=p.skills[Defence] && !p.tool?"guard":"strike";
    chooseTactic(i,action);
    decision(i,controlled[i]?"Fallback":"Rules",action);
}
