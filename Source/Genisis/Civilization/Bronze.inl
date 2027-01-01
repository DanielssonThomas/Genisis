// A vein is shared, but knowledge, pack contents and work all belong to a resident.
struct Vein {
    Good kind;
    Point pos;
    int units;
};
static constexpr int oreLots=12;
std::vector<Vein> deposits{{Good::Copper,{12,6},9*oreLots},{Good::Tin,{-7,9},oreLots}};
int unmined(Good kind) const {
    int units=0;
    for(auto& vein:deposits) if(vein.kind==kind) units+=vein.units;
    return units;
}
int knownSource(const Person& actor,int kind) const {
    int nearest=-1;
    for(int k=kind-MineCopper;k<int(deposits.size());k+=2){
        if(!actor.knowsSeam(k) || !deposits[k].units || flooded(deposits[k].pos)) continue;
        if(nearest<0 || actor.pos.distance(deposits[k].pos)<actor.pos.distance(deposits[nearest].pos))
            nearest=k;
    }
    return nearest;
}
bool replayBeforeBronze=false;
int freshBatches=0;
static constexpr int MineCopper=82,MineTin=83,ExperimentBronze=84,SmeltBronze=85,ForgeAxe=86;
static bool metalJob(int kind){return kind>=MineCopper && kind<=ForgeAxe;}
static const char* metalAction(int kind){
    static constexpr const char* names[]={"mine-copper","mine-tin","test-alloy","smelt-bronze","forge-axe"};
    return names[kind-MineCopper];
}
static int metalSeconds(int kind){
    if(kind==ExperimentBronze) return 18;
    if(kind==SmeltBronze) return 24;
    if(kind==ForgeAxe) return 16;
    return 3;
}
bool metalWorker(int i) const {
    auto& p=people[i];
    return !replayBeforeBronze && adult(i) && canWork(i,Study) && p.consent && !p.rescue &&
        !p.collapse && !p.payer && !p.obligation && !p.offer.goods.units && !p.load &&
        p.task==Think && !scheduled(i) && !urgent(p) && !(talking() && participant(i));
}
bool metalInputs(const Person& p,int kind,int seam=-1) const {
    if(kind==MineCopper || kind==MineTin){
        if(seam<0) seam=knownSource(p,kind);
        if(seam<0 || seam>=int(deposits.size()) || seam%2!=kind-MineCopper) return false;
        auto& vein=deposits[seam];
        return p.knowsSeam(seam) && vein.units>0 && (p.tool || p.bronzeAxes) && p.canCarry(vein.kind,1) &&
            reachable(vein.pos) && !flooded(vein.pos);
    }
    if(kind==ExperimentBronze)
        return !p.metalworking && p.skills[Fire] && p.skills[StoneAxe] && p.copper && p.tin;
    if(!p.metalworking || !p.sticks) return false;
    return kind==SmeltBronze?p.copper>=9 && p.tin>=1:p.bronze>=5;
}
bool startMetal(int i,int kind,int seam=-1){
    if(!metalJob(kind) || i<0 || i>=size() || !metalWorker(i) || !available(i) ||
       awaitingAnswer(i) || trips[i].guide>=0) return false;
    auto& p=people[i];
    if(kind<=MineTin && seam<0) seam=knownSource(p,kind);
    if(!metalInputs(p,kind,seam)) return false;
    // The existing recipe variant distinguishes local and distant mining jobs.
    p.job={kind,-1,seam>=2?1:0,metalSeconds(kind)};
    switch(kind){
        case MineCopper: p.reason=seam>=2?"Mine tropical copper":"Mine copper at the east seam";break;
        case MineTin: p.reason=seam>=2?"Mine tundra tin":"Mine tin at the west seam";break;
        case ExperimentBronze: p.reason="Test a copper / tin alloy";break;
        case SmeltBronze: p.reason="Smelt 9 copper + 1 tin with 1 stick";break;
        case ForgeAxe: p.reason="Fit a stick to 5 bronze";break;
    }
    return true;
}
bool mineOre(int i,int seam){
    return seam>=0 && seam<int(deposits.size()) && startMetal(i,MineCopper+seam%2,seam);
}
bool smeltBronze(int i){return startMetal(i,SmeltBronze);}
bool forgeAxe(int i){return startMetal(i,ForgeAxe);}

