// The charter records a decision. A pledge never moves metal or creates stock.
struct Currency {
    // Wallets use permanent resident slots. The reserve is outside every pack.
    int issued=0,retired=0,reserve=0,sales=0,declines=0;
    std::vector<int> wallets;
    int exchanges=0;
    int proposedAt=-1,issuer=0,accepted=0;
    std::string name;
    ActorSet supporters,opponents;
    static constexpr int requiredExchanges=2;
    static constexpr int bronzePerUnit=1;
    bool adopted() const {return accepted>=2 && accepts(issuer);}
    bool accepts(int id) const {return supporters.contains(id-1);}
    void settled(){
        if(exchanges<requiredExchanges) ++exchanges;
    }
} currency;

bool currencyReady() const {
    return history.bronze.at>=0 && !history.batches.empty() &&
           currency.exchanges>=Currency::requiredExchanges;
}

bool currencyVoter(int i) const {
    return adult(i) && people[i].consent && !people[i].collapse;
}

// Nominate the willing smith with most collective trust. Proven axe work
// breaks ties, then stable roster order.
int nominateIssuer() const {
    int winner=-1;
    double best=0;
    for(int j=0;j<size();++j){
        if(!currencyVoter(j) || !people[j].smelts) continue;
        double support=0;
        for(int i=0;i<size();++i) if(currencyVoter(i)){
            auto& tie=people[i].ties[j];
            support+=tie.trust+tie.thanks-tie.anger;
        }
        if(winner<0 || support>best || (support==best && j==history.bronze.worker)){
            winner=j;
            best=support;
        }
    }
    return winner;
}

bool proposeCurrency(){
    if(currency.adopted() || !currencyReady()) return false;
    int issuer=nominateIssuer();
    if(issuer<0) return false;
    Currency ballot;
    ballot.exchanges=currency.exchanges;
    ballot.proposedAt=time;
    ballot.issuer=people[issuer].id;
    int oak=0,ember=0;
    for(int i=0;i<size();++i) if(currencyVoter(i)){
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
    currency=ballot;
    return currency.adopted();
}

bool validCurrency() const {
    auto& c=currency;
    if(c.exchanges<0 || c.exchanges>Currency::requiredExchanges) return false;
    if(c.proposedAt==-1)
        return !c.issuer && !c.accepted && c.name.empty() && !c.supporters && !c.opponents;
    if(!currencyReady() || c.proposedAt<history.bronze.at || c.proposedAt>time ||
       c.issuer<=0 || c.issuer>size() || !people[c.issuer-1].smelts ||
       (c.name!="Oak" && c.name!="Ember")) return false;
    int yes=0;
    for(int i=0;i<size();++i){
        if(c.supporters.contains(i) && c.opponents.contains(i)) return false;
        if(c.supporters.contains(i)) ++yes;
        if((c.supporters.contains(i) || c.opponents.contains(i)) &&
           static_cast<long long>(c.proposedAt)-people[i].bornAt<18*yearSeconds) return false;
    }
    return c.accepted==yes && (c.accepts(c.issuer) || c.opponents.contains(c.issuer-1));
}
