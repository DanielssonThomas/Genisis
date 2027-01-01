private:
// The elected council uses its own enrolled seats. Routine business in
// the assembly stays with all local adults. A single office signs alone.
bool voteSurvey(int i,int limit){
    auto& board=councilFor(i);
    auto& law=board.charter;
    Survey tally;
    tally.installed=board.trailSurvey.installed;
    tally.markers=board.trailSurvey.markers;
    tally.limit=limit;
    for(int j=0;j<size();++j){
        if(!adult(j) || !sameCamp(i,j) || (law.form!=Charter::Assembly && !law.seated(j))) continue;
        ++tally.voters;
        if(!civicPower(j,Charter::Work)) continue;
        if(civicSupport(j,i,Charter::Work,0)){
            tally.workVotes.add(j);
            ++tally.yes;
        }
        if(civicPower(j,Charter::Stock) && civicSupport(j,i,Charter::Stock,0)){
            tally.stockVotes.add(j);
            ++tally.stockYes;
        }
    }
    const bool all=law.form==Charter::Council && law.unanimous;
    const bool passed=tally.passed(all,tally.yes);
    if(passed){
        tally.until=time+Survey::duration;
        if(tally.passed(all,tally.stockYes)) tally.allowance=1;
    }
    board.trailSurvey=tally;
    logEvent(i,Strategy,std::string(passed?"Survey approved / ":"Survey declined / ")+
        std::to_string(tally.yes)+" of "+std::to_string(tally.voters)+
        " / workers "+std::to_string(limit)+" / markers "+std::to_string(tally.allowance));
    return passed;
}

// Keep the original denominator. A replacement needs a fresh decision
// and cannot contribute a predecessor's signature to a live appropriation.
bool mandate(int c,const WorkBallot& book,const ActorSet& voters,int power,bool includePause) const {
    auto& board=council(c);
    auto& law=board.charter;
    int supporting=0;
    for(int j=0;j<size();++j){
        if(!voters.contains(j) || !adult(j) || (law.form!=Charter::Assembly && !law.seated(j))) continue;
        if(!includePause || civicPower(j,power)) ++supporting;
    }
    return book.passed(law.form==Charter::Council && law.unanimous,supporting);
}

bool surveyMandate(int c,int power,bool includePause=true) const {
    auto& book=council(c).trailSurvey;
    return mandate(c,book,power==Charter::Work?book.workVotes:book.stockVotes,power,includePause);
}

