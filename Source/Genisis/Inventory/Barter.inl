// A paid job uses the worker's normal Study reservation. Its payment stays
// with the buyer until extraction and handoff occur in the same step.
bool replayBeforeBarter=false;
static bool priced(const std::string& action){
    return action=="barter-timber" || action=="hire-wood";
}
int localStand(int j) const {
    for(int k:people[j].discovered)
        if(people[j].pos.distance(trees[k].pos)<=1.1 && visibleStock(people[j],k)) return k;
    return -1;
}
bool canTrade(int i,int j,const std::string& action) const {
    if(!sameCamp(i,j)) return false;
    auto& buyer=people[i];
    auto& worker=people[j];
    auto& a=buyer.offer;
    if(replayBeforeBarter || !fireside || !priced(action) ||
       !available(i) || !nearby(i,j) || !buyer.consent || urgent(buyer) || urgent(worker) ||
       !buyer.canCarry(Good::Stick,1) ||
       openCut(i,j) || !worker.canStoreFood() || worker.payer || buyer.payer) return false;
    if(a.goods.units){
        if(!a.priced || !a.awaitingReply || a.claimant!=worker.id ||
           !matchesGiftPrompt(buyer) || inbox[j].choice.action!=action || !a.fresh(time)) return false;
    }else if(!buyer.provisions || (buyer.foodExpiry && buyer.foodExpiry<=time)) return false;
    return action=="barter-timber"?worker.sticks>0:
        worker.skills[Branches] && mayStudy(worker,4) && localStand(j)>=0;
}
bool replayBeforeProfessions=false;
static constexpr int MakeAxe=81;

