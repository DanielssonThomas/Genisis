// Home ID is a permanent agreement ID. Child record IDs have a separate
// namespace. Only a due event connects a record to a permanent person ID.
bool replayBeforeNames=false;
std::vector<NameTalk> nameTalks;

const NameTalk& nameTalk(int home,int child=0) const {
    static const NameTalk none;
    for(auto& talk:nameTalks) if(talk.home==home && talk.child==child) return talk;
    return none;
}
std::string previousName(int id) const {
    return id>0 && id<=size()?people[id-1].formerName:"";
}
bool startChildName(int home,int child,int parentA,int parentB){
    auto* pair=fact(home);
    if(!pair || pair->kind!=SharedHome || child<=RosterReadLimit || parentA==parentB ||
       !member(pair->from) || !member(pair->to) ||
       (pair->from+1!=parentA && pair->from+1!=parentB) ||
       (pair->to+1!=parentA && pair->to+1!=parentB)) return false;
    int records=0;
    for(auto& talk:nameTalks) if(talk.child){
        if(talk.child==child) return false;
        ++records;
    }
    if(records>=RosterReadLimit) return false;
    nameTalks.push_back({home,child});
    return true;
}
void applyChildName(Person& p,const NameTalk& talk){
    if(!talk.agreed()){
        p.name="Pending";
        p.family="Name";
        return;
    }
    if(!p.family.empty()) p.formerName=p.fullName();
    p.name=talk.offers[0].first;
    p.family=talk.offers[0].second;
}
void bindChildName(int child){
    auto& p=people[child];
    for(auto& talk:nameTalks){
        if(!talk.child) continue;
        auto* pair=fact(talk.home);
        if(!pair || !((pair->from+1==p.parents[0] && pair->to+1==p.parents[1]) ||
                      (pair->from+1==p.parents[1] && pair->to+1==p.parents[0]))) continue;
        if(std::any_of(people.begin(),people.end(),[&](auto& q){return q.nameRecord==talk.child;})) continue;
        p.nameRecord=talk.child;
        applyChildName(p,talk);
        return;
    }
    // With no prior discussion, leave a stable record for a later choice.
    auto* pair=household(p.parents[0]-1);
    if(!pair || household(p.parents[1]-1)!=pair) return;
    int record=RosterReadLimit+1;
    while(std::any_of(nameTalks.begin(),nameTalks.end(),[&](auto& talk){return talk.child==record;})) ++record;
    if(startChildName(pair->id,record,p.parents[0],p.parents[1])){
        p.nameRecord=record;
        applyChildName(p,nameTalks.back());
    }
}
bool proposeName(int home,int actor,NameOffer offer,int child=0,bool automatic=false){
    auto* pair=fact(home);
    if(!pair || pair->kind!=SharedHome || !member(pair->from) || !member(pair->to) ||
       (actor!=pair->from+1 && actor!=pair->to+1) || !offer.valid()) return false;
    int side=actor==pair->from+1?0:1;
    auto talk=nameTalk(home,child);
    if((child && !talk.home) || talk.agreed()) return false;
    if(talk.paused()){
        // Reopening requires genuinely new input. A previous yes never
        // carries into a fresh discussion as consent.
        if(automatic || offer.empty() || offer==talk.offers[0] || offer==talk.offers[1]) return false;
        talk={};
    }
    if(talk.last==side) return false;
    if(!talk.home){
        talk.home=home;
        talk.child=child;
    }
    talk.automatic=automatic;
    ++talk.turns;
    talk.last=side;
    talk.declined=offer.empty();
    if(!talk.declined) talk.offers[side]=offer;
    auto& p=people[actor-1];
    p.remember(std::string(child?"Child #"+std::to_string(child):"Household #"+std::to_string(home))+
        (talk.declined?" declined a name":" proposed "+offer.first+" / "+offer.second));
    if(talk.agreed() && child){
        for(auto& person:people) if(person.nameRecord==child) applyChildName(person,talk);
    }
    if(talk.agreed() && !child){
        auto rename=[](Person& person,const std::string& family){
            if(person.surname()!=family) person.formerName=person.fullName();
            // Even a retained surname must survive edits to the generated profile.
            person.family=family;
        };
        rename(people[pair->from],offer.first);
        rename(people[pair->to],offer.second);
    }
    for(auto& saved:nameTalks) if(saved.home==home && saved.child==child){
        saved=talk;
        return true;
    }
    nameTalks.push_back(talk);
    return true;
}

