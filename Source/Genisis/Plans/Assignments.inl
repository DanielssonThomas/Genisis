// Person::id identifies the worker. Never trust a provider's index or role.
struct Assignment {
    int actor=0,kind=0,node=-1,start=0,priority=0;
    Point target{};
    bool running=false;
};
struct GroupPlan {
    int planner=0,goal=0;
    std::vector<Assignment> members;
};
GroupPlan groupPlan;

int workerIndex(int actor) const {
    return actor>0 && actor<=size() && people[actor-1].id==actor?actor-1:-1;
}
bool authorizedPlanner(int i) const {
    return fireside && i>=0 && i<size() && i==leader && !talking() && !tactical();
}
bool validPlan(const GroupPlan& proposal) const {
    if(proposal.members.empty()) return !proposal.planner && !proposal.goal;
    if(leader<0 || leader>=size() || people[leader].id!=proposal.planner ||
       proposal.goal<1 || proposal.goal>4 || proposal.members.size()>people.size()) return false;
    std::set<int> actors;
    for(auto& a:proposal.members){
        if(workerIndex(a.actor)<0 || !actors.insert(a.actor).second || a.kind<1 || a.kind>4 ||
           a.priority<1 || a.priority>3 || a.start<0 || (a.start>time && a.start-time>600) ||
           !std::isfinite(a.target.x) || !std::isfinite(a.target.y) ||
           std::abs(a.target.x)>500 || std::abs(a.target.y)>500) return false;
        if(a.kind==1 && (a.node<0 || a.node>=int(trees.size()))) return false;
        if((a.kind==2 || a.kind==3) && a.node!=a.kind-2) return false;
        if(a.kind==4 && (a.node<0 || a.node>=8)) return false;
    }
    return true;
}
bool validTarget(int i,const Assignment& a) const {
    if(!reachable(a.target) || flooded(a.target)) return false;
    if(a.kind==4) return true;
    if(!usableNode(a.kind,a.node) || nodePosition(a.kind,a.node).distance(a.target)>.001) return false;
    auto& p=people[i];
    if(a.kind==1) return a.node<int(p.discoveredMask.size()) && p.wood<6 && p.work<180 && visibleStock(p,a.node);
    return true;
}
bool proposePlan(int i,GroupPlan proposal){
    if(!authorizedPlanner(i) || !groupPlan.members.empty() || proposal.members.empty() ||
       proposal.planner!=people[i].id || !validPlan(proposal)) return false;
    for(auto& a:proposal.members){
        int j=workerIndex(a.actor);
        if(a.start<time || a.running || !maySwitch(j)) return false;
        a.target=a.kind==4?waypoint(j,a.node):nodePosition(a.kind,a.node);
        if(!validTarget(j,a)) return false;
        if(a.kind==1 && !visibleStock(people[i],a.node)) return false;
        if(a.kind==2 || a.kind==3){
            if(!people[i].known[a.node] && !sees(people[i],a.target)) return false;
        }
    }
    std::stable_sort(proposal.members.begin(),proposal.members.end(),[](auto& a,auto& b){
        return a.priority>b.priority;
    });
    groupPlan=std::move(proposal);
    return true;
}
bool dispatchAssignment(int i,Assignment& a){
    auto& p=people[i];
    if(!maySwitch(i) || !validTarget(i,a)) return false;
    if(a.kind==1){
        if(p.source>=0 || !chooseSite(i)) return false;
        learnNode(i,a.kind,a.node);
        if(!reserveWood(i,a.node)) return false;
    } else if(a.kind==4) destination[i]=a.target;
    else learnNode(i,a.kind,a.node);
    constexpr Task tasks[]={Think,Gather,Drink,Eat,Walk};
    p.task=tasks[a.kind];
    p.reason="Group plan / "+std::string(duty(a.kind));
    p.goal=duty(groupPlan.goal);
    p.divert=false;
    a.running=true;
    logEvent(i,Cooperation,p.reason,leader);
    return true;
}
void dispatchPlan(){
    if(groupPlan.members.empty() || talking() || tactical()) return;
    std::erase_if(groupPlan.members,[&](Assignment& a){
        int i=workerIndex(a.actor);
        if(i<0 || !authorizedPlanner(leader) || people[leader].id!=groupPlan.planner) return true;
        if(a.running) return people[i].task==Think;
        if(time<a.start) return false;
        if(dispatchAssignment(i,a)) return false;
        logEvent(i,Refused,"Group plan / unavailable or lost target",leader);
        return true;
    });
    if(groupPlan.members.empty()) groupPlan={};
}