// Keep all inputs in the ordinary pack until completion. A lost input,
// interrupted job or exhausted seam can never leave a partial conversion.
bool advanceMetal(int i){
    auto& p=people[i];
    int kind=p.job.type;
    int seam=kind-MineCopper+2*p.job.skill;
    if(!metalWorker(i) || !metalInputs(p,kind,seam)){
        cancelJob(i);
        return true;
    }
    if(kind<=MineTin){
        auto& vein=deposits[seam];
        if(p.pos.distance(vein.pos)>1.1){
            navigate(p,vein.pos,1.1);
            return true;
        }
        if(--p.job.remaining) return true;
        --vein.units;
        recordExtraction(i,vein.pos);
        if(auto it=residences.find(i);it!=residences.end() &&
           it->second.seam==seam && it->second.collected<it->second.batchLimit())
            ++it->second.collected;
        p.receiveStock({vein.kind,1});
        note(i,kind==MineCopper?"Mined one copper":"Mined one tin");
    }else{
        if(flooded(fittingSite(p)) || p.project.fire.active()){
            cancelJob(i);
            return true;
        }
        if(!navigate(p,fittingSite(p),1.1) || --p.job.remaining) return true;
        if(kind==ExperimentBronze){
            ++p.metalTrials;
            p.metalworking=p.metalTrials>1 || int(trialsRng()%100)<trialOdds(p);
            if(p.metalworking) rememberFinding(i,TechniqueCount);
            note(i,p.metalworking?"Discovered bronzeworking":"Alloy trial failed / retained clue");
        }else if(kind==SmeltBronze){
            p.takeStock(Good::Copper,9);
            p.takeStock(Good::Tin,1);
            p.spendSticks(1);
            p.receiveStock({Good::Bronze,10});
            ++p.smelts;
            ++freshBatches;
            history.batches.push_back({time,i});
            reviewAge();
            logEvent(i,Learning,"Fresh batch #"+std::to_string(freshBatches)+" / 9 copper + 1 tin + 1 stick -> 10 bronze");
        }else{
            p.takeStock(Good::Bronze,5);
            p.spendSticks(1);
            p.receiveStock({Good::BronzeAxe,1});
            ++p.axesMade;
            reviewAge();
            logEvent(i,Learning,"5 bronze + 1 wooden handle -> 1 bronze axe");
        }
    }
    p.job={};
    return true;
}
bool planBronze(int i){
    auto& p=people[i];
    if(!fireside || controlled[i] || p.work<180 || !p.skills[StoneAxe] || !p.skills[Fire] ||
       !metalWorker(i) || p.carriedStock(Good::BronzeAxe) || p.patching()) return false;
    // Experienced crafters initiate experiments. Anyone can continue their
    // own investigation after obtaining a sample or retaining a trial clue.
    if(!p.metalworking && !p.metalTrials && !p.copper && !p.tin && p.skill<23) return false;
    bool cast=p.bronze>=5;
    if(!cast){
        if((p.copper<9 && knownSource(p,MineCopper)<0) ||
           (!p.tin && knownSource(p,MineTin)<0)) return false;
        if(p.copper<9) return startMetal(i,MineCopper);
        if(!p.tin) return startMetal(i,MineTin);
        if(!p.metalworking) return startMetal(i,ExperimentBronze);
    }
    if(!p.sticks){
        if(!study(i,4,nearestWood(i))) return false;
        p.reason=cast?"Gather a wooden handle":"Gather smelting fuel";
        return true;
    }
    return cast?forgeAxe(i):smeltBronze(i);
}
bool validBronze(int schema) const {
    for(auto& vein:deposits) if(vein.units<0 || vein.units>oreLots*9) return false;
    int copperLeft=unmined(Good::Copper),tinLeft=unmined(Good::Tin);
    if(copperLeft<0 || copperLeft>9*oreLots || tinLeft<0 || tinLeft>oreLots ||
       freshBatches<0 || freshBatches>oreLots) return false;
    int made=0,alloy=0,axes=0,cast=0;
    for(int camp=0;camp<campCount();++camp){
        int reserve=council(camp).currency.reserve;
        if(reserve<0 || reserve>oreLots*10-alloy) return false;
        alloy+=reserve;
    }
    for(auto& p:people){
        if(p.metalTrials<0 || p.metalTrials>2 || (p.metalTrials==2 && !p.metalworking) ||
           p.smelts<0 || p.smelts>oreLots || p.axesMade<0 || p.axesMade>oreLots*2 ||
           p.bronzeCourses<0 || (schema<39 && (metalJob(p.job.type) || p.offer.goods.kind>Good::Stick))) return false;
        if(!p.metalworking && (p.smelts || p.axesMade)) return false;
        for(auto kind:{Good::Copper,Good::Tin,Good::Bronze,Good::BronzeAxe}){
            int amount=p.availableStock(kind);
            if(amount<0 || amount>oreLots*10 || (p.offer.goods.kind==kind &&
               (p.offer.goods.units<0 || p.offer.goods.units>oreLots*10-amount))) return false;
        }
        made+=p.smelts;
        cast+=p.axesMade;
        copperLeft+=p.carriedStock(Good::Copper);
        tinLeft+=p.carriedStock(Good::Tin);
        alloy+=p.carriedStock(Good::Bronze)+(p.bronzePot?potBronze:0);
        axes+=p.carriedStock(Good::BronzeAxe);
    }
    return made==freshBatches && copperLeft+made*9==9*oreLots && tinLeft+made==oreLots &&
        alloy+5*cast==10*made && axes==cast;
}