bool axePartners(int i,int j) const {
    if(!sameCamp(i,j)) return false;
    auto& buyer=people[i];
    auto& maker=people[j];
    return adult(i) && adult(j) && !controlled[i] && !controlled[j] &&
        buyer.consent && maker.consent && !buyer.collapse && !maker.collapse &&
        !urgent(buyer) && !urgent(maker) && !scheduled(i) && !scheduled(j) &&
        !buyer.obligation && !maker.obligation && !restrictedWork(j) && !buyer.payer && (!maker.payer || maker.payer==buyer.id) &&
        !(talking() && (participant(i) || participant(j))) && !buyer.rescue && !maker.rescue &&
        buyer.pos.distance(maker.pos)<=3 && !buyer.tool && !buyer.skills[StoneAxe] &&
        needsPick() && maker.skills[StoneAxe] && maker.ready(StoneAxe) &&
        !maker.offer.goods.units && maker.canStoreFood() && !openCut(i,j);
}
bool beginAxe(int i,int j){
    auto& buyer=people[i];
    auto& maker=people[j];
    if(maker.payer || buyer.provisions<2 || buyer.stale(time) || maker.provisions || maker.hunger<.4 ||
       !freeForHome(i) || !freeForHome(j) || !axePartners(i,j)) return false;
    if(time>std::numeric_limits<int>::max()-offerLifetime ||
       !holdGift(buyer,maker,time+recipes[StoneAxe].seconds)) return false;
    buyer.offer.priced=true;
    buyer.offer.awaitingReply=false;
    maker.payer=buyer.id;
    maker.job={MakeAxe,-1,StoneAxe,recipes[StoneAxe].seconds};
    maker.reason="Make a stone axe for one serving";
    buyer.reason="One serving for a stone axe";
    logEvent(j,Cooperation,"started a stone axe for food",i);
    return true;
}
bool tryAxeOrder(int i){
    auto& p=people[i];
    if(replayBeforeProfessions || !needsPick() || !fireside || talking() || controlled[i]) return false;
    // Either partner can plan first. Find a match before taking unrelated work.
    if(p.provisions>=2 && !p.tool){
        for(int j=0;j<size();++j) if(i!=j && beginAxe(i,j)) return true;
    }else if(!p.provisions && p.hunger>=.4 && p.skills[StoneAxe]){
        for(int j=0;j<size();++j) if(i!=j && beginAxe(j,i)) return true;
    }
    return false;
}
bool advanceAxe(int j){
    auto& maker=people[j];
    int i=workerIndex(maker.payer);
    if(i<0 || !axePartners(i,j) || !people[i].offer.fresh(time) ||
       !contracted(people[i],maker)){
        cancelJob(j);
        return true;
    }
    // The job occupies the maker, so the materials stay in the pack until
    // settlement. Rechecking stock avoids both fabricated inputs and refunds.
    if(--maker.job.remaining) return true;
    auto& buyer=people[i];
    const auto& bill=recipes[StoneAxe];
    maker.spendMaterials(bill.sticks,bill.stone,bill.fibre);
    buyer.tool=true;
    maker.receiveStock(buyer.offer.goods);
    councilFor(i).currency.settled();
    buyer.offer={};
    maker.payer=0;
    maker.job={};
    maker.reason="Made a stone axe for one serving";
    logEvent(j,Cooperation,"delivered a stone axe for one serving",i);
    return true;
}
bool tryOfflineTrade(int i){
    auto& p=people[i];
    if(!fireside || replayBeforeBarter || controlled[i] || talking() || p.payer || p.sticks ||
       !p.provisions || urgent(p) || p.offer.goods.units) return false;
    for(int j=0;j<size();++j){
        if(controlled[j] || !nearby(i,j) || people[j].provisions || people[j].hunger<.4 ||
           inbox[j].sender>=0 || scheduled(j)) continue;
        if(trade(i,j,people[j].sticks?"barter-timber":"hire-wood")){
            p.reason="One serving for timber";
            return true;
        }
    }
    return false;
}
bool trade(int i,int j,const std::string& action){
    if(!canTrade(i,j,action)) return false;
    auto& buyer=people[i];
    auto& worker=people[j];
    auto& a=buyer.offer;
    if(!a.goods.units && !holdPrice(buyer,worker)) return false;
    clearGiftPrompt(buyer);
    a.awaitingReply=false;
    if(action=="hire-wood"){
        if(!study(j,4,localStand(j))){
            revokeStock(buyer.id);
            return false;
        }
        worker.payer=buyer.id;
        worker.reason="Gather one stick for a serving";
        logEvent(j,Cooperation,"accepted wood work for food",i);
    }else{
        buyer.receiveStock(worker.takeStock(Good::Stick,1));
        worker.receiveStock(a.goods);
        councilFor(i).currency.settled();
        a={};
        logEvent(j,Cooperation,"traded one stick for food",i);
    }
    return true;
}
bool holdPrice(Person& buyer,Person& worker){
    if(!holdGift(buyer,worker,time+20)) return false;
    buyer.offer.priced=true;
    return true;
}
bool contracted(const Person& buyer,const Person& worker) const {
    auto& a=buyer.offer;
    return a.priced && !a.awaitingReply && a.claimant==worker.id && worker.payer==buyer.id &&
        (worker.job.type==MakeAxe ||
         (worker.task==Study && worker.trip==4 && worker.source>=0 &&
          worker.source<int(trees.size()) && trees[worker.source].owner==worker.id-1));
}
bool canDeliverCut(const Person& buyer,const Person& worker,const Tree& tree) const {
    return contracted(buyer,worker) && buyer.consent && worker.consent &&
        buyer.pos.distance(worker.pos)<=3 && buyer.canCarry(Good::Stick,1) && worker.canStoreFood() &&
        tree.stock && !flooded(tree.pos);
}
void finishCut(Person& worker,Tree& tree){
    int i=workerIndex(worker.payer);
    if(i<0) return;
    auto& buyer=people[i];
    if(!buyer.offer.fresh(time) || !canDeliverCut(buyer,worker,tree)){
        revokeStock(buyer.id);
        return;
    }
    extract(tree,1,worker);
    Inventory::Batch stick;
    stick.kind=Good::Stick;
    stick.units=1;
    stick.species.add(tree.species,1);
    buyer.receiveStock(stick);
    worker.receiveStock(buyer.offer.goods);
    councilFor(i).currency.settled();
    buyer.offer={};
    worker.payer=0;
    logEvent(worker.id-1,Cooperation,"delivered one stick for food",i);
}