// A pledge is the contributor's own decision. Never appropriate an ordinary
// offer, a priced exchange, an inbox gift or a project's construction stores.
public:
int markerPlanner(int donor,unsigned selection) const {
    if(!adult(donor)) return -1;
    auto& p=people[donor];
    if(p.offer.marker && !p.offer.permitted.empty()) return p.offer.permitted.front()-1;
    std::vector<int> candidates;
    for(int j=0;j<size();++j)
        if(j!=donor && sameCamp(donor,j) && civicPower(j,Charter::Stock)) candidates.push_back(j);
    return candidates.empty()?-1:candidates[selection%candidates.size()];
}
bool pledgeMarker(int donor,int planner){
    if(!fireside || !adult(donor) || !adult(planner) || donor==planner || !sameCamp(donor,planner) ||
       talking() || tactical()) return false;
    auto& p=people[donor];
    if(p.offer.marker) return p.offer.permits(planner+1) && revokeStock(p.id);
    if(!civicPower(planner,Charter::Stock) || !people[planner].consent || !p.consent || p.giving<.5 ||
       p.sticks<2 || !offerStock(p.id,{people[planner].id},Good::Stick,1)) return false;
    p.offer.marker=true;
    logEvent(donor,Cooperation,"Offered a trail marker",planner);
    return true;
}
private:
void holdMarker(int planner){
    auto& board=councilFor(planner);
    auto& account=board.trailSurvey;
    if(!account.allowance || !civicPower(planner,Charter::Stock) || !surveyMandate(campOf(planner),Charter::Stock)) return;
    for(auto& owner:people){
        auto& offer=owner.offer;
        if(offer.marker && offer.deadline>=account.until && offer.permits(people[planner].id) &&
           reserveStock(people[planner].id,owner.id)){
            return;
        }
    }
}
void refundMarker(int owner){
    int i=workerIndex(owner);
    if(i<0) return;
    auto& account=councilFor(i).trailSurvey;
    if(account.reserved!=owner) return;
    account.reserved=0;
    if(people[i].offer.marker && people[i].offer.claimant) revokeStock(owner);
}
void closeSurvey(int c){
    auto& board=council(c);
    auto& plan=board.groupPlan;
    if(!plan.civic) return;
    refundMarker(board.trailSurvey.reserved);
    for(auto& a:plan.members){
        int i=workerIndex(a.actor);
        if(i>=0 && a.running && people[i].task==Walk && destination[i].distance(a.target)<.001) release(i);
    }
    plan={};
}
void useMarker(int planner){
    auto& board=councilFor(planner);
    auto& account=board.trailSurvey;
    if(!account.reserved || !std::any_of(board.groupPlan.members.begin(),board.groupPlan.members.end(),
        [&](auto& a){return a.running && a.start<=time && workerIndex(a.actor)>=0 &&
            continuing(a.actor-1,a);})) return;
    int owner=account.reserved;
    int j=workerIndex(owner);
    if(j<0 || !board.groupPlan.civic || account.used>=account.allowance || time>=account.until ||
       !civicPower(planner,Charter::Stock) || !surveyMandate(campOf(planner),Charter::Stock) ||
       account.installed==std::numeric_limits<int>::max()) return;
    auto& offer=people[j].offer;
    if(!offer.marker || offer.goods.kind!=Good::Stick || offer.goods.units!=1 ||
       !canCollectStock(people[planner].id,owner)) return;
    // A held marker has one destination. Commit the batch directly to the
    // survey, without making it available for unrelated work in any pack.
    account.markers.merge(offer.goods.species);
    ++account.used;
    ++account.installed;
    account.reserved=0;
    offer={};
    logEvent(planner,Cooperation,"Survey / one trail marker installed",j);
}
public:
void expireGrants(int c){
    auto& law=council(c).charter;
    if(law.work && time>=law.workUntil){
        law.work=false;
        law.workUntil=0;
        if(law.dispute==Charter::Work) law.dispute=0;
    }
    if(law.stock && time>=law.stockUntil){
        law.stock=false;
        law.stockUntil=0;
        if(law.dispute==Charter::Stock) law.dispute=0;
    }
    refreshSurvey(c);
}
void refreshSurvey(int c){
    auto& board=council(c);
    auto& limit=board.gameLimit;
    if(limit.until && (time>=limit.until || !board.charter.work ||
       !mandate(c,limit,limit.workVotes,Charter::Work,false))) limit.until=0;
    auto& plan=board.groupPlan;
    if(!plan.civic) return;
    int chair=workerIndex(plan.planner);
    auto& law=board.charter;
    if(chair<0 || time>=board.trailSurvey.until || !law.work || time>=law.workUntil ||
       !surveyMandate(c,Charter::Work,false) ||
       (law.form!=Charter::Assembly && !law.seated(chair))){
        closeSurvey(c);
        return;
    }
    if(!law.stock || time>=law.stockUntil || !surveyMandate(c,Charter::Stock,false))
        refundMarker(board.trailSurvey.reserved);
    bool frozen=!civicPower(chair,Charter::Work) || !surveyMandate(c,Charter::Work);
    std::erase_if(plan.members,[&](Assignment& a){
        int i=workerIndex(a.actor);
        bool withdrawn=i<0 || !people[i].consent;
        if(!withdrawn && !frozen) return false;
        if(i>=0 && a.running && people[i].task==Walk && destination[i].distance(a.target)<.001){
            release(i);
            a.running=false;
            a.paused=true;
        }
        return withdrawn;
    });
    if(plan.members.empty()) closeSurvey(c);
}

