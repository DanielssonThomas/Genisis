// Slots identify history forever. A person ID is one-based and a slot is
// zero-based. Neither depends on the number of people still participating.
bool member(int i) const {
    return i>=0 && i<size() && !people[i].departed;
}
int population() const {
    return int(std::count_if(people.begin(),people.end(),[](auto& p){return !p.departed;}));
}
bool publicRoster() const {
    return size()<=PublicPopulation && std::none_of(people.begin(),people.end(),[](auto& p){
        return p.departed && !p.deathCause;
    });
}
void resizeRoster(int count){
    people.resize(count);
    if(!homeCamp.empty()) homeCamp.resize(count);
    for(auto& p:people) p.ties.resize(count);
    inbox.resize(count);
    recipients.resize(count);
    controlled.resize(count);
    waiting.resize(count);
    fallback.resize(count);
    sourceLabel.resize(count);
    publicReason.resize(count);
    personalProfile.resize(count);
    workPlan.resize(count);
    ballots.resize(count);
    trips.resize(count);
    stimulusUntil.resize(count);
    warned.resize(count);
    cooldown.resize(count);
    intentUntil.resize(count);
    destination.resize(count);
    facing.resize(count);
    tickStart.resize(count);
    crowds.resize(count);
    reflections.resize(count);
    usage.bySettler.resize(count);
    wound.resize(count);
    herd.resize(count);
}

// Ballots encode the type as a multiple of the slot count. Preserve both
// the historical target and the type when the radix grows.
void widenBallots(){
    int width=size();
    auto widen=[width](int& vote){if(vote) vote+=(vote-1)/width;};
    for(auto& vote:ballots) widen(vote);
    for(auto& line:transcript) widen(line.ballot);
}

// Simulation fixtures use these transitions at tick boundaries. No new
// world settings, game events or provider actions create a resident.
int join(){return appendResident(true);}
int appendResident(bool surveyNow){
    int i=size();
    if(!admissionOpen(RosterReadLimit) || talking() || tactical()) return -1;
    widenBallots();
    resizeRoster(i+1);
    auto& p=people[i];
    p.randomize(seed,i,equal);
    p.historicalMeals=i>0 && people[0].historicalMeals;
    p.intake.firstDay=time/720+(time%720!=0);
    // Keep the historical sex bit and mix slot. Reserve a new voice key
    // even if a migrated or re-rolled resident already used this mix.
    while(std::any_of(people.begin(),people.begin()+i,[&](auto& q){return q.voiceId==p.voiceId;}))
        p.voiceId+=64;
    uniqueNames(i);
    p.pos={};
    p.site=survey(i,true).location;
    p.social=p.giving*.47+(std::mt19937(seed+p.id*1109u)()%1000)*.00053;
    p.taste=p.social*.1;
    p.styleRoof=p.style%3;
    p.styleTrim=i%3;
    p.styleWall=p.style/3;
    p.styleFloor=i%2;
    tickStart[i]=p.pos;
    founder(p,time);
    if(surveyNow) observe(p);
    return i;
}

bool leave(int i){
    if(!member(i) || population()==1 || talking() || tactical()) return false;
    retireResident(i);
    return true;
}
void retireResident(int i){
    std::erase_if(incidents,[&](auto& row){
        std::erase(row.informed,i);
        return row.actor==i || row.challenger==i || row.informed.empty();
    });
    auto& p=people[i];
    if(trips[i].guide==i) endTrip(i,false);
    else trips[i]={};
    cancelJob(i);
    if(p.partner>=0 && p.guest!=p.partner) release(p.partner);
    else release(i);
    // Releasing work resets the task, but a collapsed resident is still recovering.
    if(p.collapse>0) p.task=Rest;
    if(p.bed>=0) leaveBed(i);
    if(p.guest>=0) leaveBed(p.guest);
    if(p.project.extension.guest>=0) leaveBed(p.project.extension.guest);
    closePromise(i,-2);
    for(int j=0;j<size();++j){
        if(inbox[j].sender==i || j==i) inbox[j]={};
        if(people[j].proposal==i || j==i) people[j].proposal=-1;
        if(people[j].host==i) people[j].host=-1;
    }
    int successor=-1;
    if(herd[i] && !historicalKeepers && !historicalWildlife){
        if(auto* home=household(i)){
            int peer=home->from==i?home->to:home->from;
            if(adult(peer) && people[peer].consent) successor=peer;
        }
    }
    for(auto& b:beasts) if(b.keeper==i){
        transferAnimal(b,successor);
        if(successor>=0) note(successor,"Took over care of "+std::string(b.species())+" #"+std::to_string(b.id));
    }
    herd[i]=0;
    for(int& vote:ballots) if(vote && (vote-1)%size()==i) vote=0;
    auto& board=councilFor(i);
    if(board.groupPlan.civic && board.groupPlan.planner==p.id) closeSurvey(campOf(i));
    if(board.leader==i){
        board.leader=-1;
        board.government.clear();
        if(!board.groupPlan.civic) board.groupPlan={};
    }
    if(!board.groupPlan.members.empty()){
        std::erase_if(board.groupPlan.members,[&](auto& a){return a.actor==p.id;});
        if(board.groupPlan.members.empty()){
            if(board.groupPlan.civic) closeSurvey(campOf(i));
            else board.groupPlan={};
        }
    }
    controlled[i]=waiting[i]=fallback[i]=false;
    visitors.remove(i);
    approaching.remove(i);
    noticed.remove(i);
    finishedSpeaking.remove(i);
    accepted.remove(i);
    workPlan[i]=ballots[i]=0;
    p.job={};
    if(p.cookingOutside()) p.discardCampInput();
    p.cooking=Inventory::FoodGroup::Unknown;
    p.cookingMethod=Preparation::Unknown;
    p.simmering=false;
    p.cookingStale=false;
    withdrawPermission(p.id);
    leaveOffice(i);
    std::erase_if(passages,[i](const Passage& d){return d.owner==i || d.actor==i;});
    p.departed=true;
    refreshSurvey(campOf(i));
    if(p.deathCause){
        for(auto& home:agreements){
            if(home.kind==TimberDispute && !home.outcome && (home.from==i || home.to==i)){
                home.outcome=-2;
                home.finished=time;
            }
        }
        for(auto& q:people) if(q.helped==i && q.task==Rest && !q.collapse) q.task=Think;
    }
    if(p.gestation.at>=0 || reservations()) reviewFamilies();
    for(auto& child:people) if(child.carer==p.id) child.carer=0;
    rebuildRecipients();
}
