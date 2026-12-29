// Historical replay is a transport policy. The guard lives only during playback.
bool replayBeforePlans=false;
int nextParty=0;

// On the first tick the meeting assignments already exist. Only invite
// volunteers who chose timber AND have already set out to search for it.
void organizeSearch(){
    if(replayBeforePlans || time || !authorizedPlanner(leader) || controlled[leader] || nextParty ||
       workPlan[leader]!=1 || people[leader].task!=Walk || !groupPlan.members.empty()) return;
    GroupPlan proposal{people[leader].id,1,{}};
    for(int k=0;k<size() && proposal.members.size()<5;++k){
        int j=(leader+k)%size();
        if(!adult(j) || workPlan[j]!=1 || people[j].task!=Walk || controlled[j] ||
            (j!=leader && !hears(leader,j) && !sees(people[leader],people[j].pos))) continue;
        for(int n=0;n<8;n++){
            if(waypoint(j,n).distance(destination[j])>.001) continue;
            proposal.members.push_back({people[j].id,4,n,time,2});
            break;
        }
    }
    if(proposal.members.size()>=2 && proposePlan(leader,std::move(proposal)) && !groupPlan.members.empty()){
        nextParty=time+60;
        logEvent(leader,Strategy,"Group plan / timber search / "+
            std::to_string(groupPlan.members.size())+" assignments");
        dispatchPlan();
    }
}
// Bind every choice to stable resident IDs. A stale response must never
// substitute a new neighbour for somebody who has moved away.
std::vector<int> workParty(int i) const {
    if(replayBeforePlans || time<nextParty || !authorizedPlanner(i) || planCovered() || people[i].task!=Think ||
       !available(i) || urgent(people[i]) || awaitingAnswer(i) || inbox[i].sender>=0) return {};
    std::vector<int> crew{i};
    for(int j=0;j<size() && crew.size()<5;++j){
        if(!adult(j) || i==j || (!replayBeforeCare && people[j].collapse)) continue;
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
    return result;
}
bool commitPlan(int i,const Choice& choice){
    GroupPlan proposal;
    proposal.planner=people[i].id;
    proposal.goal=choice.action.starts_with("party-wood-")?1:choice.action.starts_with("party-water-")?2:
        choice.action.starts_with("party-food-")?3:4;
    for(int j:workParty(i)){
        int kind=proposal.goal;
        int node=choice.target;
        if(kind==1 && j!=i){
            // Only the planner can offer a stand. Others survey for more timber.
            kind=4;
            node=0;
        }
        if(kind==4){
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
    int goal=proposal.goal;
    if(!proposePlan(i,std::move(proposal))) return false;
    nextParty=time+60;
    logEvent(i,Strategy,"Group plan / "+std::string(duty(goal))+" / "+
        std::to_string(groupPlan.members.size())+" assignments");
    dispatchPlan();
    return true;
}
