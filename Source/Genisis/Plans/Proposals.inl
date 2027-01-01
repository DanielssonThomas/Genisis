// Historical replay is a transport policy. The guard lives only during playback.
bool replayBeforePlans=false;

// On the first tick the meeting assignments already exist. Only invite
// volunteers who chose timber AND have already set out to search for it.
void organizeSearch(int camp=0){
    auto& board=council(camp);
    int chair=board.leader;
    if(replayBeforePlans || time || !authorizedPlanner(chair) || controlled[chair] || board.nextParty ||
       workPlan[chair]!=1 || people[chair].task!=Walk || !board.groupPlan.members.empty()) return;
    GroupPlan proposal{people[chair].id,1,{}};
    for(int k=0;k<size() && proposal.members.size()<5;++k){
        int j=(chair+k)%size();
        if(!adult(j) || !sameCamp(chair,j) || workPlan[j]!=1 || people[j].task!=Walk || controlled[j] ||
            (j!=chair && !hears(chair,j) && !sees(people[chair],people[j].pos))) continue;
        for(int n=0;n<8;n++){
            if(waypoint(j,n).distance(destination[j])>.001) continue;
            proposal.members.push_back({people[j].id,4,n,time,2});
            break;
        }
    }
    if(proposal.members.size()>=2 && proposePlan(chair,std::move(proposal)) && !board.groupPlan.members.empty()){
        board.nextParty=time+60;
        logEvent(chair,Strategy,"Group plan / timber search / "+
            std::to_string(board.groupPlan.members.size())+" assignments");
        dispatchCampPlan(camp);
    }
}
// Bind every choice to stable resident IDs. A stale response must never
// substitute a new neighbour for somebody who has moved away.
bool partyReady(int i) const {
    return time>=councilFor(i).nextParty && available(i) && !urgent(people[i]) &&
        !awaitingAnswer(i) && inbox[i].sender<0;
}
std::vector<int> workParty(int i) const {
    if(replayBeforePlans || !authorizedPlanner(i) || planCovered(campOf(i)) ||
       people[i].task!=Think || !partyReady(i)) return {};
    return nearbyCrew(i,5);
}
std::vector<int> nearbyCrew(int i,int limit) const {
    std::vector<int> crew{i};
    for(int j=0;j<size() && int(crew.size())<limit;++j){
        if(!adult(j) || !sameCamp(i,j) || i==j || (!replayBeforeCare && people[j].collapse)) continue;
        if(people[i].pos.distance(people[j].pos)>6 || !sees(people[i],people[j].pos)) continue;
        crew.push_back(j);
    }
    if(crew.size()<2) crew.clear();
    return crew;
}
std::vector<Choice> planChoices(int i) const {
    auto crew=workParty(i);
    if(crew.empty()) return {};
    std::string roster;
    for(int j:crew) roster+="-"+std::to_string(people[j].id);
    std::vector<Choice> result;
    result.push_back({"party-scout"+roster,(time/60)%8});
    int tree=nearestWood(i);
    if(tree>=0 && std::all_of(crew.begin(),crew.end(),[&](int j){return canWork(j,Gather);})) result.push_back({"party-wood"+roster,tree});
    for(int kind=2;kind<=3;kind++){
        int node=knownNode(i,kind);
        if(node>=0) result.push_back({"party-"+std::string(topicName(kind))+roster,node});
    }
    if(!historicalGranaries) for(auto& [site,title]:titles){
        if(!title.holds(i) || !installed(people[site],Rack) || !freeRack(people[site])) continue;
        if(std::any_of(crew.begin(),crew.end(),[&](int j){return granaryAccess(j,site,UseSite);}))
            result.push_back({"party-granary"+roster,site+1});
    }
    return result;
}
GroupPlan partyProposal(int i,const Choice& choice,const std::vector<int>& crew) const {
    GroupPlan proposal;
    proposal.planner=people[i].id;
    proposal.goal=choice.action.starts_with("party-wood-")?1:choice.action.starts_with("party-water-")?2:
        choice.action.starts_with("party-food-")?3:4;
    for(int j:crew){
        int kind=proposal.goal;
        int node=choice.target;
        if(kind==1 && j!=i){
            // Only the planner can offer a stand. Others survey for more timber.
            kind=4;
            node=0;
        }
        if(choice.action.starts_with("party-granary-")){
            int site=node-1;
            if(!holdsTitle(site,i) || !canMoveHarvest(j,site,true) || people[j].provisions<2) continue;
            node=granaryWaypoint+site;
        }else if(kind==4){
            node=(node+int(proposal.members.size()))%8;
            int attempts=0;
            while(attempts<8 && (!reachable(waypoint(j,node)) || flooded(waypoint(j,node)))){
                ++attempts;
                node=(node+1)%8;
            }
            if(attempts==8) continue;
        }
        proposal.members.push_back({people[j].id,kind,node,time,2});
    }
    return proposal;
}
bool commitPlan(int i,const Choice& choice){
    if(!authorizedPlanner(i)) return false;
    auto& board=councilFor(i);
    auto proposal=partyProposal(i,choice,workParty(i));
    int goal=proposal.goal;
    if(!proposePlan(i,std::move(proposal))) return false;
    board.nextParty=time+60;
    logEvent(i,Strategy,"Group plan / "+std::string(choice.action.starts_with("party-granary-")?"Store harvest":duty(goal))+" / "+
        std::to_string(board.groupPlan.members.size())+" assignments");
    dispatchCampPlan(campOf(i));
    return true;
}
