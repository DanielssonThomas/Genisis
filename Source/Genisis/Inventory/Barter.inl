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
        worker.task==Study && worker.trip==4 && worker.source>=0 &&
        worker.source<int(trees.size()) && trees[worker.source].owner==worker.id-1;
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
    buyer.offer={};
    worker.payer=0;
    logEvent(worker.id-1,Cooperation,"delivered one stick for food",i);
}
