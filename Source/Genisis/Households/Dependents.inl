static constexpr int yearSeconds=12*720;
static constexpr int careInterval=180;
long long ageSeconds(int i) const {
    auto& p=people[i];
    return static_cast<long long>(p.deathCause?p.diedAt:time)-p.bornAt;
}
bool adult(int i) const {
    return member(i) && ageSeconds(i)>=18*yearSeconds;
}
void founder(Person& p,int anchor){
    // Isolate birthdays from all simulation and replay draws.
    std::mt19937 birthday(seed+unsigned(p.id)*2957u);
    p.bornAt=anchor-(18*yearSeconds+int(birthday()%(28*yearSeconds)));
}
bool willingCarer(int i) const {
    return adult(i) && people[i].consent && !people[i].collapse && !urgent(people[i]);
}
bool supervised(int i,int mentor) const {
    return willingCarer(mentor) && people[i].pos.distance(people[mentor].pos)<=3 &&
        !flooded(people[i].pos) && !people[mentor].project.fire.active() && sees(people[mentor],people[i].pos);
}
bool canWork(int i,Task task,int mentor=-1) const {
    if(!member(i)) return false;
    if(adult(i)) return !restrictedWork(i) || lightTask(task);
    if(!supervised(i,mentor) || people[i].collapse || urgent(people[i])) return false;
    if(task==Study) return ageSeconds(i)>=6*yearSeconds;
    return task==Deliver && ageSeconds(i)>=13*yearSeconds;
}

// Controlled admission only. No ordinary action schedules a pregnancy or birth.
int admitDependent(int a,int b){
    if(!adult(a) || !adult(b) || a==b || !admissionOpen(PublicPopulation) || !publicRoster()) return -1;
    return appendDependent(a,b);
}
private:
int appendDependent(int a,int b){
    int i=appendResident(false);
    if(i<0) return -1;
    if(!homeCamp.empty()) homeCamp[i]=campOf(a);
    auto& p=people[i];
    p.parents={people[a].id,people[b].id};
    p.generation=1+std::max(people[a].generation,people[b].generation);
    p.bornAt=time;
    p.pos=tickStart[i]=people[a].pos;
    p.skills.reset();
    p.clues.reset();
    p.last.clear();
    p.story.clear();
    p.reason="Awaiting care";
    return i;
}

public:
bool demonstrate(int mentor,int child,int technique){
    if(!member(child) || adult(child) || !canWork(child,Study,mentor) || !readyForHome(mentor) ||
       (technique!=Branches && technique!=Rope && technique!=Farming) || !people[mentor].skills[technique]) return false;
    auto& pupil=people[child];
    if(pupil.skills[technique]) return false;
    note(mentor,std::string("Demonstrated ")+recipes[technique].name+" for "+pupil.name);
    pupil.discover(technique,mentor);
    rememberFinding(pupil.id-1,technique);
    return true;
}

// An independent work order has no mentor. Keep the existing worker gate
// authoritative even when neither parent is available to speak.
void challengeChildWork(int child){
    if(!member(child) || adult(child)) return;
    auto& pupil=people[child];
    for(int id:pupil.parents){
        int parent=id-1;
        if(id<=0 || !adult(parent) || people[parent].collapse || !people[parent].consent) continue;
        auto message="Unsafe work for "+pupil.fullName()+" / my care duty requires supervision";
        people[parent].remember(message);
        logEvent(parent,Refused,message,child);
        return;
    }
}

struct Support {
    int caregiver=0;
    bool needsHome=false,needsCare=false,needsFood=false,needsWater=false;
};
Support support(int i) const {
    if(!member(i) || adult(i)) return {};
    auto& p=people[i];
    int volunteer=p.carer-1;
    bool present=supervised(i,volunteer);
    return {present?p.carer:0,guestPlace(i)<0,!present,p.hunger>=.35,p.thirst>=.35};
}

void findBed(int child){
    auto& p=people[child];
    if(guestPlace(child)>=0) return;
    if(p.bed>=0) leaveBed(child);
    for(int i=0;i<size();++i){
        if(!willingCarer(i) || !spareBed(i)) continue;
        auto& host=people[i];
        if(host.guest<0 && assignedBeds(i).mainBeds>=2) host.guest=child;
        else host.project.extension.guest=child;
        p.bed=i;
        logEvent(i,Shelter,"Offered a safe bed",child);
        return;
    }
}