// The same five practices are available to both partners. People know
// their partner's surname and their last proposal, never a private score.
NameOffer preferredName(const Agreement& pair,int actor,int child) const {
    const auto& p=people[actor];
    const auto& left=people[pair.from];
    const auto& right=people[pair.to];
    auto a=left.surname(),b=right.surname();
    auto own=p.surname(),other=actor==pair.from?b:a;
    if(child){
        auto given=p.givenName(int((unsigned(child)+p.id)%std::size(p.men)));
        return {given,p.giving>.6?other:own};
    }
    if(p.social<.25) return {a,b};
    if(p.giving>.75) return {other,other};
    if(p.giving<.25) return {own,own};
    // Blend known family names into a new one, without consulting the
    // settlement roster or imposing a common surname on every new couple.
    if(p.social>.8 && a!=b && a.find('-')==std::string::npos && b.find('-')==std::string::npos){
        auto blend=a.substr(0,(a.size()+1)/2)+b.substr(b.size()/2);
        if(blend!=a && blend!=b && NameOffer{blend,blend}.valid()) return {blend,blend};
    }
    if(a==b || a.size()+b.size()+1>40) return {a,b};
    return {a+"-"+b,a+"-"+b};
}
void discussNames(const Agreement& pair,int child=0){
    int i=pair.from,j=pair.to;
    const auto& talk=nameTalk(pair.id,child);
    if(talk.agreed() || talk.paused() || (talk.turns && !talk.automatic)) return;
    if(!member(i) || !member(j) || waiting[i] || waiting[j] ||
       people[i].collapse || people[j].collapse || people[i].pos.distance(people[j].pos)>3) return;
    int actor=talk.last<0?(people[i].social>=people[j].social?i:j):talk.last?i:j;
    int peer=actor==i?j:i;
    const auto& p=people[actor];
    const auto& tie=p.ties[peer];
    NameOffer offer;
    if(p.consent && tie.anger<=p.forgive+tie.trust){
        offer=preferredName(pair,actor,child);
        if(talk.turns && p.giving+tie.trust+tie.thanks>1 && !talk.offers[talk.last].empty())
            offer=talk.offers[talk.last];
    }
    proposeName(pair.id,p.id,offer,child,true);
}

bool validNames(){
    std::set<int> homes,children;
    for(auto& talk:nameTalks){
        auto* pair=fact(talk.home);
        if(!pair || pair->kind!=SharedHome ||
           (talk.child?(talk.child<=RosterReadLimit || !children.insert(talk.child).second):!homes.insert(talk.home).second) ||
           talk.turns<0 || talk.turns>4 || talk.last< -1 || talk.last>1 ||
           !talk.offers[0].valid() || !talk.offers[1].valid()) return false;
        if(!talk.turns){
            if(!talk.child || talk.last!=-1 || talk.declined || talk.automatic ||
               !talk.offers[0].empty() || !talk.offers[1].empty()) return false;
            continue;
        }
        if(talk.last<0 || (!talk.declined && talk.offers[talk.last].empty()) ||
           (talk.turns==1)!=talk.offers[1-talk.last].empty() ||
           (talk.declined && (talk.turns<=2)!=talk.offers[talk.last].empty())) return false;
        if(!talk.child && talk.agreed() && member(pair->from) && member(pair->to) && (people[pair->from].surname()!=talk.offers[0].first ||
           people[pair->to].surname()!=talk.offers[0].second)) return false;
    }
    if(children.size()>RosterReadLimit) return false;
    for(auto& p:people) if(p.nameRecord){
        if(!children.erase(p.nameRecord)) return false;
        for(auto& talk:nameTalks) if(talk.child==p.nameRecord){
            auto* pair=fact(talk.home);
            if(!p.parents[0] || !pair ||
               (p.parents[0]!=pair->from+1 && p.parents[0]!=pair->to+1) ||
               (p.parents[1]!=pair->from+1 && p.parents[1]!=pair->to+1) ||
               (!talk.agreed() && p.fullName()!="Pending Name")) return false;
        }
    }
    for(auto& p:people){
        if(!p.family.empty() && !NameOffer{p.family,p.family}.valid()) return false;
        if(p.formerName.empty()) continue;
        auto space=p.formerName.find(' ');
        if(p.family.empty() || !space || space==std::string::npos ||
           !NameOffer{p.formerName.substr(0,space),p.formerName.substr(space+1)}.valid()) return false;
    }
    return true;
}
