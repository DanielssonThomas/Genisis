// Storm boundary. Public calls take resident IDs, including the contributor's
// ID as the key to their one outstanding offer. Only the contributor opens it.
using Good=Inventory::Good;
static constexpr int offerLifetime=60;
bool replayBeforeStock=false;

int ownedStock(int owner,Good kind) const {
    int i=workerIndex(owner);
    return i<0?0:people[i].carriedStock(kind);
}
bool offerStock(int owner,std::vector<int> permitted,Good kind,int units){
    int i=workerIndex(owner);
    if(i<0 || permitted.empty() || permitted.size()>=people.size() ||
       time>std::numeric_limits<int>::max()-offerLifetime) return false;
    auto& p=people[i];
    if(!p.consent || p.offer.goods.units || units<=0 || units>p.availableStock(kind)) return false;
    if(kind==Good::Food && p.foodExpiry && p.foodExpiry<=time) return false;
    std::sort(permitted.begin(),permitted.end());
    int previous=0;
    for(int actor:permitted){
        if(actor==owner || actor==previous || workerIndex(actor)<0 || !sameCamp(i,actor-1)) return false;
        previous=actor;
    }
    p.offer={p.takeStock(kind,units),std::move(permitted),0,time+offerLifetime};
    return true;
}
bool matchesGiftPrompt(const Person& owner) const {
    auto& a=owner.offer;
    int j=workerIndex(a.claimant);
    if(j<0 || !a.awaitingReply) return false;
    auto& msg=inbox[j];
    return msg.sender==owner.id-1 && (a.priced?priced(msg.choice.action):msg.choice.action=="offer-food") &&
        msg.choice.target==a.claimant && msg.expires==a.deadline-1;
}
bool canClaimStock(int actor,int owner) const {
    int i=workerIndex(owner),j=workerIndex(actor);
    if(i<0 || j<0 || i==j || !sameCamp(i,j)) return false;
    auto& p=people[i];
    auto& a=p.offer;
    return !a.priced && p.consent && people[j].consent && a.permits(actor) && a.fresh(time) &&
        (!a.awaitingReply || matchesGiftPrompt(p));
}
bool reserveStock(int actor,int owner){
    if(!canClaimStock(actor,owner)) return false;
    auto& a=people[workerIndex(owner)].offer;
    if(a.marker){
        auto& board=councilFor(actor-1);
        if(!board.groupPlan.civic || board.groupPlan.planner!=actor || !board.trailSurvey.allowance ||
           board.trailSurvey.reserved || board.trailSurvey.used || time>=board.trailSurvey.until ||
           a.deadline<board.trailSurvey.until || !civicPower(actor-1,Charter::Work) ||
           !civicPower(actor-1,Charter::Stock) || !surveyMandate(campOf(actor-1),Charter::Stock)) return false;
    }
    if(a.claimant) return false;
    a.claimant=actor;
    if(a.marker) councilFor(actor-1).trailSurvey.reserved=owner;
    return true;
}
// A controlled recipient can decline an offer through the inbox. Removing
// the corresponding prompt also invalidates a delayed provider reply.
void clearGiftPrompt(const Person& owner){
    if(!matchesGiftPrompt(owner)) return;
    int j=workerIndex(owner.offer.claimant);
    recipients[owner.id-1].remove(j);
    inbox[j]={};
}
void cancelWork(const Person& buyer){
    auto& a=buyer.offer;
    if(a.priced && !a.awaitingReply){
        int j=workerIndex(a.claimant);
        if(j>=0 && people[j].payer==buyer.id){
            auto& worker=people[j];
            worker.payer=0;
            if(worker.job.type==MakeAxe) worker.job={};
            if(worker.task==Study && worker.trip==4 && worker.source>=0){
                trees[worker.source].owner=-1;
                worker.source=-1;
                worker.task=Think;
            }
        }
    }
}