bool canAttend(int i,const DecisionFlags& busy) const {
    return willingCarer(i) && !busy[i] && readyForHome(i) &&
        !waiting[i] && !awaitingAnswer(i) && trips[i].guide<0;
}

// A review spends one adult action, including a witnessed lesson or a
// single light handoff. No free inventory or unsupervised gathering.
void careVisit(int volunteer,int child,const Support& needs){
    auto& p=people[child];
    auto& q=people[volunteer];
    p.lastCare=time;
    p.lastHelper=q.id;
    if(needs.needsFood && canFeed(volunteer,child)){
        p.eatFrom(q,time);
        ++stockRevision;
    }
    if(needs.needsWater && hasSurplus(volunteer,Good::Water)){
        p.consumeWater(q.takeStock(Good::Water,1).drinks.first());
        ++stockRevision;
    }
    if(p.collapse || urgent(p) || needs.needsFood || needs.needsWater) return;
    if(demonstrate(volunteer,child,Rope) || demonstrate(volunteer,child,Farming)) return;
    if(canWork(child,Deliver,volunteer) && !p.fibre && q.availableStock(Good::Fibre) && p.canCarry(Good::Fibre,1)){
        p.receiveStock(q.takeStock(Good::Fibre,1));
        note(child,"Carried one bundle of fibre with "+q.name);
        ++stockRevision;
        return;
    }
    demonstrate(volunteer,child,Branches);
}

void reviewDependent(int i,DecisionFlags& busy){
    auto& p=people[i];
    busy[i]=true;
    p.task=p.collapse?Rest:Think;
    auto needs=support(i);
    // A missed visit stays due until someone can reach the child.
    int interval=(time-p.bornAt)/careInterval;
    bool due=p.lastCare<p.bornAt+interval*careInterval || urgent(p);
    if(needs.needsHome) findBed(i);
    int volunteer=p.carer-1;
    // Keep a willing caregiver between reviews, but retry a failed visit
    // immediately with another volunteer when the first is incapacitated.
    if(!canAttend(volunteer,busy) || (due && (needs.needsFood || needs.needsWater))){
        // Prefer nearby volunteers who can supply the missing items.
        auto rank=[&](int j){
            int stock=int(needs.needsFood && canFeed(j,i))+
                int(needs.needsWater && hasSurplus(j,Good::Water));
            return std::pair{stock,-p.pos.distance(people[j].pos)};
        };
        volunteer=-1;
        for(int j=0;j<size();++j){
            if(!canAttend(j,busy)) continue;
            if(volunteer<0 || rank(j)>rank(volunteer)) volunteer=j;
        }
        p.carer=volunteer+1;
    }
    if(volunteer>=0){
        auto& q=people[volunteer];
        if(!supervised(i,volunteer)){
            busy[volunteer]=true;
            navigate(q,p.pos,1.);
        }else {
            p.tired=std::max(0.,p.tired-.01);
            if(due || p.lastHelper!=p.carer){
                careVisit(volunteer,i,needs);
                busy[volunteer]=true;
            }
            const bool fitted=guestPlace(i)>=0 && usesDoor(i,p.bed);
            if(!p.collapse && !busy[volunteer] && fitted && !insideDoor(i)){
                p.task=Sleep;
                approachingDoor(i,p.bed,1.);
                busy[volunteer]=true;
                // Keep the escort nearby without occupying the child's swing.
                auto& host=people[p.bed];
                auto wait=host.project.local(host.site,3.8,1.);
                if(q.pos.distance(wait)>spacing) navigate(q,wait,1.);
            }else if(!p.collapse && !busy[volunteer] && guestPlace(i)>=0 && !covered(i)){
                auto bed=people[p.bed].sleepSite(i);
                navigate(p,bed,1.);
                busy[volunteer]=true;
                navigate(q,bed,1.);
            }else if(!p.collapse && guestPlace(i)>=0 && covered(i)){
                p.task=Sleep;
            }else if(!busy[volunteer] && needs.needsHome && freeForHome(volunteer) && q.work==180 && !q.extending()){
                startExtension(volunteer,i);
            }
        }
    }
    auto after=support(i);
    int missing=after.needsHome+2*after.needsCare+4*after.needsFood+8*after.needsWater;
    if(missing!=p.unmet){
        p.unmet=missing;
        p.reason=missing?"Seeking support":"In care";
        if(after.needsHome) p.reason+=" / bed";
        if(after.needsCare) p.reason+=" / caregiver";
        if(after.needsFood) p.reason+=" / meal";
        if(after.needsWater) p.reason+=" / drink";
        note(i,p.reason);
    }
}
