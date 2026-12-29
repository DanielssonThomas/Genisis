void limitWork(int i){
    auto& p=people[i];
    if(!restrictedWork(i)) return;
    if(!lightTask(p.task)){
        int carrier=p.partner>=0 && p.source<0?p.partner:i;
        release(carrier);
        p.task=Rest;
        p.reason="Light duties / recover";
    }
    if(p.job.type>=100 || masonryJob(p.job.type) || metalJob(p.job.type) || p.job.type==77 || p.job.type==Design || p.job.type==Lesson) cancelJob(i);
}
// A controlled plan owns a single place through the pending birth handoff.
// Only the gestating parent's successful attempt can own a reservation.
static constexpr int gestationStageSeconds=3*720;
int familyStage(int i) const {
    auto& f=people[i].gestation;
    if(!f.started || f.lost || time<f.at || time-f.at>=yearSeconds) return 0;
    return 1+(time-f.at)/gestationStageSeconds;
}
bool restrictedWork(int i) const {return familyStage(i)>=3;}
static bool lightTask(Task work){
    return work!=Gather && work!=Deliver && work!=Lift && work!=Carry && work!=Build && work!=Study;
}
int reservations() const {
    return int(std::count_if(people.begin(),people.end(),[](auto& p){
        return p.gestation.started && !p.gestation.lost;
    }));
}
bool admissionOpen(int limit) const {
    int reserved=reservations();
    return size()+reserved<(reserved?std::min(limit,PublicPopulation):limit);
}

static int fertilityAt(int bornAt,int instant,bool female){
    auto age=(static_cast<long long>(instant)-bornAt)/yearSeconds;
    if(age<18) return 0;
    if(age<35) return 90;
    if(age<40) return 70;
    if(age<45) return 40;
    if(!female) return age<60?40:20;
    return age<50?10:0;
}
int fertility(int i) const {return fertilityAt(people[i].bornAt,time,people[i].female);}

bool closeFamily(int a,int b) const {
    auto ancestors=[&](int child){
        std::set<int> ids;
        std::vector<int> line{child};
        for(size_t n=0;n<line.size();++n)
            for(int parent:people[line[n]].parents)
                if(parent>0 && parent<=size() && ids.insert(parent).second) line.push_back(parent-1);
        return ids;
    };
    if(ancestors(a).count(b+1) || ancestors(b).count(a+1)) return true;
    auto siblings=[&](int i,int j){
        for(int x:people[i].parents)
            for(int y:people[j].parents) if(x && x==y) return true;
        return false;
    };
    if(siblings(a,b)) return true;
    for(int x:people[a].parents) for(int y:people[b].parents)
        if(x>0 && y>0 && x<=size() && y<=size() && siblings(x-1,y-1)) return true;
    return false;
}

// Read sleeping places from the same structural checks as guest invitations.
int familyShelter(int i,int peer) const {
    for(int host:{i,peer})
        if(member(host) && !people[host].project.fire.active() && spareBed(host) && assignedBeds(host).owner==host) return host+1;
    return 0;
}
void reviewSupport(int i){
    auto& p=people[i];
    auto& f=p.gestation;
    int peer=f.peer-1;
    int bed=familyShelter(i,peer);
    if(!bed){
        // A standing invitation from a willing, nearby helper may cover
        // housing even if the original pair no longer shares a household.
        for(int j=0;j<size();++j){
            if(j==i || j==peer || !willingCarer(j) || controlled[j] ||
               !willingToShare(j,i) || !supervised(i,j) || !spareBed(j)) continue;
            bed=j+1;
            break;
        }
    }
    int helperId=supervised(i,peer)?f.peer:0;
    if(!helperId){
        for(int j=0;j<size();++j){
            if(i==j || !willingCarer(j) || controlled[j] || people[j].assist(i)<=.9 ||
               !supervised(i,j)) continue;
            helperId=j+1;
            break;
        }
    }
    if(f.review>=0 && time-f.review<720 && f.shelter==bed && f.helper==helperId) return;
    f.review=time;
    f.shelter=bed;
    f.helper=helperId;
    std::string status=bed?"Safe bed":"Seek safe bed";
    status+=helperId?" / care offered":" / need caregiver";
    p.remember(status);
    if(!bed) logEvent(i,Shelter,"Household needs a safe sleeping place");
    if(!helperId) logEvent(i,Needs,"Household needs a willing caregiver");
}

// Only fill gaps outside the pair. Regular household members keep the usual
// offer, refusal and delivery flows, including controlled providers.
void dispatchSupport(DecisionFlags& busy){
    for(int i=0;i<size();++i){
        auto& f=people[i].gestation;
        if(!f.started || f.lost || !member(i) || !familyStage(i)) continue;
        if(busy[i] || !freeForHome(i)) continue;
        int host=f.shelter-1;
        if(host>=0 && host!=i && place(i)<0 && !busy[host] && freeForHome(host) &&
           supervised(i,host) && spareBed(host) && arrangeHousing(host,i)){
            busy[i]=busy[host]=true;
            continue;
        }
        int j=f.helper-1;
        if(!f.helper || busy[j] || !freeForHome(j) || !supervised(i,j) || people[j].assist(i)<=.9) continue;
        if(household(i) && household(i)==household(j)) continue;
        auto request=homeDuty(i,j);
        if(request.supplier==j && offerStock(j+1,{i+1},request.kind,1)){
            if(reserveStock(i+1,j+1) && collectStock(i+1,j+1)){
                busy[i]=busy[j]=true;
                note(j,"Volunteered / "+std::string(request.label));
            }else revokeStock(j+1);
        }
    }
}

