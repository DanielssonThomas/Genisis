// A camp signs through a named resident. Confirmation belongs to each listener.
// A signature covers that resident alone, never a future officer or recruit.
struct CampParty {
    int delegate=-1,camp=-1;
};
struct Treaty {
    CampParty host,guest;
    int signedAt=0,until=0;
    int mining=0;
    int delivered=0;
};
std::vector<Treaty> treaties;
bool historicalTreaties=false;
bool authorizedParty(int actor,int other,bool stock) const {
    auto* row=account(actor,other);
    return row && row->source<0 && row->verified() && (row->claim==campOf(other) || row->corrected) &&
        civicPower(actor,Charter::Work) && (!stock || civicPower(actor,Charter::Stock));
}
static bool treatyAction(const std::string& action){
    return action=="offer-crossing" || action=="offer-silver";
}
bool validPassage(const Treaty& t) const {
    int host=t.host.delegate,guest=t.guest.delegate;
    auto it=titles.find(host);
    return it!=titles.end() && std::any_of(it->second.grants.begin(),it->second.grants.end(),[&](const auto& g){
        return g.issuer==host && g.recipient==guest && g.until==t.until && (g.rights&Pass);
    });
}
const Treaty* crossing(int guest) const {
    for(auto& t:treaties)
        if(t.guest.delegate==guest && time<t.until && campOf(guest)==t.guest.camp &&
           campOf(t.host.delegate)==t.host.camp && validPassage(t) && permits(t.host.delegate,guest,Pass)) return &t;
    return nullptr;
}
bool treatyOffer(int host,int guest,bool mining) const {
    if(historicalTreaties || !localContacts() || host==guest || !adult(host) || !adult(guest) ||
       sameCamp(host,guest) || !canDiscussUse(host,guest) ||
       !authorizedParty(host,guest,mining) || !authorizedParty(guest,host,mining) ||
       people[host].work!=180 || !holdsTitle(host,host) || !willingTitle(host) ||
       !atSilver(host) || !atSilver(guest) || claimCell(people[host].site)!=claimCell(silverSite()) ||
       time>std::numeric_limits<int>::max()-Charter::term) return false;
    auto* prior=crossing(guest);
    if(!mining) return !prior && !permits(host,guest,Pass) &&
        std::none_of(treaties.begin(),treaties.end(),[&](auto& t){return t.guest.delegate==guest && time<t.until;});
    return prior && prior->host.delegate==host && !prior->mining && !prior->delivered && silverLeft>=2 &&
        !permits(host,guest,Extract) && (people[guest].tool || people[guest].bronzeAxes) && people[guest].canCarry(Good::Silver,1) &&
        people[host].canCarry(Good::Silver,1);
}
bool willingTitle(int host) const {
    auto title=titles.find(host);
    return title==titles.end() || willingHolders(title->second);
}
bool acceptsTerms(int actor,int partner) const {
    auto& p=people[actor];
    return p.consent && p.trust+p.ties[partner].trust>=.45 && account(actor,partner)->standing>=0;
}
// Pending shares use the shared agreement ledger. Cancellation releases the
// promise without marking a betrayal or silently switching to unlicensed work.
void rememberShift(const Treaty& row){
    int host=row.host.delegate,guest=row.guest.delegate;
    for(auto [i,j]:{std::pair{host,guest},std::pair{guest,host}}){
        auto& evidence=people[i].ties[j].evidence;
        if(evidence.size()>=4) evidence.erase(evidence.begin());
        evidence.push_back(row.mining);
        people[i].remember("Silver shift #"+std::to_string(row.mining)+" / one each at the mine");
    }
}
void settleShift(Treaty& row,bool paid){
    auto* a=fact(row.mining);
    a->finished=time;
    a->outcome=paid?1:-1;
    if(paid) ++row.delivered;
    row.mining=0;
}
void reviewShifts(){
    for(auto& row:treaties){
        if(!row.mining) continue;
        int host=row.host.delegate,guest=row.guest.delegate;
        if(silverLeft>=2 && time<row.until && validPassage(row) && holdsTitle(host,host) && willingTitle(host) &&
           member(host) && member(guest) && people[guest].consent && people[host].consent &&
           authorizedParty(host,guest,true) && authorizedParty(guest,host,true)) continue;
        if(people[guest].job.type==MineSilver && people[guest].job.skill) cancelJob(guest);
        settleShift(row,false);
        signalDecision(guest);
        signalDecision(host);
    }
}
bool signTreaty(int host,int guest,bool mining,bool offerAccepted){
    if(!treatyOffer(host,guest,mining) || (!offerAccepted && !acceptsTerms(guest,host))) return false;
    if(mining){
        for(auto& row:treaties) if(row.guest.delegate==guest && row.host.delegate==host && time<row.until){
            row.mining=promise(guest,host,SilverShift);
            rememberShift(row);
            break;
        }
    }else{
        int until=time+Charter::term;
        if(!grantSite(host,host,{guest},Pass,until)) return false;
        reviewShifts();
        std::erase_if(treaties,[&](auto& old){return old.until<=time;});
        treaties.push_back({{host,campOf(host)},{guest,campOf(guest)},time,until});
    }
    logEvent(host,Promises,mining?"Silver shift / one ore each":"Passage only / no extraction",guest);
    signalDecision(guest);
    return true;
}
int silverShiftsPaid(int actor) const {
    int paidShifts=0;
    for(auto& row:treaties)
        if(row.host.delegate==actor || row.guest.delegate==actor) paidShifts+=row.delivered;
    return paidShifts;
}
std::string treatyText(int actor) const {
    std::string result;
    for(auto& row:treaties){
        int host=row.host.delegate,guest=row.guest.delegate;
        if(actor!=host && actor!=guest) continue;
        result+="Passage with "+knownAs(actor,host==actor?guest:host)+" until "+std::to_string(row.until);
        if(time>=row.until) result+=" / expired";
        else if(!validPassage(row)) result+=" / withdrawn";
        else result+=row.mining?" / Silver shift: one ore each at the vein":" / passage only";
        if(row.delivered) result+=" / paid 1 each";
        result+=". ";
    }
    return result;
}
bool tryOfflineTreaty(int i){
    if(historicalTreaties || controlled[i] || !localContacts() || silverLeft<2 || talking() || scheduled(i) ||
       awaitingAnswer(i) || inbox[i].sender>=0 || !available(i) || urgent(people[i])) return false;
    if(auto* terms=crossing(i);terms && terms->mining && canMineSilver(i) && canSplitSilver(i,*terms))
        return startSilver(i);
    // Wait for one reply window. Passage alone never commits a visitor to work.
    if(auto* terms=crossing(i);terms && !terms->mining && !terms->delivered &&
       civicPower(i,Charter::Stock) && civicPower(terms->host.delegate,Charter::Stock) &&
       time-terms->signedAt<offerWindow && atSilver(i) && nearby(i,terms->host.delegate) &&
       !controlled[terms->host.delegate] && acceptsTerms(i,terms->host.delegate)){
        people[i].reason="Hear the mine terms";
        people[i].job={79,-1,0,4};
        return true;
    }
    if(!holdsTitle(i,i) || !atSilver(i)) return false;
    for(auto& row:treaties) if(row.host.delegate==i && row.mining && row.until>time &&
        !controlled[row.guest.delegate] &&
        (people[row.guest.delegate].job.type==MineSilver ||
         (available(row.guest.delegate) && canMineSilver(row.guest.delegate) &&
          time-fact(row.mining)->started<offerWindow)) && canSplitSilver(row.guest.delegate,row)){
        people[i].reason="Wait at the vein for the agreed split";
        people[i].job={79,-1,0,4};
        return true;
    }
    for(int j=0;j<size();++j){
        if(controlled[j] || !nearby(i,j) || awaitingAnswer(j) || inbox[j].sender>=0 || scheduled(j)) continue;
        bool mining=permits(i,j,Pass);
        if(mining && (people[i].pos.distance(silverSite())>SilverReach || people[j].pos.distance(silverSite())>SilverReach)) continue;
        if(!treatyOffer(i,j,mining) || !acceptsTerms(i,j) || !signTreaty(i,j,mining,false)) continue;
        people[i].reason=mining?"offer-silver":"offer-crossing";
        people[i].job={79,-1,0,4};
        return true;
    }
    return false;
}
