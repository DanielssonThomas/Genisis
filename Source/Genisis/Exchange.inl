// Conversation offers bind an actual job or a known world node. A refusal never changes work.
enum Exchange { FreeChat, Query, Invitation, Order, EscortOffer };
int exchange=FreeChat,subject=0,guideNode=-1;
ActorSet accepted;
struct Trip {
    int guide=-1,kind=0,node=-1,deadline=0;
};
std::vector<Trip> trips{};
static const char* topicName(int kind){
    constexpr const char* names[]={"","wood","water","food","scout"};
    return names[kind];
}
static int purpose(const std::string& verb){
    if(verb.starts_with("query-")) return Query;
    if(verb.starts_with("together-")) return Invitation;
    if(verb.starts_with("order-")) return Order;
    return FreeChat;
}
int knownNode(int i,int kind) const {
    auto& p=people[i];
    if(kind==1){
        if(routeTimber()) return preferredStand(p,true);
        int best=-1;
        double distance=1.e9;
        for(int k:p.discovered){
            auto& t=trees[k];
            if(t.stock<=0 || t.owner>=0 || !reachable(t.pos) || flooded(t.pos)) continue;
            double d=p.pos.distance(t.pos);
            if(d<distance){distance=d;best=k;}
        }
        return best;
    }
    if(kind<2 || kind>3) return -1;
    int k=kind-2;
    return (p.known[k] || sees(p,resources[k])) && reachable(resources[k]) && !flooded(resources[k])?k:-1;
}
Point nodePosition(int kind,int node) const {
    return kind==1?trees[node].pos:resources[node];
}
bool usableNode(int kind,int node) const {
    if(kind==1){
        if(node<0 || node>=int(trees.size()) || trees[node].stock<=0 || trees[node].owner>=0) return false;
    } else if(kind<2 || kind>3 || node!=kind-2) return false;
    auto point=nodePosition(kind,node);
    return reachable(point) && !flooded(point);
}
void learnNode(int i,int kind,int node){
    auto& p=people[i];
    if(kind==1){
        if(!p.discoveredMask[node]){p.discoveredMask[node]=true;p.discovered.push_back(node);}
    } else p.known.set(node);
}
bool maySwitch(int i) const {
    if(!adult(i)) return false;
    auto& p=people[i];
    return p.job.type<0 && p.partner<0 && !p.load && !urgent(p) && !p.collapse &&
        p.task!=Sleep && trips[i].guide<0 && (p.source<0 || p.task==Gather);
}
void switchTask(int i,Task task,const std::string& reason){
    auto& p=people[i];
    cancelJourney(p);
    if(p.source>=0){trees[p.source].owner=-1;p.source=-1;}
    p.task=task;p.reason=reason;p.goal=reason;p.divert=false;
}
bool doingWork(int i,int kind) const {
    auto& p=people[i];
    if(kind==1 && (p.task==Gather || p.task==Deliver || p.task==Lift || p.task==Carry || p.load)) return true;
    if((kind==2 && p.task==Drink) || (kind==3 && p.task==Eat)) return true;
    if(p.task!=Walk) return false;
    if(trips[i].guide>=0) return trips[i].kind==kind;
    if(kind==1 && p.reason=="visit-wood") return true;
    if((kind==2 || kind==3) && destination[i].distance(resources[kind-2])<.01) return true;
    if(p.reason.starts_with("Delegate work / ") || p.reason.starts_with("Order from "))
        return p.reason.ends_with(duty(kind));
    return kind==4 && p.reason=="walk";
}
bool canAssign(int i,int kind) const {
    if((kind==1 && !canWork(i,Gather)) || !maySwitch(i) || doingWork(i,kind)) return false;
    auto& p=people[i];
    if(kind==4){
        for(int n=0;n<8;n++) if(reachable(waypoint(i,n)) && !flooded(waypoint(i,n))) return true;
        return false;
    }
    return kind==1?needsDelivery(p) && nearestWood(i)>=0:knownNode(i,kind)>=0;
}
void assignOrder(int i){
    auto& p=people[i];
    int source=subject==1?nearestWood(i):-1;
    switchTask(i,subject==1?Gather:subject==2?Drink:subject==3?Eat:Walk,
        "Order from "+knownAs(i,initiator)+" / "+duty(subject));
    if(subject==1 && !reserveDelivery(i,source)) p.task=Think;
    if(subject==4) for(int n=0;n<8;n++){
        auto point=waypoint(i,(i+n)%8);
        if(reachable(point) && !flooded(point)){destination[i]=point;break;}
    }
    p.remember(p.reason);
}
void startTrip(int guide,const ActorSet& group){
    if(!member(guide) || !group || !usableNode(subject,guideNode) || !maySwitch(guide)) return;
    auto goal=nodePosition(subject,guideNode);
    int deadline=time+60+int(people[guide].pos.distance(goal)*4);
    for(int k=0;k<size();k++) if(adult(k) && (k==guide || group.contains(k))){
        std::string job=k==guide?"Leading to ":("Following "+knownAs(k,guide)+" to ");
        switchTask(k,Walk,job+topicName(subject));
        trips[k]={guide,subject,guideNode,deadline};
        destination[k]=k==guide?goal:people[guide].pos;
        logEvent(k,Cooperation,people[k].reason,guide);
    }
}
void endTrip(int guide,bool arrived){
    auto trip=trips[guide];
    for(int k=0;k<size();k++) if(trips[k].guide==guide){
        auto& p=people[k];
        trips[k]={};
        if(arrived) learnNode(k,trip.kind,trip.node);
        auto result=std::string(arrived?"Reached ":"Journey interrupted / ")+topicName(trip.kind);
        if(p.task==Walk){p.task=Think;p.reason=result;p.goal.clear();p.divert=false;}
        cooldown[k]=time+30;
        logEvent(k,Moves,result,guide);
        p.remember(result);
    }
}
void advanceTrips(DecisionFlags& occupied){
    for(int guide=0;guide<size();++guide){
        auto trip=trips[guide];
        if(trip.guide!=guide) continue;
        bool safe=time<trip.deadline && usableNode(trip.kind,trip.node);
        double lag=0;
        auto& front=people[guide];
        for(int k=0;k<size();k++) if(trips[k].guide==guide){
            auto& p=people[k];
            if(occupied[k] || p.task!=Walk || urgent(p) || p.collapse || p.partner>=0 || p.job.type>=0) safe=false;
            lag=std::max(lag,p.pos.distance(front.pos));
        }
        if(!safe){endTrip(guide,false);continue;}
        auto goal=nodePosition(trip.kind,trip.node);
        if(lag<2.6 && front.pos.distance(goal)>1.2) navigate(front,goal,.85);
        bool arrived=front.pos.distance(goal)<=1.25;
        for(int k=0;k<size();++k) if(trips[k].guide==guide){
            occupied[k]=true;
            if(k==guide) continue;
            auto& p=people[k];
            destination[k]=front.pos;
            if(p.pos.distance(front.pos)>1.35) navigate(p,front.pos,1.12);
            if(p.pos.distance(front.pos)>2 || p.pos.distance(goal)>3) arrived=false;
        }
        if(arrived) endTrip(guide,true);
    }
}
std::string objective() const {
    const char* labels[]={"","Find ","Travel together to ","Order / ","Offer to lead to "};
    return std::string(labels[exchange])+topicName(subject);
}
int goalSpeaker() const {
    if(exchange==EscortOffer) return initiator;
    if(!finishedTurn(listener)) return listener;
    if(third>=0 && !finishedTurn(third)) return third;
    return -1;
}
std::vector<Choice> responses(int i) const {
    std::vector<Choice> out;
    auto add=[&](std::string verb){out.push_back({verb,0});};
    add("refuse");
    if(exchange==Query){
        if(knownNode(i,subject)<0) add("unknown");
        else {
            add("give-directions");
            if(maySwitch(i) && maySwitch(initiator)) add("offer-to-lead");
        }
    } else if(exchange==Order){
        if(canAssign(i,subject)) add("accept-order");
        else add("unable");
    } else if(maySwitch(i) && maySwitch(exchange==EscortOffer?listener:initiator) && usableNode(subject,guideNode))
        add("follow");
    else add("unable");
    return out;
}
void openExchange(int i,const Choice& c,const std::string* spoken=nullptr){
    int other=c.target-1;
    exchange=purpose(c.action);accepted=0;
    for(int k=1;k<=4;k++) if(c.action.ends_with(topicName(k))) subject=k;
    guideNode=exchange==Invitation?knownNode(i,subject):-1;
    bool group=c.action.starts_with("together-group-");
    std::string words=group?"Everyone, ":knownAs(i,other)=="stranger"?"Excuse me, ":"@"+knownAs(i,other)+", ";
    if(exchange==Query) words+="do you know where to find "+std::string(topicName(subject))+"? Can you show me?";
    else if(exchange==Invitation) words+="I know where to find "+std::string(topicName(subject))+". Coming with me?";
    else {
        const char* jobs[]={"","gather wood for shelter.","go get a drink.","go forage for food.","scout the area."};
        words+=jobs[subject];
    }
    speak(i,{group?"ask-group":"ask",c.target},spoken?*spoken:words);
    transcript.back().choice=objective();
    finishedSpeaking=0;
    finishedSpeaking.add(i);
    turns=1+(third>=0);
    logEvent(i,Strategy,objective(),other);
}
void reportResponse(int i,int other,const std::string& objective,const std::string& answer){
    logEvent(i,answer=="refuse" || answer=="unable"?Refused:Cooperation,objective+" / "+answer,other);
}
void resolveExchange(int i,const Choice& c,const std::string* spoken=nullptr){
    auto verb=c.action;
    int other=i==initiator?listener:initiator;
    std::string words;
    if(verb=="give-directions" || verb=="offer-to-lead"){
        guideNode=knownNode(i,subject);
        auto goal=nodePosition(subject,guideNode);
        auto origin=people[initiator].pos;
        int direction=(int(std::round(atan2(goal.y-origin.y,goal.x-origin.x)*4/3.141592653589793))+8)%8;
        const char* compass[]={"east","southeast","south","southwest","west","northwest","north","northeast"};
        if(verb=="offer-to-lead") words="I know the way to "+std::string(topicName(subject))+". Want to follow me?";
        else {
            words=std::string("I found ")+topicName(subject)+(origin.distance(goal)<2?" right here.":
                " about "+std::to_string(int(origin.distance(goal)+.5))+" metres "+compass[direction]+" of you.");
            learnNode(initiator,subject,guideNode);
            people[initiator].remember(knownAs(initiator,i)+" told me about "+topicName(subject));
        }
    } else if(verb=="unknown") words="I haven't found any "+std::string(topicName(subject))+" yet.";
    else if(verb=="accept-order"){
        assignOrder(i);
        if(sameCamp(i,other)) civicDuty(campOf(i));
        words="All right, I'll do that now.";
    } else if(verb=="follow"){
        bool first=!accepted;
        if(sameCamp(i,other)) civicDuty(campOf(i));
        accepted.add(i);
        words=first?"I'll follow you.":"I'm coming too.";
    } else if(verb=="unable") words="I can't do that right now.";
    else words="No, I'll pass.";
    int parent=exchange==EscortOffer?int(transcript.size()):int(transcript.size())-turn+1;
    speak(i,{verb,parent},spoken?*spoken:words);
    if(spoken && spoken->empty()) hold=0;
    reportResponse(i,other,objective(),verb);
    finishedSpeaking.add(i);
    if(verb=="offer-to-lead"){
        exchange=EscortOffer;
        finishedSpeaking.remove(initiator);
        turns=1;
        return;
    }
    if(exchange==Invitation && goalSpeaker()>=0){turns=1;return;}
    if(accepted) startTrip(exchange==EscortOffer?listener:initiator,accepted);
    closeChat(objective()+" / "+(accepted?std::string("journey agreed"):verb));
    exchange=FreeChat;
}