bool canAttempt(int i) const {
    auto& f=people[i].gestation;
    if(f.at<0) return true;
    if(time-f.at<yearSeconds || (f.started && !f.lost)) return false;
    auto& other=people[f.peer-1].gestation;
    return !other.started || other.lost || other.peer!=i+1;
}
// Direct fixture input only. These are fresh individual answers and percentile
// samples, separate from general willingness to help or share a home.
bool tryFamily(int a,int b,bool yesA,bool yesB,int drawA,int drawB){
    if(!yesA || !yesB || !willingCarer(a) || !willingCarer(b) || a==b ||
       drawA<0 || drawA>=100 || drawB<0 || drawB>=100 ||
       !publicRoster() || !admissionOpen(PublicPopulation) || !canAttempt(a) || !canAttempt(b) ||
       people[a].female==people[b].female || !household(a) || household(a)!=household(b) ||
       !familyShelter(a,b) || closeFamily(a,b)) return false;
    auto& first=people[a].gestation;
    auto& second=people[b].gestation;
    first={time,b+1,drawA,fertility(a),people[a].female};
    second={time,a+1,drawB,fertility(b),people[b].female};
    if(first.roll>=first.odds || second.roll>=second.odds) return false;
    int i=people[a].female?a:b;
    people[i].gestation.started=true;
    reviewSupport(i);
    refreshDemand();
    return true;
}

bool tryFamily(int a,int b,bool yesA,bool yesB){
    // Isolate both percentile draws from survival, weather and task randomness.
    auto sample=[&](int actor){
        std::mt19937 stream(seed+unsigned(actor+1)*2957u+unsigned(time)*1109u);
        return std::uniform_int_distribution<int>(0,99)(stream);
    };
    return tryFamily(a,b,yesA,yesB,sample(a),sample(b));
}

void refreshDemand(){
    for(int i=0;i<size();++i)
        people[i].familyDemand=1+.05*std::min(3,familyStage(i));
}
void reviewFamilies(){
    for(int i=0;i<size();++i){
        auto& p=people[i];
        auto& f=p.gestation;
        if(!f.started || f.lost) continue;
        if(!member(i) && (!f.pending || p.deathCause)){
            f.pending=false;
            f.lost=true;
            f.helper=f.shelter=0;
            p.remember("Family loss / place released");
        }else if(member(i)){
            if(!f.pending && time-f.at>=3*gestationStageSeconds){
                f.pending=true;
                logEvent(i,Needs,"Birth pending / place reserved",f.peer-1);
            }
            reviewSupport(i);
        }
        p.familyDemand=1+.05*std::min(3,familyStage(i));
        if(member(i)) limitWork(i);
    }
}

bool validFamilies() const {
    if(reservations() && size()+reservations()>PublicPopulation) return false;
    for(int i=0;i<size();++i){
        auto& p=people[i];
        auto& f=p.gestation;
        if(f.at==-1){
            if(f.roll!=-1 || f.peer || f.odds || f.femaleAtAttempt || f.started || f.pending || f.lost ||
               f.shelter || f.helper || f.review!=-1) return false;
            continue;
        }
        if(f.at<0 || f.at>time || f.peer<1 || f.peer>size() || f.peer==i+1 ||
           f.roll<0 || f.roll>=100 || f.odds!=fertilityAt(p.bornAt,f.at,f.femaleAtAttempt) ||
           1LL*f.at-p.bornAt<18*yearSeconds) return false;
        int j=f.peer-1;
        auto& q=people[j];
        auto& other=q.gestation;
        if(closeFamily(i,j) || other.at<f.at ||
            (other.at!=f.at && other.at-f.at<yearSeconds)) return false;
        if(other.at==f.at){
            if(other.peer!=i+1 || other.femaleAtAttempt==f.femaleAtAttempt ||
               (f.femaleAtAttempt && f.started!=(f.roll<f.odds && other.roll<other.odds))) return false;
        }
        if(!f.started){
            if(f.pending || f.lost || f.shelter || f.helper || f.review!=-1) return false;
            continue;
        }
        if(!f.femaleAtAttempt || other.at!=f.at || f.pending!=(!f.lost && time-f.at>=3*gestationStageSeconds) ||
           (!f.lost && !f.pending && p.departed) || (f.lost && (!p.departed || f.shelter || f.helper)) ||
           f.review<f.at || f.review>time || f.shelter<0 || f.shelter>size() ||
           (f.shelter && ageSeconds(f.shelter-1)<18*yearSeconds) ||
           f.helper<0 || f.helper>size() || f.helper==p.id ||
           (f.helper && ageSeconds(f.helper-1)<18*yearSeconds)) return false;
    }
    return true;
}
