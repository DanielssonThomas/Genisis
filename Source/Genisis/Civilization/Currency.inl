bool currencyReady(int camp=0) const {
    if(bronzeWork(camp).at<0 || council(camp).currency.exchanges<Currency::requiredExchanges) return false;
    for(auto& batch:history.batches) if(campOf(batch.worker)==camp) return true;
    return false;
}

bool currencyVoter(int i,int camp=0) const {
    return campOf(i)==camp && adult(i) && people[i].consent && !people[i].collapse;
}

// Nominate the willing smith with most collective trust. Proven axe work
// breaks ties, then stable roster order.
int nominateIssuer(int camp=0) const {
    int winner=-1;
    double best=0;
    for(int j=0;j<size();++j){
        if(!currencyVoter(j,camp) || !people[j].smelts) continue;
        double support=0;
        for(int i=0;i<size();++i) if(currencyVoter(i,camp)){
            auto& tie=people[i].ties[j];
            support+=tie.trust+tie.thanks-tie.anger;
        }
        if(winner<0 || support>best || (support==best && j==bronzeWork(camp).worker)){
            winner=j;
            best=support;
        }
    }
    return winner;
}

bool proposeCurrency(int camp=0){
    auto& terms=council(camp).currency;
    if(terms.adopted() || !currencyReady(camp)) return false;
    int issuer=nominateIssuer(camp);
    if(issuer<0) return false;
    Currency ballot;
    ballot.exchanges=terms.exchanges;
    ballot.proposedAt=time;
    ballot.issuer=people[issuer].id;
    int oak=0,ember=0;
    for(int i=0;i<size();++i) if(currencyVoter(i,camp)){
        auto& p=people[i];
        auto& tie=p.ties[issuer];
        if(p.trust+tie.trust+tie.thanks-tie.anger<.4){
            ballot.opponents.add(i);
            continue;
        }
        ballot.supporters.add(i);
        ++ballot.accepted;
        if(p.giving>=.5) ++oak;
        else ++ember;
    }
    ballot.name=oak>=ember?"Oak":"Ember";
    terms=ballot;
    return terms.adopted();
}

bool validCurrency(int camp=0) const {
    auto& c=council(camp).currency;
    if(c.exchanges<0 || c.exchanges>Currency::requiredExchanges) return false;
    if(c.proposedAt==-1)
        return !c.issuer && !c.accepted && c.name.empty() && !c.supporters && !c.opponents;
    if(!currencyReady(camp) || c.proposedAt<bronzeWork(camp).at || c.proposedAt>time ||
       c.issuer<=0 || c.issuer>size() || !people[c.issuer-1].smelts ||
       (c.name!="Oak" && c.name!="Ember")) return false;
    int yes=0;
    for(int i=0;i<size();++i){
        if(c.supporters.contains(i) && c.opponents.contains(i)) return false;
        if(c.supporters.contains(i)) ++yes;
        if((c.supporters.contains(i) || c.opponents.contains(i)) &&
           (campOf(i)!=camp || static_cast<long long>(c.proposedAt)-people[i].bornAt<18*yearSeconds)) return false;
    }
    return c.accepted==yes && (c.accepts(c.issuer) || c.opponents.contains(c.issuer-1));
}
