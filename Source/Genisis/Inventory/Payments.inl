// The quoted exchange is one free stick for one unit. No credit, pending
// delivery or lien: the seller decides before either pack is touched.
bool paymentParticipant(int i) const {
    if(!available(i) || !people[i].consent || urgent(people[i]) || scheduled(i) ||
       inbox[i].sender>=0 || awaitingAnswer(i) || (talking() && participant(i))) return false;
    auto& p=people[i];
    return p.task==Think && !p.obligation && !p.payer && !p.offer.goods.units && !p.rescue && !p.deathCause && !waiting[i];
}
const char* unitBlocker(const UnitRequest& q) const {
    int i=q.actor,j=q.peer;
    if(!sameCamp(i,j)) return "Outside camp";
    auto& terms=councilFor(i).currency;
    if(replayBeforePayments || !terms.adopted()) return "No charter";
    if(q.quotedAt!=time || q.sequence!=sequenceNumber(campOf(i)) || q.sequence==std::numeric_limits<int>::max()) return "Expired request";
    if(!paymentParticipant(i)) return "Holder unavailable";
    if(!terms.accepts(i+1)) return "Holder declined charter";
    bool sale=q.action==OfferUnit;
    if(!sale && j!=terms.issuer-1) return "Wrong issuer";
    if(!paymentParticipant(j)) return sale?"Seller unavailable":"Issuer unavailable";
    if(people[i].pos.distance(people[j].pos)>3) return sale?"Seller too far":"Issuer too far";
    auto& p=people[i];
    if(q.action==DepositUnit) return p.bronze>=Currency::bronzePerUnit?nullptr:"Need free bronze";
    if(!balance(i)) return "No units to spend";
    if(q.action==RedeemUnit) return p.canCarry(Good::Bronze,Currency::bronzePerUnit)?nullptr:"Pack full";
    if(!sale || i==j || lastAgreement==std::numeric_limits<int>::max()) return "Invalid sale";
    if(!people[j].sticks) return "No free stick";
    if(!p.canCarry(Good::Stick,1)) return "Pack full";
    if(openCut(i,j) || openCut(j,i)) return "Resolve late timber";
    return nullptr;
}
bool canRequestUnit(const UnitRequest& q) const {return !unitBlocker(q);}
bool acceptsUnitOffer(int buyer,int seller) const {
    if(!sameCamp(buyer,seller)) return false;
    auto& vendor=people[seller];
    auto& link=vendor.ties[buyer];
    return councilFor(buyer).currency.accepts(vendor.id) && vendor.trust+link.trust+link.thanks-link.anger>=.4;
}
bool settleUnit(UnitRequest q){
    if(!canRequestUnit(q)) return false;
    int i=q.actor,j=q.peer;
    auto& actor=people[i];
    auto& c=councilFor(i).currency;
    auto& rows=councilFor(i).receipts;
    UnitReceipt row{q.sequence+1,time,q.action,i,j};
    if(q.action==DepositUnit){
        actor.takeStock(Good::Bronze,Currency::bronzePerUnit);
        c.reserve+=Currency::bronzePerUnit;
        ++c.issued;
        if(c.wallets.empty()){
            int width=size();
            while(!c.accepts(width)) --width;
            c.wallets.resize(width);
        }
        ++c.wallets[i];
        logEvent(j,Cooperation,"issued one "+c.name+" for deposited bronze",i);
    }else if(q.action==RedeemUnit){
        --c.wallets[i];
        ++c.retired;
        c.reserve-=Currency::bronzePerUnit;
        actor.receiveStock({Good::Bronze,Currency::bronzePerUnit});
        logEvent(i,Cooperation,"retired one "+c.name+" for bronze",j);
    }else{
        const bool sellerWilling=acceptsUnitOffer(i,j);
        row.agreement=promise(j,i,PaidTimber);
        auto& deal=agreements.back();
        deal.finished=time;
        deal.outcome=sellerWilling?1:-1;
        auto& merchant=people[j];
        if(sellerWilling){
            auto timber=merchant.takeStock(Good::Stick,1);
            for(int k=0;k<Unsorted;++k) if(timber.species.count[k]) row.species=Wood(k);
            actor.receiveStock(timber);
            --c.wallets[i];
            ++c.wallets[j];
            ++c.sales;
        }else{
            row.action=DeclinedUnit;
            ++c.declines;
        }
        auto& evidence=merchant.ties[i].evidence;
        if(evidence.size()>=4) evidence.erase(evidence.begin());
        evidence.push_back(deal.id);
        logEvent(j,sellerWilling?Cooperation:Refused,(sellerWilling?"sold one stick for one ":"declined one ")+
            c.name+" #"+std::to_string(deal.id),i);
    }
    if(rows.size()==receiptLimit) rows.erase(rows.begin());
    rows.push_back(row);
    return true;
}

// The same participant can still pay in food. Uncontrolled neighbours ask
// only for a stick they lack. The seller keeps one for their own work,
// so both planners cannot keep reselling the same last stick.
bool tryUnitTrade(int i){
    if(i<0 || i>=size()) return false;
    auto& terms=councilFor(i).currency;
    if(replayBeforePayments || !terms.adopted() || controlled[i] || people[i].sticks || talking() ||
       !paymentParticipant(i) || !terms.accepts(i+1)) return false;
    int issuer=terms.issuer-1;
    auto deposit=unitRequest(DepositUnit,i,issuer);
    if(!balance(i) && (controlled[issuer] || !canRequestUnit(deposit) ||
       deposit.sequence>=std::numeric_limits<int>::max()-1)) return false;
    if(lastAgreement==std::numeric_limits<int>::max()) return false;
    for(int j=0;j<size();++j){
        if(i==j || controlled[j] || people[j].sticks<2 || !nearby(i,j) || !paymentParticipant(j) ||
           openCut(i,j) || openCut(j,i) || !acceptsUnitOffer(i,j) || !people[i].canCarry(Good::Stick,1)) continue;
        if(!balance(i) && !settleUnit(deposit)) return false;
        return settleUnit(unitRequest(OfferUnit,i,j));
    }
    return false;
}