bool revokeStock(int owner){
    int i=workerIndex(owner);
    if(i<0 || !people[i].offer.goods.units) return false;
    cancelWork(people[i]);
    clearGiftPrompt(people[i]);
    if(people[i].offer.marker && councilFor(i).trailSurvey.reserved==owner) councilFor(i).trailSurvey.reserved=0;
    people[i].returnOffer();
    return true;
}
bool canCollectStock(int actor,int owner,bool acceptExcess=false) const {
    if(!canClaimStock(actor,owner)) return false;
    auto& contributor=people[workerIndex(owner)];
    auto& recipient=people[workerIndex(actor)];
    auto& a=contributor.offer;
    if(a.claimant!=actor || contributor.pos.distance(recipient.pos)>(fireside?3:12) ||
       !recipient.canCarry(a.goods.kind,a.goods.units,acceptExcess && !replayBeforeGear)) return false;
    return true;
}
bool collectStock(int actor,int owner,bool acceptExcess=false){
    if(!canCollectStock(actor,owner,acceptExcess)) return false;
    auto& contributor=people[workerIndex(owner)];
    auto& recipient=people[workerIndex(actor)];
    auto& a=contributor.offer;
    if(a.marker) return false;
    recipient.receiveStock(a.goods);
    clearGiftPrompt(contributor);
    a={};
    return true;
}
bool holdGift(Person& donor,Person& recipient,int expires){
    if(!offerStock(donor.id,{recipient.id},Good::Food,1)) return false;
    if(!reserveStock(recipient.id,donor.id)){
        donor.returnOffer();
        return false;
    }
    donor.offer.awaitingReply=true;
    donor.offer.deadline=expires+1; // Replies are valid through the final second.
    return true;
}
bool giveFood(Person& donor,Person& recipient){
    if(!sameCamp(donor.id-1,recipient.id-1)) return false;
    if(donor.offer.awaitingReply && donor.offer.claimant==recipient.id)
        return collectStock(recipient.id,donor.id);
    if(!donor.consent || !recipient.consent || !donor.provisions || !recipient.canStoreFood()) return false;
    recipient.receiveStock(donor.takeStock(Good::Food,1));
    return true;
}
void withdrawPermission(int actor){
    for(auto& p:people){
        auto& a=p.offer;
        if(!a.goods.units) continue;
        if((a.priced || a.marker) && (p.id==actor || a.claimant==actor || (a.marker && a.permits(actor)))){
            revokeStock(p.id);
            continue;
        }
        std::erase(a.permitted,actor);
        if(p.id==actor || a.permitted.empty()) p.returnOffer();
        else if(a.claimant==actor) a.claimant=0;
    }
}
void tendOffer(Person& p){
    auto& a=p.offer;
    if(!a.goods.units) return;
    if(a.goods.expiry && a.goods.expiry<=time){
        // An offer is atomic. Release its surviving servings when part spoils.
        p.wastedFood+=a.goods.discardExpired(time);
        cancelWork(p);
        clearGiftPrompt(p);
        if(a.goods.units) p.returnOffer();
        else a={};
        p.remember("Discarded spoiled food");
    }else if(a.deadline<=time || !p.consent || (a.awaitingReply && !matchesGiftPrompt(p))){
        if(a.priced && !a.awaitingReply && a.deadline<=time) disputeCut(p.id-1,a.claimant-1);
        revokeStock(p.id);
    }else if(a.claimant){
        int j=workerIndex(a.claimant);
        if(j<0 || !people[j].consent){
            if(a.awaitingReply || a.priced || a.marker) revokeStock(p.id);
            else a.claimant=0;
        }
    }
}
bool validOffers() const {
    for(auto& p:people){
        auto& a=p.offer;
        if(p.payer && (workerIndex(p.payer)<0 || !sameCamp(p.id-1,p.payer-1) ||
           !contracted(people[p.payer-1],p))) return false;
        if(!a.goods.units){
            if(a.priced || a.marker) return false;
            continue;
        }
        if(a.marker && (a.priced || a.awaitingReply || a.goods.kind!=Good::Stick || a.goods.units!=1 ||
           a.permitted.size()!=1 || (a.claimant && councilFor(p.id-1).trailSurvey.reserved!=p.id))) return false;
        if(a.priced && (a.claimant==p.id || a.goods.kind!=Good::Food || a.goods.units!=1 || a.permitted.size()!=1 ||
           workerIndex(a.claimant)<0 || (!a.awaitingReply && !contracted(p,people[a.claimant-1])))) return false;
        if(workerIndex(p.id)<0 || !p.consent || !p.validBatch(a.goods) || !a.fresh(time) ||
           a.deadline-time>offerLifetime || a.permitted.empty() ||
           (a.claimant && (workerIndex(a.claimant)<0 || !people[a.claimant-1].consent || !a.permits(a.claimant)))) return false;
        int previous=0;
        for(int actor:a.permitted){
            if(actor==p.id || actor<=previous || workerIndex(actor)<0 || !sameCamp(p.id-1,actor-1)) return false;
            previous=actor;
        }
        if(a.awaitingReply && (a.goods.kind!=Good::Food || a.goods.units!=1 ||
           a.permitted.size()!=1 || !matchesGiftPrompt(p))) return false;
    }
    return true;
}