// A single request builds the normal group plan. Workers can refuse or
// counter before the invitation is stored and again when the task starts.
bool approveSurvey(int i,int limit){
    if(!civicPower(i,Charter::Work) || !people[i].consent || limit<2 || limit>Survey::crewLimit ||
       time>std::numeric_limits<int>::max()-Survey::duration || talking() || tactical()) return false;
    auto& board=councilFor(i);
    if(!fireside || !board.groupPlan.members.empty() || !maySwitch(i) || !partyReady(i)) return false;
    auto crew=nearbyCrew(i,limit);
    if(crew.empty()) return false;
    if(!voteSurvey(i,limit)) return true;
    Choice route{"party-scout",(time/60)%8};
    auto proposal=partyProposal(i,route,crew);
    proposal.civic=true;
    for(auto& a:proposal.members) a.start+=Survey::preparation;
    if(proposal.members.empty() || !reviewParty(i,std::move(proposal)) || board.groupPlan.members.empty()){
        board.trailSurvey.until=0;
        logEvent(i,Refused,"Survey / no volunteers or accessible routes");
        return true;
    }
    holdMarker(i);
    logEvent(i,Strategy,"Survey / "+std::to_string(board.groupPlan.members.size())+" volunteers / "+
        std::to_string(board.trailSurvey.reserved?1:0)+" held markers");
    return true;
}
bool validSurvey(int c) const {
    auto& board=council(c);
    auto& book=board.trailSurvey;
    auto& plan=board.groupPlan;
    auto& law=board.charter;
    int votes=0,releases=0;
    for(int j=0;j<size();++j){
        if((book.workVotes.contains(j) || book.stockVotes.contains(j)) && campOf(j)!=c) return false;
        votes+=book.workVotes.contains(j);
        releases+=book.stockVotes.contains(j);
    }
    if(votes!=book.yes || releases!=book.stockYes || book.installed<book.used ||
       book.yes<0 || book.yes>book.voters || book.stockYes<0 || book.stockYes>book.voters ||
       book.voters<0 || book.voters>campSize(c) || book.limit<0 || book.limit>Survey::crewLimit ||
       book.used<0 || book.used>book.allowance || book.allowance<0 || book.allowance>1 ||
       book.until<0 || (book.until>time && book.until-time>Survey::duration) || !book.markers.valid(book.installed)) return false;
    if(!book.voters) return !book.installed && !book.limit && !book.allowance && !book.reserved && !book.until && !plan.civic;
    const bool all=law.form==Charter::Council && law.unanimous;
    if(!law.form || book.limit<2 || (law.form==Charter::Council && book.voters>3) ||
       (law.form>=Charter::Nominee && book.voters!=1) ||
       book.allowance!=int(book.passed(all,book.yes) && book.passed(all,book.stockYes))) return false;
    if(!plan.civic) return !book.reserved;
    int planner=workerIndex(plan.planner);
    if(planner<0 || campOf(planner)!=c || !surveyMandate(c,Charter::Work,false) || (!law.work || (law.form!=Charter::Assembly && !law.seated(planner))) ||
       !book.passed(all,book.yes) || time>=book.until || plan.goal!=4 ||
       plan.members.empty() || plan.members.size()>unsigned(book.limit)) return false;
    for(auto& a:plan.members) if(a.kind!=4 || a.start>=book.until) return false;
    if(book.reserved){
        int donor=workerIndex(book.reserved);
        if(donor<0 || campOf(donor)!=c || !surveyMandate(c,Charter::Stock,false) || !book.allowance || book.used || !law.stock) return false;
        auto& offer=people[donor].offer;
        if(!offer.marker || offer.claimant!=plan.planner || offer.deadline<book.until) return false;
    }
    return true;
}
