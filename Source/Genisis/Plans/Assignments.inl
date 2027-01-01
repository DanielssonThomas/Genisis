// Walk directions occupy nodes 0..7. The remaining targets name rack sites.
static constexpr int granaryWaypoint=8;
static bool granaryTrip(const Assignment& a){return a.kind==4 && a.node>=granaryWaypoint;}
int workerIndex(int actor) const {
    return actor>0 && adult(actor-1) && people[actor-1].id==actor?actor-1:-1;
}
bool authorizedPlanner(int i) const {
    return fireside && adult(i) && i==councilFor(i).leader && !talking() && !tactical();
}
bool validPlan(const GroupPlan& proposal,int camp=0) const {
    int chair=proposal.civic?workerIndex(proposal.planner):council(camp).leader;
    if(proposal.members.empty()) return !proposal.civic && !proposal.planner && !proposal.goal;
    if(!adult(chair) || campOf(chair)!=camp || people[chair].id!=proposal.planner ||
       proposal.goal<1 || proposal.goal>4 || proposal.members.size()>people.size()) return false;
    std::set<int> actors;
    for(auto& a:proposal.members){
        if(workerIndex(a.actor)<0 || campOf(a.actor-1)!=camp || !actors.insert(a.actor).second || a.kind<1 || a.kind>4 ||
           a.priority<1 || a.priority>3 || a.start<0 || (a.start>time && a.start-time>600) ||
           !std::isfinite(a.target.x) || !std::isfinite(a.target.y) ||
           !withinMap(a.target)) return false;
        if((a.finished && (a.paused || a.running)) || (a.running && a.paused) || ((a.running || a.paused) && a.start>time)) return false;
        if(a.kind==1 && (a.node<0 || a.node>=int(trees.size()))) return false;
        if((a.kind==2 || a.kind==3) && a.node!=a.kind-2) return false;
        if(a.kind==4 && (a.node<0 || a.node>=granaryWaypoint+(historicalGranaries?0:size()))) return false;
    }
    return true;
}
bool validTarget(int i,const Assignment& a) const {
    if((a.kind==1 && !canWork(i,Gather)) || !reachable(a.target) || flooded(a.target)) return false;
    if(granaryTrip(a)){
        int site=a.node-granaryWaypoint;
        return canMoveHarvest(i,site,true) && people[i].provisions>1 &&
            a.target.distance(fittingSite(people[site]))<.001;
    }
    if(a.kind==4) return true;
    if(!usableNode(a.kind,a.node) || nodePosition(a.kind,a.node).distance(a.target)>.001) return false;
    auto& p=people[i];
    if(a.kind==3 && ecology() && !harvest[Berries].units) return false;
    if(a.kind==1) return a.node<int(p.discoveredMask.size()) && needsDelivery(p) && visibleStock(p,a.node);
    return true;
}
const Assignment* assignmentFor(int i) const {
    if(!replayBeforeCare && people[i].collapse) return nullptr;
    for(auto& a:councilFor(i).groupPlan.members) if(a.actor==people[i].id) return &a;
    return nullptr;
}
bool scheduled(int i) const {return assignmentFor(i)!=nullptr;}
bool continuing(int i,const Assignment& a) const {
    auto& p=people[i];
    if(a.kind==1 && p.task==Deliver) return p.load>0;
    if(a.kind==1) return p.task==Gather && p.source==a.node && trees[a.node].owner==i &&
        trees[a.node].stock>0 && trees[a.node].pos.distance(a.target)<.001 && !flooded(a.target);
    if(a.kind==4) return p.task==Walk && destination[i].distance(a.target)<.001 && validTarget(i,a);
    return p.task==(a.kind==2?Drink:Eat) && validTarget(i,a);
}
enum class Response { Refuse, Accept, Counter };
// Evaluate with the worker's own knowledge. No member state enters the planner prompt.
Response respondToPlan(int i,Assignment& a,int chair) const {
    auto& p=people[i];
    if((a.kind==2 && p.water) || (a.kind==3 && p.provisions)) return Response::Refuse;
    bool skilled=a.kind==1?p.skills[StoneAxe]:a.kind==2?p.skills[Bucket]:
        a.kind==3?p.hasBarrel():p.skills[Defence];
    return considerAssignment(i,chair,a.kind,a.priority,a.start,skilled);
}
// A local crew can ask for one job without taking over a council's schedule.
Response considerAssignment(int i,int chair,int kind,int priority,int& proposedStart,bool skilled) const {
    auto& p=people[i];
    if(!p.consent || (i!=chair && waiting[i]) || !maySwitch(i) || p.source>=0 || p.obligation || awaitingAnswer(i) ||
       (inbox[i].sender>=0 && inbox[i].expires>=time)) return Response::Refuse;
    bool committed=workPlan[i] && workPlan[i]!=kind && p.task!=Think;
    double support=p.assist(chair)+(skilled?.2:0)+.1*priority;
    if(i!=chair && (support<.1 || (committed && support<.8))) return Response::Refuse;
    double demand=std::max({p.thirst,p.hunger,p.tired});
    if(demand>=.73 || (committed && priority<3)){
        // Leader permits up to ten seconds of preparation for routine jobs.
        if(priority==3 || proposedStart-time>590) return Response::Refuse;
        proposedStart+=10;
        return Response::Counter;
    }
    return Response::Accept;
}
bool planCovered(int camp=0) const {
    auto& plan=council(camp).groupPlan;
    return std::any_of(plan.members.begin(),plan.members.end(),[&](const Assignment& a){
        int j=workerIndex(a.actor);
        return replayBeforeCare || j<0 || (!a.finished && !people[j].collapse);
    });
}
bool proposePlan(int i,GroupPlan proposal){
    if(proposal.civic || !authorizedPlanner(i) || councilFor(i).groupPlan.civic || planCovered(campOf(i)) || proposal.members.empty() ||
       proposal.planner!=people[i].id) return false;
    return reviewParty(i,std::move(proposal));
}
private:
bool reviewParty(int i,GroupPlan proposal){
    if(!validPlan(proposal,campOf(i))){
        for(auto& a:proposal.members) if(a.actor>0 && a.actor<=size() && a.kind>=1 && a.kind<=4 && !adult(a.actor-1)){
            challengeChildWork(a.actor-1);
            break;
        }
        return false;
    }
    for(auto& a:proposal.members){
        int j=workerIndex(a.actor);
        if(a.start<time || a.running || a.paused || a.finished) return false;
        if(granaryTrip(a)){
            int site=a.node-granaryWaypoint;
            if(!holdsTitle(site,i)) return false;
            a.target=fittingSite(people[site]);
        }else a.target=a.kind==4?waypoint(j,a.node):nodePosition(a.kind,a.node);
        if(!validTarget(j,a)) return false;
        if(a.kind==1 && !visibleStock(people[i],a.node)) return false;
        if(a.kind==2 || a.kind==3){
            if(!people[i].known[a.node] && !sees(people[i],a.target)) return false;
        }
    }
    std::erase_if(proposal.members,[&](Assignment& a){
        int j=workerIndex(a.actor);
        if(proposal.civic && refuseSurvey(j,i)) return true;
        auto answer=respondToPlan(j,a,i);
        reportResponse(j,i,duty(a.kind),answer==Response::Refuse?"refuse":answer==Response::Counter?
            "counter accepted at "+std::to_string(a.start):"accepted");
        return answer==Response::Refuse;
    });
    if(proposal.members.empty()) return true;
    std::stable_sort(proposal.members.begin(),proposal.members.end(),[](auto& a,auto& b){
        return a.priority>b.priority;
    });
    councilFor(i).groupPlan=std::move(proposal);
    return true;
}
public:
bool dispatchAssignment(int i,Assignment& a){
    auto& p=people[i];
    if(!maySwitch(i) || !validTarget(i,a) || p.source>=0 || p.obligation ||
       (a.kind==2 && p.water) || (a.kind==3 && p.provisions)) return false;
    if(a.kind==1){
        if(!chooseSite(i)) return false;
        learnNode(i,a.kind,a.node);
        if(!reserveWood(i,a.node,true)) return false;
    } else if(a.kind==4) destination[i]=a.target;
    else learnNode(i,a.kind,a.node);
    constexpr Task tasks[]={Think,Gather,Drink,Eat,Walk};
    p.task=tasks[a.kind];
    p.reason="Group plan / "+std::string(granaryTrip(a)?"Store harvest":duty(a.kind));
    p.goal=duty(councilFor(i).groupPlan.goal);
    p.divert=false;
    a.running=true;
    a.paused=false;
    logEvent(i,Cooperation,p.reason,councilFor(i).groupPlan.planner-1);
    return true;
}
// Hold accepted work through emergencies. Reacquire only the original target.
bool advanceAssignment(int i,Assignment& a){
    auto& p=people[i];
    if(a.finished) return false;
    auto& plan=councilFor(i).groupPlan;
    if(plan.civic && !a.running && refuseSurvey(i,plan.planner-1)) return true;
    if(a.kind==1 && !canWork(i,Gather)) return true;
    if(a.running){
        if(p.task==Think && !p.collapse) return false;
        if(!p.collapse && (!urgent(p) || p.task==Drink || p.task==Eat) && continuing(i,a)) return false;
        if(p.task==Gather && p.source==a.node){
            if(trees[a.node].owner==i) release(i);
            else {cancelJourney(p);p.source=-1;p.task=Think;}
        } else if(p.task==Walk || p.task==Deliver || (p.task==Drink && a.kind==2) ||
                  (p.task==Eat && a.kind==3)) release(i);
        a.running=false;
        a.paused=true;
        logEvent(i,Needs,"Interrupted / "+std::string(duty(a.kind)),councilFor(i).groupPlan.planner-1);
    }
    if(time<a.start || p.collapse || urgent(p)) return false;
    if(!p.consent){
        reportResponse(i,councilFor(i).groupPlan.planner-1,duty(a.kind),"refuse");
        return true;
    }
    if(a.paused && (p.task==Drink || p.task==Eat || (p.task==Rest && p.tired>=.16))) return false;
    if(dispatchAssignment(i,a)) return false;
    logEvent(i,Refused,"Group plan / unavailable or lost target",councilFor(i).leader);
    return true;
}
void finishPlan(){
    for(int c=0;c<campCount();++c) finishCampPlan(c);
}
void finishCampPlan(int c){
    auto& plan=council(c).groupPlan;
    // The last assignment may have been cancelled before this completion pass.
    for(auto& a:plan.members){
        int i=workerIndex(a.actor);
        if(a.running && i>=0 && people[i].task==Think && !people[i].collapse){
            if(granaryTrip(a)){
                if(people[i].provisions<2 || !moveHarvest(i,a.node-granaryWaypoint,true))
                    logEvent(i,Refused,"Group plan / granary unavailable",a.node-granaryWaypoint);
                a.running=false;
                a.finished=true;
                continue;
            }
            a.running=false;
            a.finished=true;
            if(plan.members.size()>1) civicDuty(c);
            logEvent(i,Cooperation,"Finished / "+std::string(duty(a.kind)),councilFor(i).groupPlan.planner-1);
        }
    }
    if(std::all_of(plan.members.begin(),plan.members.end(),[](auto& a){return a.finished;})){
        if(plan.civic) closeSurvey(c);
        else plan={};
    }
}
void dispatchPlan(){
    if(talking() || tactical()) return;
    for(int c=0;c<campCount();++c) dispatchCampPlan(c);
}
void dispatchCampPlan(int c){
    auto& plan=council(c).groupPlan;
    if(plan.members.empty()) return;
    refreshSurvey(c);
    if(plan.members.empty()) return;
    int chair=plan.civic?workerIndex(plan.planner):council(c).leader;
    if(plan.civic && (!civicPower(chair,Charter::Work) || !surveyMandate(c,Charter::Work))) return;
    std::erase_if(plan.members,[&](Assignment& a){
        int i=workerIndex(a.actor);
        if(i<0 || (!plan.civic && (!authorizedPlanner(chair) || people[chair].id!=plan.planner))) return true;
        return advanceAssignment(i,a);
    });
    if(plan.civic) useMarker(chair);
    finishCampPlan(c);
}
