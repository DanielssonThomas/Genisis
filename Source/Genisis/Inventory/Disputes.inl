// Each buyer disputes a missed deadline once. Open facts survive normal
// history rotation. The refund is separate: the buyer still owns the food.
bool replayBeforeDisputes=false;
bool validDisputes() const {
    std::set<std::pair<int,int>> unpaid;
    for(auto& a:agreements) if(a.kind==TimberDispute){
        if(a.from<0 || a.to<0 || a.from>=size() || a.to>=size() || a.from==a.to || a.started<0 || a.started>time ||
           (a.outcome!=0 && a.outcome!=1 && !(a.outcome==-2 &&
            (people[a.from].deathCause || people[a.to].deathCause)))) return false;
        if(a.outcome){
            if(a.finished<a.started || a.finished>time) return false;
        }else if(a.finished || !unpaid.emplace(a.from,a.to).second ||
                 (people[a.to].offer.priced && people[a.to].offer.claimant==people[a.from].id)) return false;
    }
    return true;
}
const Agreement* openCut(int buyer,int worker) const {
    for(auto& a:agreements)
        if(a.kind==TimberDispute && !a.outcome && a.from==worker && a.to==buyer) return &a;
    return nullptr;
}
void disputeCut(int buyer,int worker){
    if(replayBeforeDisputes || !member(worker) || !member(buyer)) return;
    auto& p=people[buyer];
    auto& q=people[worker];
    if(q.source<0 || q.source>=int(trees.size()) || !canDeliverCut(p,q,trees[q.source]) ||
       urgent(q) || urgent(p) || q.collapse || p.collapse || openCut(buyer,worker)) return;
    int id=promise(worker,buyer,TimberDispute);
    auto& link=p.ties[worker];
    link.trust=std::max(-.5,link.trust-.25);
    if(link.evidence.size()>=4) link.evidence.erase(link.evidence.begin());
    link.evidence.push_back(id);
    logEvent(buyer,Refused,"disputed late wood #"+std::to_string(id)+" / food returned / one stick due",worker);
    signalDecision(buyer);
}
bool canRepay(int worker,int buyer) const {
    return member(worker) && member(buyer) && people[worker].consent && nearby(worker,buyer) &&
        available(worker) && people[worker].task==Think && !urgent(people[worker]) && !urgent(people[buyer]) &&
        people[worker].sticks>0 && people[buyer].canCarry(Good::Stick,1) && openCut(buyer,worker);
}
bool repayCut(int worker,int buyer){
    if(!canRepay(worker,buyer)) return false;
    auto& debt=*fact(openCut(buyer,worker)->id);
    auto& p=people[buyer];
    auto& q=people[worker];
    p.receiveStock(q.takeStock(Good::Stick,1));
    debt.outcome=1;
    debt.finished=time;
    auto& link=p.ties[worker];
    link.trust=std::min(.5,link.trust+.1);
    logEvent(worker,Cooperation,"repaid one stick #"+std::to_string(debt.id),buyer);
    signalDecision(buyer);
    return true;
}
bool tryOfflineRepayment(int i){
    if(controlled[i] || replayBeforeDisputes || talking() || urgent(people[i])) return false;
    for(auto& a:agreements){
        if(a.kind!=TimberDispute || a.outcome || (a.from!=i && a.to!=i)) continue;
        auto& worker=people[a.from];
        if(controlled[a.from] || controlled[a.to] || scheduled(a.from) || scheduled(a.to) ||
           awaitingAnswer(a.from) || awaitingAnswer(a.to) || inbox[a.from].sender>=0 || inbox[a.to].sender>=0 ||
           worker.giving<.4 || !repayCut(a.from,a.to)) continue;
        worker.reason="Replaced a missed stick";
        worker.job={79,-1,0,4};
        return a.from==i;
    }
    return false;
}
