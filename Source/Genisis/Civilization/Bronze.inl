// A vein is shared, but knowledge, pack contents and work all belong to a resident.
struct Vein {
    Good kind;
    Point pos;
    int units;
};
static constexpr int oreLots=12;
std::array<Vein,2> deposits{{{Good::Copper,{12,6},9*oreLots},{Good::Tin,{-7,9},oreLots}}};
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
bool metalInputs(const Person& p,int kind) const {
    if(kind==MineCopper || kind==MineTin){
        auto& vein=deposits[kind-MineCopper];
        return p.seams[kind-MineCopper] && vein.units>0 && (p.tool || p.bronzeAxes) && p.canCarry(vein.kind,1) &&
            reachable(vein.pos) && !flooded(vein.pos);
    }
    if(kind==ExperimentBronze)
        return !p.metalworking && p.skills[Fire] && p.skills[StoneAxe] && p.copper && p.tin;
    if(!p.metalworking || !p.sticks) return false;
    return kind==SmeltBronze?p.copper>=9 && p.tin>=1:p.bronze>=5;
}
bool startMetal(int i,int kind){
    if(!metalJob(kind) || i<0 || i>=size() || !metalWorker(i) || !available(i) ||
       awaitingAnswer(i) || trips[i].guide>=0) return false;
    auto& p=people[i];
    if(!metalInputs(p,kind)) return false;
    p.job={kind,-1,0,metalSeconds(kind)};
    switch(kind){
        case MineCopper: p.reason="Mine copper at the east seam";break;
        case MineTin: p.reason="Mine tin at the west seam";break;
        case ExperimentBronze: p.reason="Test a copper / tin alloy";break;
        case SmeltBronze: p.reason="Smelt 9 copper + 1 tin with 1 stick";break;
        case ForgeAxe: p.reason="Fit a stick to 5 bronze";break;
    }
    return true;
}
bool mineOre(int i,int seam){
    return seam>=0 && seam<int(deposits.size()) && startMetal(i,MineCopper+seam);
}
bool smeltBronze(int i){return startMetal(i,SmeltBronze);}
bool forgeAxe(int i){return startMetal(i,ForgeAxe);}

// Keep all inputs in the ordinary pack until completion. A lost input,
// interrupted job or exhausted seam can never leave a partial conversion.
bool advanceMetal(int i){
    auto& p=people[i];
    int kind=p.job.type;
    if(!metalWorker(i) || !metalInputs(p,kind)){
        cancelJob(i);
        return true;
    }
    if(kind<=MineTin){
        auto& vein=deposits[kind-MineCopper];
        if(p.pos.distance(vein.pos)>1.1){
            navigate(p,vein.pos,1.1);
            return true;
        }
        if(--p.job.remaining) return true;
        --vein.units;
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
        if((p.copper<9 && (!p.seams[0] || !deposits[0].units)) ||
           (!p.tin && (!p.seams[1] || !deposits[1].units))) return false;
        if(p.copper<9) return mineOre(i,0);
        if(!p.tin) return mineOre(i,1);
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
    int copperLeft=deposits[0].units,tinLeft=deposits[1].units;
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
        alloy+=p.carriedStock(Good::Bronze);
        axes+=p.carriedStock(Good::BronzeAxe);
    }
    return made==freshBatches && copperLeft+made*9==9*oreLots && tinLeft+made==oreLots &&
        alloy+5*cast==10*made && axes==cast;
}
