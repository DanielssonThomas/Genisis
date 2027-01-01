// The pocket shares the remote tropical copper survey on regional maps. Compact
// maps use the west seam. Silver never occupies a copper or tin job index.
static constexpr int SilverReserve=12,MineSilver=91;
static constexpr double SilverReach=1.5;
int silverLeft=SilverReserve;
int silverSeam() const {return regionalYields?2:1;}
Point silverSite() const {return deposits[silverSeam()].pos;}
bool atSilver(int i) const {
    return people[i].knowsSeam(silverSeam()) && people[i].pos.distance(silverSite())<=3 &&
        sees(people[i],silverSite()) && !flooded(silverSite());
}
bool canMineSilver(int i) const {
    const auto& p=people[i];
    return !historicalTreaties && metalWorker(i) && p.knowsSeam(silverSeam()) && silverLeft>0 &&
        (p.tool || p.bronzeAxes) && p.canCarry(Good::Silver,1) && reachable(silverSite()) && !flooded(silverSite());
}
bool canSplitSilver(int guest,const Treaty& t) const {
    int host=t.host.delegate;
    if(guest!=t.guest.delegate || !people[guest].consent || !sees(people[host],silverSite())) return false;
    return silverLeft>=2 && t.mining && time<t.until && validPassage(t) &&
        authorizedParty(host,guest,true) && authorizedParty(guest,host,true) &&
        people[host].consent && willingTitle(host) && holdsTitle(host,host) && people[host].work==180 &&
        adult(host) && !people[host].collapse && people[host].task!=Sleep &&
        people[host].pos.distance(silverSite())<=SilverReach && people[host].pos.distance(people[guest].pos)<=3 &&
        claimCell(people[host].site)==claimCell(silverSite()) && people[host].canCarry(Good::Silver,1);
}
bool startSilver(int i){
    if(!available(i) || !canMineSilver(i)) return false;
    auto& p=people[i];
    auto* terms=crossing(i);
    if(terms && terms->mining && !canSplitSilver(i,*terms)) return false;
    p.job={MineSilver,-1,terms && terms->mining?terms->host.delegate+1:0,metalSeconds(MineTin)};
    p.reason="Mine silver at the surveyed seam";
    return true;
}
bool advanceSilver(int i){
    auto& p=people[i];
    auto* terms=crossing(i);
    if(!canMineSilver(i) || (p.job.skill &&
       (!terms || !canSplitSilver(i,*terms) || terms->host.delegate+1!=p.job.skill))){
        cancelJob(i);
        return true;
    }
    if(p.pos.distance(silverSite())>SilverReach){
        navigate(p,silverSite(),1.1);
        return true;
    }
    if(--p.job.remaining) return true;
    if(p.job.skill){
        // No callback, save or event can observe a partially paid shift.
        int host=terms->host.delegate;
        silverLeft-=2;
        people[host].receiveStock({Good::Silver,1});
        p.receiveStock({Good::Silver,1});
        for(auto& row:treaties) if(&row==terms){
            settleShift(row,true);
        }
        recordExtraction(i,silverSite(),host);
        logEvent(i,Promises,"Silver delivered / 1 for the holder, 1 for the miner",host);
        interact(host,i,Kept);
    }else{
        --silverLeft;
        p.receiveStock({Good::Silver,1});
        recordExtraction(i,silverSite());
        note(i,"Mined one silver / no agreed split");
    }
    p.job={};
    return true;
}
