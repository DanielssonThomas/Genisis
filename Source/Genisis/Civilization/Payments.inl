// A request quotes the current sequence. Settlement always checks the live
// packs and relationships again. Only the result becomes a durable receipt.
enum UnitAction : int { DepositUnit, RedeemUnit, OfferUnit, DeclinedUnit };
struct UnitRequest {
    UnitAction action;
    int actor,peer,sequence,quotedAt;
};
struct UnitReceipt {
    int sequence=0,at=0;
    UnitAction action=DepositUnit;
    int actor=0,peer=0,agreement=0;
    Wood species=Unsorted;
};
static constexpr int receiptLimit=128;
std::vector<UnitReceipt> receipts;
bool replayBeforePayments=false;
int sequenceNumber() const {
    return currency.issued+currency.retired+currency.sales+currency.declines;
}
int balance(int i) const {
    return i>=0 && i<int(currency.wallets.size())?currency.wallets[i]:0;
}
UnitRequest unitRequest(UnitAction action,int i,int j) const {
    return {action,i,j,sequenceNumber(),time};
}
void archivePayments(Record& r){
    auto& c=currency;
    r(c.issued,c.retired,c.reserve,c.sales,c.declines);
    r.list(c.wallets,[&](int& n){r(n);},unsigned(size()));
    r.list(receipts,[&](UnitReceipt& a){
        r(a.sequence,a.at,a.action,a.actor,a.peer,a.agreement,a.species);
    },receiptLimit);
}

// Check a bounded suffix backwards from the saved balances. Older receipts
// may have rotated out, but the opening stock still has to balance.
bool validPayments() {
    auto& c=currency;
    if(c.issued<0 || c.retired<0 || c.retired>c.issued || c.sales<0 || c.declines<0 ||
       c.reserve!=c.issued-c.retired || c.reserve>10*oreLots ||
       1LL*c.issued+c.retired+c.sales+c.declines>std::numeric_limits<int>::max()) return false;
    int serial=sequenceNumber();
    if(int(receipts.size())!=std::min(receiptLimit,serial) ||
       (serial && (!c.adopted() || !c.issued || !c.accepts(c.issuer))) ||
       (!serial && !c.wallets.empty())) return false;
    auto validParty=[&](int i){
        return i>=0 && i<size() && c.accepts(i+1);
    };
    auto adultAtPayment=[&](int i,int at){
        return i>=0 && i<size() && 1LL*at-people[i].bornAt>=18*yearSeconds &&
            (!people[i].deathCause || people[i].diedAt>=at);
    };
    // Births append residents. Only the original voters can hold units.
    if(serial && (int(c.wallets.size())<c.issuer || !c.accepts(int(c.wallets.size())))) return false;
    for(int i=int(c.wallets.size());serial && i<size();++i) if(validParty(i)) return false;
    int total=0;
    auto units=c.wallets;
    for(int i=0;i<int(units.size());++i){
        if(units[i]<0 || units[i]>c.reserve-total || (units[i] && !validParty(i))) return false;
        total+=units[i];
    }
    if(total!=c.reserve) return false;
    units.resize(size());
    int issued=c.issued,retired=c.retired,sales=c.sales,declines=c.declines;
    int until=time;
    if(lastAgreement<0) return false;
    int olderThan=0;
    auto factIt=agreements.rbegin();
    for(auto it=receipts.rbegin();it!=receipts.rend();++it){
        auto& a=*it;
        if(a.sequence!=serial-- || a.at<c.proposedAt || a.at>until ||
           !validParty(a.actor) || !adultAtPayment(a.peer,a.at) || !adultAtPayment(a.actor,a.at) ||
           (a.action!=DeclinedUnit && !validParty(a.peer)) || a.action<DepositUnit || a.action>DeclinedUnit ||
           a.species<Oak || a.species>Unsorted || (a.action!=OfferUnit && a.species!=Unsorted)) return false;
        until=a.at;
        if(a.action==DepositUnit || a.action==RedeemUnit){
            if(a.peer!=c.issuer-1 || a.agreement) return false;
            if(a.action==DepositUnit){
                if(--issued<0 || --units[a.actor]<0) return false;
            }else if(--retired<0 || ++units[a.actor]>oreLots*10) return false;
        }else{
            if(a.actor==a.peer || (!units[a.peer] && a.action==OfferUnit) ||
               a.agreement<=0 || a.agreement>lastAgreement || (olderThan && a.agreement>=olderThan)) return false;
            olderThan=a.agreement;
            while(factIt!=agreements.rend() && factIt->kind!=PaidTimber) ++factIt;
            bool paid=a.action==OfferUnit;
            if(factIt!=agreements.rend() && factIt->id>=a.agreement){
                if(factIt->id!=a.agreement || factIt->from!=a.peer || factIt->to!=a.actor ||
                   factIt->started!=a.at || factIt->finished!=a.at || factIt->outcome!=(paid?1:-1)) return false;
                ++factIt;
            }else if(a.agreement>lastAgreement-128 || fact(a.agreement)) return false;
            if(paid){
                if(--sales<0) return false;
                --units[a.peer];
                ++units[a.actor];
            }else if(--declines<0 || !units[a.actor]) return false;
        }
        if(issued<retired || issued-retired>10*oreLots || (!issued && serial)) return false;
    }
    for(;factIt!=agreements.rend();++factIt) if(factIt->kind==PaidTimber &&
        (!serial || (olderThan && factIt->id>=olderThan) || factIt->started<currency.proposedAt || factIt->finished!=factIt->started ||
         factIt->started>until || factIt->from==factIt->to || !validParty(factIt->to) ||
         !adultAtPayment(factIt->from,factIt->started) || (factIt->outcome==1 && !validParty(factIt->from)) || (factIt->outcome!=1 && factIt->outcome!=-1))) return false;
    return true;
}
