// Simulation-owned menu. Targets are local IDs, never pointers or instructions.
struct Choice {
    std::string action;
    int target=0;
    std::string token() const {return action+":"+std::to_string(target);}
    bool operator==(const Choice&) const = default;
};
struct Event {
    int at,actor,other,topic,count;
    Point location;
    std::string text;
};
enum Topic { Shelter, Needs, Moves, Cooperation, Refused, Learning, Promises, Strategy };
std::vector<Event> events;
#include "Retention.inl"
struct Proposal {
    int sender=-1,expires=0;
    Choice choice;
};
std::array<Proposal,30> inbox{};
std::array<unsigned,30> recipients{};
bool awaitingAnswer(int i) const {
    if(!recipients[i]) return false;
    for(int j=0;j<size();j++){
        if(controlled[j] && inbox[j].sender==i && inbox[j].expires>=time && nearby(i,j)) return true;
    }
    return false;
}
bool nearby(int i,int j) const {
    return i!=j && people[i].pos.distance(people[j].pos)<=3 && available(j) &&
        people[j].task==Think && people[j].consent;
}
bool canOffer(int i,int j,const std::string& verb) const {
    if(i<0 || j<0 || i>=size() || j>=size() || !nearby(i,j) || people[i].task!=Think ||
       !available(i) || !people[i].consent) return false;
    auto& p=people[i];
    auto& q=people[j];
    if(verb.starts_with("teach-")){
        for(int k=Rope;k<Footings;k++) if(verb.substr(6)==recipes[k].name)
            return canWorkTogether(i,j) && canTeach(i,j,k);
        return false;
    }
    if(verb=="design") return canWorkTogether(i,j) && canDesign(i,j);
    if(verb=="haul"){
        int id=nearestWood(i);
        return canHaul(i,j,id) && (controlled[j] || q.assist(i)>=.55);
    }
    if(verb=="invite") return p.work==180 && p.guest<0 && q.bed<0 && !flooded(p.site);
    if(verb=="propose-site") return !q.wood && !q.work && q.proposal<0;
    return verb=="offer-food" && p.provisions>0 && q.spaceLeft()>=.2;
}
bool executeOffer(int i,int j,const std::string& verb){
    if(!canOffer(i,j,verb)) return false;
    if(verb.starts_with("teach-")){
        for(int k=Rope;k<Footings;k++) if(verb.substr(6)==recipes[k].name) return beginLesson(i,j,k);
        return false;
    }
    if(verb=="design") return design(i,j);
    if(verb=="haul"){
        int id=nearestWood(i);
        if(!reserveWood(i,id)) return false;
        startHaul(i,j,false);
        return true;
    }
    return interact(j,i,verb=="offer-food"?Gift:verb=="invite"?Invite:Camp);
}
std::array<bool,30> controlled{},waiting{},fallback{};
std::array<std::string,30> sourceLabel{},publicReason{},personalProfile{};
int decisions=0,modelDecisions=0;
void logEvent(int i,int topic,std::string text,int other=-1){
    countReport(time,topic);
    // Combine routine reports for the same person even if other settlers acted in between.
    if(topic!=Strategy && topic!=Promises){
        for(auto it=events.rbegin();it!=events.rend() && it->at>=time-60 && it->at/720==time/720;it++){
            if(it->actor!=i || it->topic!=topic) continue;
            if(it->other==other && it->text==text){++it->count;return;}
            break;
        }
    }
    if(!events.empty()){
        auto& last=events.back();
        if(last.actor==i && last.other==other && last.text==text && last.at/720==time/720){
            ++last.count;
            return;
        }
    }
    trimReports();
    events.push_back({time,i,other,topic,1,people[i].pos,text});
}
bool urgent(const Person& p) const {
    // Pre-empt the policy at the same safety margin that interrupts ordinary work.
    return std::max(p.hunger,p.thirst)>=.96 || p.tired>=.86;
}
bool boundary(int i) const {
    auto& p=people[i];
    return !awaitingAnswer(i) && p.task==Think && available(i) && !p.load && p.retry!=time+1 &&
        !urgent(p);
}
bool visibleStock(const Person& p,int k) const {
    auto& stand=trees[k];
    // Do the range test first. Remembered terrain is static, inventory and leases are not.
    return p.pos.distance(stand.pos)<=sightRange && stand.owner<0 && stand.stock>0 &&
        reachable(stand.pos) && !flooded(stand.pos);
}
bool reserveWood(int i,int k){
    auto& p=people[i];
    if(k<0 || k>=int(trees.size()) || p.source>=0 || k>=int(p.discoveredMask.size()) ||
       !p.discoveredMask[k] || !visibleStock(p,k)) return false;
    p.source=k;
    trees[k].owner=i;
    return true;
}
int nearestWood(int i) const {
    auto& p=people[i];
    double cost=1e6;
    int id=-1;
    for(int k:p.discovered){
        if(!visibleStock(p,k)) continue;
        auto& t=trees[k];
        double d=p.pos.distance(t.pos);
        if(!legacy && p.wood<6 && std::abs(t.pos.y-channel(t.pos.x))<3 && !ford(t.pos.x)) continue;
        double travel=d*(1+.4*p.localRain+p.wet*.2)+t.pos.distance(p.site)*(1+mud);
        if(travel<cost){cost=travel;id=k;}
    }
    return id;
}
std::vector<Choice> menu(int i) const {
    auto& p=people[i];
    std::vector<Choice> result;
    if(!boundary(i)) return result;
    auto add=[&](std::string verb,int target=0){result.push_back({verb,target});};
    auto clearPath=[&](Point site){return reachable(site)&&!flooded(site);};
    auto& request=inbox[i];
    if(request.sender>=0 && request.expires>=time && nearby(i,request.sender) && p.consent){
        if(canOffer(request.sender,i,request.choice.action)) add("accept",request.sender+1);
        add("decline",request.sender+1);
        return result;
    }
    add("decline");
    add("rest");
    if(p.known[0] && clearPath(resources[0])) add("drink");
    if(p.known[1] && clearPath(resources[1])) add("eat",1);
    if(place(i)>=0 && clearPath(people[place(i)].site)) add("sleep",place(i)+1);
    if(p.wood==6 && p.work<180 && clearPath(p.site)) add("build");
    int id=nearestWood(i);
    if(id>=0 && clearPath(trees[id].pos)){
        if(p.wood<6 && p.work<180 && clearPath(p.site)) add("gather",id);
        if(mayStudy(p,4)) add("sticks",id);
    }
    for(int k=2;k<4;k++) if(mayStudy(p,k))
        add(k==2?"stone":"reeds",k);
    for(int k=Rope;k<Footings;k++) if(canTry(p,k))
        add(std::string("try-")+recipes[k].name,k);
    if(p.work==180 && clearPath(p.site))
        for(int k=Hut;k<ItemCount;k++) if(canUpgrade(i,k)) add("make-"+kit[k].id,k);
    if(p.bed>=0 && p.pos.distance(people[p.bed].pos)<=12 && p.bed!=i && people[p.bed].guest==i) add("leave",p.bed+1);
    if(canCook(p)) add("cook");
    if(!p.consent) return result;
    for(int j=0;j<size() && result.size()<26;j++){
        auto& q=people[j];
        if(!nearby(i,j) || awaitingAnswer(j) || (inbox[j].sender>=0 && inbox[j].expires>=time)) continue;
        auto offer=[&](const std::string& verb){
            if(result.size()<26 && canOffer(i,j,verb)) add(verb,j+1);
        };
        offer("haul");
        offer("offer-food");
        if(p.ties[j].breach && p.ties[j].breach!=p.ties[j].apology) add("forgive",j+1);
        offer("design");
        offer("propose-site");
        offer("invite");
        for(int k=Rope;k<Footings && result.size()<26;k++) if(p.skills[k]) offer(std::string("teach-")+recipes[k].name);
    }
    return result;
}
std::string options(int i) const {
    auto& p=people[i];
    std::ostringstream s;
    s<<p.brief(p,"Choose a feasible action")<<" | "<<(p.thirst>.45?"thirsty ":"")
     <<(p.hunger>.45?"hungry ":"")<<(p.tired>.45?"weary ":"")<<(p.wet>.4?"soaked ":"")
     <<"wood "<<p.wood<<"/6, sticks "<<p.sticks<<", fibre "<<p.fibre<<", stone "<<p.stone
     <<", roof "<<(p.work==180?"built":"needed")<<", giving "<<(p.giving>.5?"generous":"reserved")
     <<", supplies "<<p.provisions<<", hands used "<<p.hands()<<", work "<<p.work<<"/180"
     <<", personality "<<personalProfile[i].substr(0,240)
     <<". Allowed action:target pairs only:";
    auto feasible=menu(i);
    auto& request=inbox[i];
    if(request.sender>=0 && request.expires>=time && nearby(i,request.sender)){
        s<<" Incoming "<<request.choice.action<<" from #"<<request.sender+1;
    }
    std::bitset<30> included;
    for(auto& c:feasible) s<<" "<<c.token();
    for(auto& c:feasible){
        if(c.action!="forgive" && c.action!="haul" && c.action!="offer-food" && c.action!="propose-site" && c.action!="invite" &&
           c.action!="design" && !c.action.starts_with("teach-")) continue;
        int j=c.target-1;
        if(included[j]) continue;
        included.set(j);
        auto& link=p.ties[j];
        s<<" | nearby #"<<j+1<<" "<<people[j].name.substr(0,24)
         <<(link.anger>.15?" wary":link.trust>0?" trusted":" unfamiliar");
    }
    return s.str();
}
bool commit(int i,const Choice& c,const std::string& snapshotText){
    if(i<0||i>=size() || !boundary(i) || options(i)!=snapshotText) return false;
    auto choices=menu(i);
    if(std::find(choices.begin(),choices.end(),c)==choices.end()) return false;
    auto& p=people[i];
    int k=c.target;
    auto& verb=c.action;
    if(verb=="forgive"){
        if(!interact(i,k-1,Sorry)) return false;
    }
    else if(verb=="drink") p.task=Drink;
    else if(verb=="eat") p.task=Eat;
    else if(verb=="sleep") p.task=Sleep;
    else if(verb=="build") p.task=Build;
    else if(verb=="cook") startMeal(p);
    else if(verb=="rest") p.task=Rest;
    else if(verb=="gather"){
        if(!reserveWood(i,k)) return false;
        p.task=Gather;
    } else if(verb=="sticks" || verb=="stone" || verb=="reeds"){
        if(!study(i,verb=="sticks"?4:k,k)) return false;
    } else if(verb.starts_with("try-")){
        startTrial(p,k);
    } else if(verb.starts_with("make-")){
        if(!upgrade(i,k)) return false;
    } else if(verb=="accept" || (verb=="decline" && k>0)){
        auto offer=inbox[i];
        if(verb=="accept" && !executeOffer(k-1,i,offer.choice.action)) return false;
        if(verb=="decline") logEvent(i,Refused,"declined "+offer.choice.action,k-1);
        recipients[offer.sender]&=~(1u<<i);
        inbox[i]={};
    } else if(verb=="leave"){
        if(!interact(i,p.bed,Depart)) return false;
        people[p.bed].guest=-1;
        p.bed=-1;
        note(i,"left home");
    } else if(verb!="decline"){
        if(controlled[k-1]){
            if(inbox[k-1].sender>=0) recipients[inbox[k-1].sender]&=~(1u<<(k-1));
            recipients[i]|=1u<<(k-1);
            inbox[k-1]={i,time+20,c};
            logEvent(i,Cooperation,"offered "+verb,k-1);
        } else if(!executeOffer(i,k-1,verb)) return false;
    }
    if(p.task==Think && p.job.type<0 && !awaitingAnswer(i)) p.job={79,-1,0,4};
    p.reason=awaitingAnswer(i)?"Waiting for a reply":verb;
    return true;
}
void decision(int i,std::string origin,std::string explanation){
    ++decisions;
    modelDecisions+=origin=="Local";
    sourceLabel[i]=origin;
    publicReason[i]=explanation;
    logEvent(i,Strategy,origin+" / "+explanation);
}
