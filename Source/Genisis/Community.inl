// Member functions of Storm. All time, distance and inventory checks happen
// in the simulation, including for actions initiated from the observer.
int promise(int from,int to,int kind,int care=0){
    if(lastAgreement && lastAgreement%128==0) retireFacts(care);
    int id=++lastAgreement;
    agreements.push_back({id,kind,from,to,time,0,0,care});
    logEvent(from,Promises,"agreement #"+std::to_string(id),to);
    return id;
}
void closePromise(int i,int result){
    auto& p=people[i];
    if(!p.obligation) return;
    auto& a=*fact(p.obligation);
    a.finished=time;
    a.outcome=result;
    if(result==1 && sameCamp(i,a.to)) civicDuty(campOf(i));
    logEvent(i,result==1?Cooperation:Refused,(result==1?"fulfilled #":result==-1?"failed #":"broken #")+std::to_string(a.id),a.to);
    p.obligation=0;
}
bool interact(int i,int j,int kind){
    if(!adult(i) || !adult(j) || i==j) return false;
    if(kind!=Broken && kind!=Kept && people[i].pos.distance(people[j].pos)>(fireside?3:12)) return false;
    auto& p=people[i];
    auto& q=people[j];
    auto& link=p.ties[j];
    int previousTrust=trustPoints(link.trust);
    if(kind==Sorry && (!link.breach||link.breach==link.apology)) return false;
    if(kind==Gift && !giveFood(q,p)) return false;
    if(kind==Invite && !holdsTitle(j,j)) return false;
    if(kind==Chat){
        introduce(i,j);
        introduce(j,i);
        if(gameRules() && q.poorHunts>=2 && p.poorHunts<2 && sees(p,q.pos) && sees(q,p.pos)){
            const bool hungry=p.hunger>=.75;
            const bool agrees=!hungry && link.trust>=.4;
            if(agrees) p.poorHunts=2;
            p.remember(q.name+" reports poor returns / "+(agrees?"let game recover":
                hungry?"I still need food":"I doubt that report"));
            signalDecision(i);
        }
        if(!historicalTasting && q.triedWoodland && !p.triedWoodland){
            p.triedWoodland=true;
            p.remember(q.name+" described a bitter woodland sample");
            signalDecision(i);
        }
        if(q.known[0] && !p.known[0]){
            p.known.set(0);
            p.remember("Spring reported by "+q.name+" / unconfirmed");
        }
        return true;
    }
    int event=promise(j,i,kind);
    auto& record=agreements.back();
    record.finished=time;
    record.outcome=1;
    switch(kind){
        case Kept: link.trust+=.25;link.thanks+=.12;break;
        case Gift: link.thanks+=.08;break;
        case Broken: link.breach=event;link.trust-=.35;link.anger+=.24;record.outcome=-2;break;
        case Sorry:{
            link.apology=link.breach;
            double repair=.1*p.forgive;
            link.trust+=repair;
            link.anger=std::max(0.,link.anger-repair);
            break;
        }
        case Invite:
        case Camp:{
            bool accepts=p.consent && ((controlled[i] && controlled[j]) || p.assist(j)>.9);
            if(kind==Invite && (!spareBed(j)||p.bed>=0||p.partner>=0)) accepts=false;
            record.outcome=accepts?1:-1;
            p.proposal=accepts?j:-1;
            if(kind==Camp && !fireside && accepts && p.work==0 && p.wood==0 && available(i)){
                Point candidate={q.site.x+5*(p.id%2?1:-1),q.site.y};
                bool free=reachable(candidate) && !flooded(candidate) && (!fireside || openSite(i,candidate));
                for(auto& owner:people) if(owner.site.distance(candidate)<4) free=false;
                if(free){
                    p.site=candidate;
                    logEvent(i,Moves,"moved building site",j);
                }
            }
            if(accepts && kind==Invite){
                welcomeGuest(j,i);
            } else note(i,accepts?"endorses camp":"declines camp");
            break;
        }

        default: break;
    }
    link.trust=std::clamp(link.trust,-.5,.5);
    if(trustPoints(link.trust)!=previousTrust)
        recordReflection(i,"Agreement #"+std::to_string(event),"",j,trustPoints(link.trust)-previousTrust,
            knownAs(i,j)+(kind==Kept?" kept a promise.":kind==Broken?" broke a promise.":" apologised."));
    link.thanks=std::min(.4,link.thanks);
    link.anger=std::min(.6,link.anger);
    if(link.evidence.size()>=4) link.evidence.erase(link.evidence.begin());
    link.evidence.push_back(event);
    noteConduct(i,j,kind);
    if(kind==Broken || kind==Kept || kind==Sorry) signalDecision(i);
    if(fireside && (kind==Broken || kind==Kept)){
        for(int observer=0;observer<size();observer++){
            auto& witness=people[observer];
            if(!member(observer) || observer==i || observer==j || !sees(witness,p.pos) || !sees(witness,q.pos)) continue;
            noteConduct(observer,j,kind);
            witness.remember("Saw "+knownAs(observer,j)+(kind==Broken?" break a promise to ":" keep a promise to ")+knownAs(observer,i));
            signalDecision(observer);
        }
    }
    if(kind!=Chat) p.remember(knownAs(i,j)+" / "+std::to_string(event)+(kind==Kept?" kept word":kind==Broken?" broke promise":kind==Sorry?" apologised":" spoke"));
    logEvent(j,record.outcome<0?Refused:Cooperation,"interaction #"+std::to_string(event),i);
    return true;
}
bool available(int i) const {
    if(!adult(i)) return false;
    auto& p=people[i];
    return p.job.type<0 && p.task!=Study && p.partner<0 && p.source<0 && !p.load && !p.collapse;
}
bool canWorkTogether(int i,int j) const {
    auto& a=people[i];
    auto& b=people[j];
    return !(i==j||!available(i)||!available(j)||a.pos.distance(b.pos)>3||
       !a.consent||!b.consent||b.assist(i)<.45);

}
bool collaborate(int i,int j,int kind,int k,int duration){
    if(!canWorkTogether(i,j)) return false;
    auto& a=people[i];
    auto& b=people[j];
    a.job={kind,j,k,duration}; b.job={kind,i,k,duration};
    a.obligation=b.obligation=promise(i,j,kind);
    a.reason=kind==Lesson?"Demonstrate technique":"Plan stone supports";
    b.reason=kind==Lesson?"Try under supervision":a.reason;
    note(i,a.reason);note(j,b.reason);
    return true;
}
bool canTeach(int i,int j,int k) const {
    if(!canWork(i,Study) || !canWork(j,Study)) return false;
    auto& learner=people[j];
    if(k<Branches||k>=Footings||!people[i].skills[k]||learner.skills[k]||!learner.ready(k)) return false;
    return true;
}
bool beginLesson(int i,int j,int k){
    if(!canTeach(i,j,k)) return false;
    auto& learner=people[j];
    if(!collaborate(i,j,Lesson,k,recipes[k].seconds+12)) return false;
    learner.consume(k);
    // A lesson can spend the last stick reserved for a pending repair.
    if(learner.task==Build && !ready(learner)) learner.task=Think;
    learner.clues.set(k);
    return true;
}
bool canDesign(int i,int j) const {
    auto& a=people[i];auto& b=people[j];
    if(!canWork(i,Build) || !canWork(j,Build) || i==j || !a.skills[Timber] || !b.skills[Masonry] || a.stone<1 || b.stone<1 ||
        (a.skills[Footings]&&b.skills[Footings])) return false;
    return true;
}
bool design(int i,int j){
    if(!canDesign(i,j)) return false;
    auto& a=people[i];auto& b=people[j];
    if(!collaborate(i,j,Design,Footings,40)) return false;
    a.takeStock(Good::Stone,1); b.takeStock(Good::Stone,1);
    return true;
}
void cancelJob(int i){
    auto& p=people[i];
    int other=p.job.other;
    if(p.job.type<0) return;
    if(p.job.type==MakeAxe && p.payer) revokeStock(p.payer);
    if(other>=0){
        auto& q=people[other];
        closePromise(i,-2);
        q.obligation=0;
        q.job={};
        q.task=Think;
        q.nextTalk=time+80;
        q.retry=time+1;
        note(other,"joint work interrupted");
    }
    if(p.job.type>=100){
        auto& bill=kit[p.job.type-100];
        p.sticks+=bill.wood;p.stone+=bill.stone;p.fibre+=bill.fibre;
        p.packWood.merge(p.jobWood);
        p.jobWood={};
    }
    p.job={};
    if(p.cookingOutside()) p.discardCampInput();
    p.cooking=Inventory::FoodGroup::Unknown;
    p.cookingMethod=Preparation::Unknown;
    p.simmering=false;
    p.cookingStale=false;
    p.task=Think;
    p.nextTalk=time+80;
    p.retry=time+1;
    note(i,"work interrupted");
}
static int teachingOdds(const Person& mentor,const Person& learner){
    return int(1000*std::clamp(.26+.004*learner.dexterity+.004*mentor.skill+.002*mentor.dexterity,.3,.98));
}
static int trialOdds(const Person& p){
    int experience=4*(int(p.skills.count())-1);
    return std::min(95,1+int(p.dexterity*.5+p.skill*.35)+experience);
}
// Chance of passing this task's roll, conditional on reaching it uninterrupted.
double successChance(int i) const {
    auto& p=people[i];
    auto& job=p.job;
    if(talking() && participant(i)) return -1;
    if(job.type==Lesson && job.other>=0){
        auto& q=people[job.other];
        bool teacher=p.skills[job.skill];
        auto& learner=teacher?q:p;
        return learner.trials[job.skill]==1?teachingOdds(teacher?p:q,learner)/1000.:1.;
    }
    if(job.type==WeaveBasket) return p.basketTrials==1?trialOdds(p)/100.:1.;
    if(job.type==77) return p.trials[job.skill]==1?trialOdds(p)/100.:1.;
    if(job.type==ExperimentBronze) return p.metalTrials?1.:trialOdds(p)/100.;
    if(masonryJob(job.type) || metalJob(job.type) || job.type==MakeAxe || job.type==79 || (p.task==Think && job.type<0)) return -1;
    if(!legacy && (p.task==Lift || p.task==Gather)){
        if(p.source<0 && p.partner<0) return -1;
        auto& carrier=p.source>=0?p:people[p.partner];
        if(carrier.source<0) return -1;
        double risk=carrier.risk(p.task==Lift?3:1,sin(trees[carrier.source].pos.x*.14)*.16,p.task==Lift,replayBeforeGear);
        return 1-std::ceil(risk*.42*10000)/10000;
    }
    return 1.;
}
bool haulFailed(int i){
    auto& p=people[i];
    double risk=p.risk(p.load,sin(p.pos.x*.14)*.16,p.partner>=0,replayBeforeGear);
    double rollValue=trialsRng()%10000/10000.;
    if(rollValue>risk) return false;
    if(rollValue<risk*.42){
        if(p.partner>=0) release(i);
        else {
            drop(p);
            cancelJourney(p);
            p.task=Think;
        }
        if(rollValue<risk*.16) p.injury=14;
        note(i,p.injury?"strained shoulder / dropped":"cached heavy load");
        return true;
    }
    p.until+=5;
    p.slowUntil=time+8;
    note(i,"awkward grip / slow haul");
    return false;
}
bool navigate(Person& p,Point goal,double speed){
    ++pathRequests;
    if(p.slowUntil>time) speed*=.48;
    if(!legacy){
        if(routeTimber() && (p.task==Gather || p.task==Deliver || p.task==Lift || p.task==Carry)){
            Point stepTo=p.pos;
            stepTo.walk(goal,speed);
            speed/=gradeCost(p.pos,stepTo);
        }else speed/=1+std::max(0.,relief(goal.x,goal.y)-relief(p.pos.x,p.pos.y))*.0005;
        if(flooded(p.pos)){
            p.detours++;
            travel(p,{p.pos.x>=0?3.5:-3.5,p.pos.y},speed);
            return false;
        }
        Point next=p.pos;
        next.walk(goal,speed);
        // Take the ford before spending the survival reserve reaching the blocked bank.
        bool blockedCrossing=false;
        if(!replayBeforeGear && (p.task==Drink || p.task==Eat) && p.pos.x*goal.x<0 && p.pos.y<7 && rain()){
            double fraction=p.pos.x/(p.pos.x-goal.x);
            blockedCrossing=flooded({0,p.pos.y+fraction*(goal.y-p.pos.y)});
        }
        if(flooded(next) || (p.divert && rain()) || blockedCrossing){
            if(flooded(goal)) return false;
            if(!p.divert){
                p.detours++;
                p.divert=true;
                p.bankSide=p.pos.x<0?-1:1;
                p.remember("Water across route / taking north bank");
            }
            double side=goal.x<0?-1:1;
            if(p.pos.y<7 && p.pos.x*p.bankSide>0 && fabs(p.pos.x)<3.45){
                travel(p,{3.5*p.bankSide,p.pos.y},speed);
            } else if(p.pos.y<8 && p.pos.x*p.bankSide>0){
                travel(p,{4.*p.bankSide,8},speed);
            } else if(travel(p,{4*side,8},speed)) p.divert=false;
            return false;
        }
        p.divert=false;
    }
    return travel(p,goal,speed);
}
bool raisedStepsClear(const Person& owner) const {
    // Both rooms follow the upgraded design. The old kit keeps its saved
    // footprint, including on a mixed lot with a newly constructed bay.
    const auto& home=owner.project;
    if(!home.spacious && !home.extension.spacious) return true;
    auto raised=home;
    raised.design=Construction::Stilt;
    return (!home.spacious || landingClear(owner.site,raised)) &&
        (!home.extension.spacious || landingClear(home.bay(owner.site),raised,true));
}
bool canUpgrade(int i,int item) const {
    auto& p=people[i];
    if(!permits(i,i,Alter)||!canWork(i,Build)||!available(i)||!p.project.safe()||!shelter(i).capacity||item<=Lean||item>=ItemCount||p.furniture[item]) return false;
    if(item<=Cabin && p.extending()) return false;
    if(item<=Cabin && item<=p.house) return false;
    if(item==Cabin && (!p.skills[Footings] || !raisedStepsClear(p))) return false;
    if(entranceItem(item) && !entranceReady(i,item)) return false;
    if(item==Privy && !privySiteReady(p)) return false;
    if(item==Hearth && !p.skills[Fire]) return false;
    if(item==Hut && !p.skills[Timber]) return false;
    if(kit[item].fibre && !p.skills[Rope]) return false;
    auto& d=kit[item];
    return p.hasMaterials(d.wood,d.stone,d.fibre);
}
bool upgrade(int i,int item){
    if(!canUpgrade(i,item)) return false;
    auto& p=people[i];
    auto& d=kit[item];
    p.jobWood=p.spendMaterials(d.wood,d.stone,d.fibre,Construction::fittingWood(item));
    p.job={100+item,-1,0,d.fittingSeconds()};
    p.reason="Improve home / "+d.id;
    return true;
}
void scoreRoom(int i,int owner){
    auto& p=people[i];
    auto& room=people[owner];
    auto& def=kit[room.house];
    auto cover=shelter(owner,i);
    p.protection=cover.protectionNow();
    p.comfort=def.comfort;
    for(int k=Hearth;k<ItemCount;k++) if(room.furniture[k]){
        p.comfort+=kit[k].comfort;
    }
    double warmth=room.furniture[Hearth]?.6:.12;
    if(room.furniture[Roll]) warmth+=.12;
    if(!ecology()) p.cold=std::max(0.,p.cold-warmth*.005);
    p.crowding=std::max(0.,double(cover.occupants)/std::max(1,cover.capacity)-.5)*.24;
    p.joy=p.beauty(room);
    p.mood=std::clamp(.42+p.comfort*.35+p.joy-p.crowding-p.cold*.35-p.hunger*.15+p.intake.morale(),0.,1.);
    ++p.roomTime;
}
bool advanceJob(int i){
    if(!adult(i)) return false;
    auto& p=people[i];
    auto job=p.job;
    if(job.type<0) return false;
    if(job.type==MakeAxe) return advanceAxe(i);
    if(masonryJob(job.type)) return advanceMasonry(i);
    if(metalJob(job.type)) return advanceMetal(i);
    if(job.type==MineSilver) return advanceSilver(i);
    if(job.other>=0){
        auto& q=people[job.other];
        if(p.pos.distance(q.pos)>3 || !q.consent || !p.consent ||
           std::max({q.hunger,q.thirst,q.tired,p.hunger,p.thirst,p.tired})>=.98){
            cancelJob(i);return true;
        }
        if(fact(p.obligation)->from!=i) return true;
        q.job.remaining--;
    }
    if((job.type==100+Privy && !privySiteReady(p)) ||
       (job.type==100+Cabin && !raisedStepsClear(p)) ||
       (hasEntranceWork(p) && !entranceReady(i,job.type-100))){
        cancelJob(i);
        return true;
    }
    if(job.type>=100 && (!permits(i,i,Alter) || !p.project.safe())){cancelJob(i);return true;}
    if(auto recipe=preservationJob(job.type)){
        if(!workAtPreservation(i,*recipe)) return true;
    }else if(job.type==80 && p.cookingOutside()){
        if(!workAtCampfire(i)) return true;
    }else if(job.type==80){
        int site;
        if(!workAtHearth(i,site)) return true;
        if(job.remaining==hearthSeconds) igniteRack(site,Blaze::Cooking,i);
        if(people[site].project.fire.active()){cancelJob(i);return true;}
    }
    if(job.type>=100 && !navigate(p,fittingSite(p),1.1)) return true;
    // The fitting still needs twelve seconds of assembly. A bronze blade
    // halves only the four seconds spent shaping each wooden piece.
    bool bronzeCut=job.type>=100 && p.bronzeAxes && kit[job.type-100].wood && p.job.remaining>12;
    if(bronzeCut){
        --p.job.remaining;
        if(p.job.remaining==13){
            ++p.bronzeCourses;
            bronzeJob(i,job.type);
            logEvent(i,Shelter,"Bronze axe / shaped timber for "+kit[job.type-100].id);
        }
    }
    if(--p.job.remaining>0) return true;
    p.job={};
    p.task=Think;
    if(job.other>=0){
        auto& q=people[job.other];

        q.obligation=0;
        q.job={};
        q.task=Think;
        q.nextTalk=p.nextTalk=time+120;
        if(job.type==Design){
            p.discover(Footings);q.discover(Footings);
            rememberFinding(i,Footings);
            note(i,"joint design / raised cabin");
            note(job.other,"joint design / raised cabin");
        } else {
            int k=job.skill;
            int odds=teachingOdds(p,q);
            if(q.trials[k]==1 && int(trialsRng()%1000)>=odds){
                ++q.failures[k];
                closePromise(i,-1);
                note(job.other,"supervised trial failed / retained clue");
                return true;
            }
            if(k==Pack && !replayBeforeGear) q.discover(k,i);
            else q.completeTrial(k,i);
            rememberFinding(job.other,k);
            note(job.other,"supervised success");
        }
        closePromise(i,1);
        interact(job.other,i,Kept);
    } else if(job.type>=100){
        int item=job.type-100;
        p.furniture.set(item);
        if(item==PivotDoor && !historicalDoors && p.project.spacious) doorDecks.push_back(i);
        if(entranceItem(item)) admitPriorSleepers(i);
        if(p.project.claimed()){
            p.project.stone+=kit[item].stone;
            p.project.cord+=kit[item].fibre;
            p.project.fitted+=kit[item].wood;
            p.project.fittings.merge(p.jobWood);
        }
        p.jobWood={};
        if(item<=Cabin){
            p.house=item;
            if(p.project.claimed()){
                p.project.design=item==Hut?Construction::Lodge:Construction::Stilt;
                p.project.reinforced|=item==Cabin;
            }
        }
        note(i,"finished "+kit[item].id);
    } else if(job.type==WeaveBasket){
        if(p.basketTrials==1 && int(trialsRng()%100)>=trialOdds(p)){
            note(i,"basket trial failed / try again");
        }else{
            p.basketLearned=true;
            p.equipment.push_back({Gear::Basket,p.pos});
            note(i,"wove a basket");
        }
    } else if(job.type==79){
        return true;
    } else if(auto recipe=preservationJob(job.type)){
        finishPreservation(i,*recipe);
    } else if(job.type==80 && p.cookingOutside()){
        serveWoodland(i);
    } else if(job.type==80){
        bool stew=p.simmering;
        if(stew) finishStew(p);
        p.consumeFood(p.cooking,p.cookingMethod,p.cookingStale,true);
        p.cooking=Inventory::FoodGroup::Unknown;
        p.cookingMethod=Preparation::Unknown;
        p.simmering=false;
        p.cookingStale=false;
        p.mealAt=time;
        p.tired=std::max(0.,p.tired-.08);
        note(i,stew?"root and pulse stew / ate one, packed one":"ate hot meal");
    } else {
        int k=job.skill;
        if(p.trials[k]==1 && int(trialsRng()%100)>=trialOdds(p)){
            ++p.failures[k];note(i,"trial failed / try again");
        } else {
            if(k==Pack && !replayBeforeGear){
                if(!p.skills[k]) p.discover(k);
                if(p.gear()==Gear::Pockets) p.pack=true;
                else p.equipment.push_back({Gear::Pack,p.pos});
            }else p.completeTrial(k);
            rememberFinding(i,k);
            note(i,std::string("discovered ")+recipes[k].name);
        }
    }
    return true;
}
bool mayStudy(const Person& p,int resource) const {
    if(!canWork(p.id-1,Study)) return false;
    if(resource==StoneNode && !canTakeStone(p)) return false;
    if(resource==4) return p.spaceLeft()+.00001>=.9;
    return (resource==2 || resource==3) && p.known[resource] && p.spaceLeft()+.00001>=.6 &&
        reachable(resources[resource]) && !flooded(resources[resource]);
}
bool study(int i,int resource,int source){
    if(!canWork(i,Study)) return false;
    auto& p=people[i];
    if(!mayStudy(p,resource)) return false;
    if(resource==4){
        if(!reserveWood(i,source)) return false;
    }
    p.trip=resource;
    p.task=Study;
    return true;
}
void startTrial(Person& p,int k){
    p.consume(k);
    p.job={77,-1,k,recipes[k].seconds};
}
bool wantsTrial(const Person& p,int k) const {
    if(k==Barrel && !p.historicalStores && p.skills[k]) return !p.barrel;
    if(k==Pack && !replayBeforeGear)
        return (p.skills[k] || p.clues[k]) && !p.gearCount(Gear::Pack);
    return !p.skills[k] && p.clues[k];
}
bool canTry(const Person& p,int k) const {
    return wantsTrial(p,k) && p.ready(k);
}
static constexpr Item fixtureOrder[]={Screen,Privy,Roll,Hearth,Hut,Cabin,Hanging,Mat,Rack,Post,Pot};
bool fitSpareEntrance(int i,int item){
    const auto& p=people[i];
    const auto& fitting=kit[item];
    // Keep gathered inputs for a known trial, even while another input or study is pending.
    for(int k=Rope;k<Footings;k++){
        if(!wantsTrial(p,k)) continue;
        const auto& trial=recipes[k];
        if(fitting.fibre && p.fibre<fitting.fibre+trial.fibre) return false;
        if(fitting.wood && p.sticks<fitting.wood+trial.sticks) return false;
    }
    return upgrade(i,item);
}
bool pursue(int i){
    if(!adult(i)) return false;
    auto& p=people[i];
    if(restrictedWork(i)) return false;
    if(!controlled[i] && p.hunger<.32 && p.thirst<.45 && p.tired<.65 && planSurplus(i)) return true;
    if(p.work<180 && !(p.wood>=2 && !p.clues[Rope] && p.wood<6)) return false;
    if(p.work==180 && time>=p.nextTalk){
        p.nextTalk=time+40;
        for(int j=0;j<size();j++){
            auto& q=people[j];
            if(!adult(j) || i==j || controlled[j] || p.pos.distance(q.pos)>3 || !available(j)) continue;
            if(design(i,j)) return true;
            if(q.work<180 && q.wood==0 && q.proposal<0) interact(j,i,Camp);
            for(int k=Branches;k<Footings;k++) if(beginLesson(i,j,k)) return true;
            interact(i,j,Chat);
            if(p.provisions && q.hunger>.52 && p.giving>.5 && interact(j,i,Gift))
                askHousehold(i,j);
            if(p.bed<0 && p.mood<.4 && spareBed(j)) interact(i,j,Invite);
            break;
        }
    }
    bool deferStudy=false;
    if(p.work==180){
        if(canCook(p) && p.hunger>.32 && (p.mealAt==0||time-p.mealAt>380)){
            startMeal(p);
            if(!p.simmering) p.reason="Cook gathered roots";
            return true;
        }
        for(int item:fixtureOrder){
            if(!p.skills[Meal] && item!=Screen && item!=Privy) continue;
            if(item==Hanging && p.colour<0) continue;
            if(upgrade(i,item)) return true;
        }
        deferStudy=p.nextStudy>time || p.thirst>.48 || p.hunger>.48;
        if(!deferStudy && p.bed>=0 && p.roomTime>120 && p.joy<0 && p.mood<.38){
            leaveBed(i);
            note(i,"left an uncomfortable home");
        }
    }
    if(!deferStudy){
        for(int k=Rope;k<Footings;k++){
            if(canTry(p,k)){
                startTrial(p,k);
                p.reason=recipes[k].clue;
                note(i,"trying a technique");
                return true;
            }
        }
    }
    // A ready trial gets first use of supplies. Fitting needs no study or gathering trip.
    if(p.work==180 && !controlled[i] && p.consent && !urgent(p) &&
       (fitSpareEntrance(i,PivotDoor) || fitSpareEntrance(i,WovenFlap)))
        return true;
    if(deferStudy) return false;
    if(p.work<180 && p.clues[Rope]) return false;
    // Reserve room for the next trial before gathering decoration materials.
    int resource=4;
    if(!p.skills[Rope] || !p.skills[Pack]) resource=3;
    else if(!p.skills[Masonry]) resource=2;
    else if(!p.skills[Fire] && !p.stone) resource=2;
    else if(p.skills[Meal] && p.furniture[Hearth] && !p.mealAt && !p.sticks) resource=4;
    else if(!replayBeforeMasonry && p.work==180 && p.project.claimed() && !p.project.masonry &&
            !p.patching() && (p.tool || p.bronzeAxes) && (p.dressedStone || p.stone<2))
        resource=p.dressedStone?4:2;
    else if(p.skills[Meal]){
        for(int k=StoneAxe;k<Footings;k++){
            if(!p.clues[k] || p.skills[k]) continue;
            auto& recipe=recipes[k];
            resource=p.fibre<recipe.fibre?3:p.stone<recipe.stone?2:4;
            if(study(i,resource,resource==4?nearestWood(i):-1)){
                p.reason=recipe.clue;
                return true;
            }
        }
        int wanted=-1;
        for(int item:fixtureOrder){
            if(item==Privy && !privySiteReady(p)) continue;
            if(p.furniture[item] || (item==Hanging && p.colour<0) || (item==Cabin && !p.skills[Footings])) continue;
            wanted=item;break;
        }
        if(wanted<0 && p.furniture[Privy] && !p.fibre) resource=3;
        else if(wanted<0 && p.sticks>=2) return false;
        if(wanted>=0){
            auto& def=kit[wanted];
            resource=p.fibre<def.fibre?3:p.stone<def.stone?2:4;
        }
    }
    if(p.furniture[Rack] && atFitting(p)){
        Good needed=resource==4?Good::Stick:resource==2?Good::Stone:Good::Fibre;
        if(moveStock(i,needed,false)){
            p.reason="Fetch supplies from rack";
            return true;
        }
        // Free room for the next gathering trip without shelving the requested material.
        double required=resource==4?.9:.6;
        if(p.spaceLeft()<required) for(auto kind:rackGoods){
            if(kind==needed || !moveStock(i,kind,true)) continue;
            p.reason="Store spare supplies at home";
            return true;
        }
    }
    int stand=resource==4?nearestWood(i):-1;
    if(resource==4 && stand<0 && !fireside && mayStudy(p,4)){
        // Return to a known stock area when the stands near home are exhausted.
        for(int k:p.discovered){
            auto& t=trees[k];
            if(t.stock<=0 || t.owner>=0 || flooded(t.pos) || !reachable(t.pos)) continue;
            destination[i]=t.pos;
            p.task=Walk;
            return true;
        }
    }
    if(!study(i,resource,stand)) return false;
    p.reason=resource==3?"Test reeds":resource==2?"Examine stone":"Gather trial wood";
    return true;
}
void metabolism(int i){
    auto& p=people[i];
    p.localRain=rain();
    bool dry=covered(i);
    if(dry) scoreRoom(i,place(i));
    else p.protection=p.comfort=p.joy=p.crowding=0;
    double before=p.tired;
    if(ecology()) exposureStep(i);
    else legacyExposure(p,dry);
    if(p.familyDemand>1) p.tired=std::min(1.,before+(p.tired-before)*p.familyDemand);
    if(p.tired>=.45) p.sleptWell=false;
    finishMetabolism(i,p,dry);
}
void legacyExposure(Person& p,bool dry){
    double exposure=legacy?1.:intensity*(biome==Ridge?1.15:1.);
    p.wet=std::clamp(p.wet+(rain()&&!dry?.012*exposure:-.004),0.,1.);
    p.cold=std::clamp(p.cold+(dry?-.012:p.wet*.008-.002),0.,1.);
    p.tired=std::clamp(p.tired+.0016+p.wet*.002,0.,1.);
    if(!legacy){
        p.tired=std::min(1.,p.tired+p.mass(replayBeforeGear)*.000065+(windy()?.001:0));
        p.thirst+=p.mass(replayBeforeGear)*.00008;
        p.cold=std::clamp(p.cold+(freeze()?.009:windy()?.004:0)*intensity*(1-p.protection),0.,1.);
    }
    if(fireside){
        // Physical exposure only. The policy receives no reward or instruction about the fire.
        double heat=std::clamp((4.5-p.pos.distance({}))/3.,0.,1.);
        p.wet=std::max(0.,p.wet-.028*heat);
        p.cold=std::max(0.,p.cold-.024*heat);
    }
}
void finishMetabolism(int i,Person& p,bool dry){
    p.thirst+=.004;
    p.hunger+=p.familyDemand*(!legacy && time-p.mealAt<120 && p.mealAt>0?.002:.003);
    if(!dry){
        p.mood=std::clamp(.48-p.wet*.2-p.cold*.25-p.tired*.2+p.intake.morale(),0.,1.);
    }
    p.symptom=p.cold>.7?"Shivering":p.tired>.8?"Heavy limbs":p.thirst>.72?"Dry mouth":p.hunger>.7?"Empty stomach":p.injury?"Sore shoulder":"Steady";
    if(wound[i] && p.collapse) p.symptom=wounds[wound[i]];
    p.status=p.symptom+" / "+p.reason;
    if(!fireside) p.goal=p.work==180?"Make home comfortable":"Get dry before night";
    if(time%60==1){
        logEvent(i,Shelter,dry?"under cover":place(i)>=0?"bed assigned / away":"without bed");
        if(std::max({p.hunger,p.thirst,p.tired,p.cold})>.72)
            logEvent(i,Needs,p.thirst>.72?"thirst":p.hunger>.72?"hunger":p.tired>.72?"fatigue":"cold");
    }
}
bool emergency(int i){
    auto& p=people[i];
    const bool collapseRisk=!legacy || p.job.type>=0 || p.task==Study;
    if(p.collapse>0){
        if(!replayBeforeMortality && p.collapse==1 && criticalCondition(i)){
            if(!p.rescue){
                p.rescue=rescueWindow;
                note(i,"Critical / rescue needed");
                logEvent(i,Needs,"Critical / rescue needed");
            }else --p.rescue;
            return true;
        }
        --p.collapse;
        p.tired=std::max(0.,p.tired-.025);
        if(p.collapse==0){
            p.rescue=0;
            p.dressed=false;
            p.task=Think;
            p.injury=wound[i]?12-p.careSeconds:0;
            p.careSeconds=0;
            wound[i]=0;
        }
        return true;
    }
    if(collapseRisk && (p.tired>=1 || p.hunger>1.18 || p.thirst>1.18)){
        cancelJob(i);
        release(p.partner>=0 && p.source<0?p.partner:i);
        p.collapse=18;
        p.task=Rest;
        if(adult(i) && (replayBeforeMortality || !criticalCondition(i))){
            p.hunger=std::min(.88,p.hunger);
            p.thirst=std::min(.9,p.thirst);
        }
        note(i,"collapsed / recovering");
        return true;
    }
    if(!replayBeforeMortality && adult(i) && p.partner<0 && !legacy && p.task!=Drink && p.task!=Eat &&
       (p.task==Walk || p.task==Gather || p.task==Build || p.task==Deliver || (p.task==Sleep && (p.thirst>.72 || p.hunger>.75)) || urgent(p)) &&
       (p.job.type<0 || urgent(p))){
        auto need=survivalTrip(p);
        if(need!=Think){
            cancelJob(i);
            release(i);
            p.task=need;
            p.reason=need==Drink?"Leave early for water":"Leave early for food";
            decision(i,"Emergency",p.reason);
        }
    }
    if(p.job.type>=0 && std::max(p.thirst,p.hunger)>=.96) cancelJob(i);
    if(p.partner>=0){
        auto& q=people[p.partner];
        int lead=p.source>=0?i:p.partner;
        if(time>people[lead].until || std::max({p.thirst,q.thirst,p.hunger,q.hunger,p.tired,q.tired})>=.98){
            release(lead);
            return true;
        }
    }
    if(!adult(i)) return false;
    if(!replayBeforeMortality && p.partner<0 && p.thirst>=1 && p.water && p.task==Eat){
        p.task=Drink;
        p.reason="Pause for carried water";
    }
    if(p.task!=Drink && p.task!=Eat && (p.thirst>=1 || p.hunger>=1)){
        release(i);
        p.task=p.thirst>=p.hunger?Drink:Eat;
        p.reason=p.task==Drink?"Urgent thirst":"Urgent hunger";
        decision(i,"Emergency",p.reason);
    }
    return false;
}
bool live(int i){
    if(!adult(i)) return false;
    auto& p=people[i];
    if(!fireside && !controlled[i] && !legacy && p.work==0 && p.wood==0 && p.proposal<0 && p.source<0 &&
       time>=p.nextTalk && p.social>.5 && available(i)){
        p.nextTalk=time+80;
        // A proposal is local. Each neighbour makes a separate choice.
        for(int j=0;j<size();j++){
            auto& neighbour=people[j];
            if(!adult(j) || i==j || controlled[j] || neighbour.work || neighbour.proposal>=0 || p.pos.distance(neighbour.pos)>4) continue;
            interact(j,i,Camp);
        }
    }
    if((p.retry==time || p.retry==time+1) && p.task==Think) return true;
    if(p.job.type>=0){
        return advanceJob(i);
    }
    if(legacy && p.task!=Study) return false;
    if(p.task==Sleep && covered(i) && p.mood<.35 && p.roomTime>120 && p.bed>=0){
        interact(i,p.bed,Depart);
        leaveBed(i);
        p.task=Think;
        note(i,"left crowded room");
    }
    if(p.task==Rest||covered(i)) p.injury=std::max(0,p.injury-1);
    if(time%120==0 && p.injury && !wound[i]) note(i,"strained shoulder");
    if(p.source<0 && p.partner>=0) return false;
    if(p.task==Study){
        Point goal=p.trip==4?trees[p.source].pos:resources[p.trip];
        if(navigate(p,goal,1.1)){
            if(p.trip==4){
                auto& tree=trees[p.source];
                if(p.payer){
                    finishCut(p,tree);
                }else{
                    int cut=p.skills[StoneAxe]?std::min({3,tree.stock,int(p.spaceLeft()/.9)}):1;
                    extract(tree,cut,p);
                    if(cut>0) stoneJob(i,History::Sticks,cut);
                    p.sticks+=cut;
                    p.packWood.add(tree.species,cut);
                }
                tree.owner=-1;
                p.source=-1;
            } else if(p.trip==3){
                int picked=std::min(int(p.spaceLeft()/.6),(biome==Marsh?3:2)+int(p.skills[StoneAxe]));
                if(ecology()){
                    picked=std::min({picked,harvest[Reeds].units,productSpec(Reeds).yield});
                    if(!picked){p.task=Think;p.nextStudy=time+productSpec(Reeds).interval;return true;}
                    harvest[Reeds].take(time,productSpec(Reeds).interval,picked);
                    ++stockRevision;
                }
                p.fibre+=picked;
                if(picked>0) stoneJob(i,History::Reeds,picked);
                if(!p.clues[Rope]) note(i,recipes[Rope].clue);
                p.clues.set(Rope);
            } else {
                int collected=takeStone(p);
                p.stone+=collected;
                if(collected) recordExtraction(i,resources[StoneNode]);
                if(collected) p.clues.set(Masonry);
            }
            p.task=Think;
            p.nextStudy=time+3;
        }
        return true;
    }
    return false;
}
