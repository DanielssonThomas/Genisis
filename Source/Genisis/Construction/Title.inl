// The site key is the permanent builder slot. An untouched site needs no record.
// Beds remain promises in the dwelling. Only assignedBeds decides who can sleep.
enum SiteRight { Occupy=1, Pass=2, UseSite=4, Alter=8, Extract=16, Transfer=32 };
static constexpr int titleRights=Pass|UseSite|Alter|Extract|Transfer;
struct SiteGrant {
    int issuer=-1,recipient=-1,rights=0,until=0;
};
struct SiteTitle {
    std::vector<int> holders;
    std::vector<SiteGrant> grants;
    int candidate=-1;
    bool replace=false;
    int expires=0;
    void clearProposal(){
        candidate=-1;
        replace=false;
        expires=0;
        approvals.clear();
    }
    std::vector<int> approvals;
    bool holds(int actor) const {
        return std::find(holders.begin(),holders.end(),actor)!=holders.end();
    }
};
std::map<int,SiteTitle> titles;
bool builtSite(int site) const {
    return site>=0 && site<size() && (people[site].work==180 || people[site].project.claimed());
}
bool holdsTitle(int site,int actor) const {
    if(!builtSite(site) || actor<0 || actor>=size()) return false;
    auto it=titles.find(site);
    return it==titles.end()?actor==site:it->second.holds(actor);
}
int siteRights(int site,int actor) const {
    if(!member(actor) || !builtSite(site)) return 0;
    int rights=holdsTitle(site,actor)?titleRights:0;
    if(hosts(site,actor) && people[actor].bed==site) rights|=Occupy|Pass|UseSite;
    auto it=titles.find(site);
    if(it!=titles.end()) for(auto& grant:it->second.grants)
        if(grant.recipient==actor && (!grant.until || time<grant.until)) rights|=grant.rights;
    return rights;
}
bool permits(int site,int actor,int rights) const {
    return rights && (siteRights(site,actor)&rights)==rights;
}
// A transfer changes authority over the project without changing its builder slot.
bool canAlterProject(int builder) const {
    return !builtSite(builder) || permits(builder,builder,Alter);
}
// Household and communal agreements name their participants at assent. Joining
// later never silently grants rights. A delegate cannot extend the original term.
bool grantSite(int site,int issuer,const std::vector<int>& parties,int rights,int until=0){
    if(!adult(issuer) || !people[issuer].consent || parties.empty() || (rights&~(Pass|UseSite|Alter|Extract)) ||
       !permits(site,issuer,rights) || (until && until<=time)) return false;
    if(!holdsTitle(site,issuer)){
        int covered=0;
        auto it=titles.find(site);
        if(it==titles.end()) return false;
        for(auto& g:it->second.grants)
            if(g.recipient==issuer && (!g.until || (until && g.until>=until))) covered|=g.rights;
        if((covered&rights)!=rights) return false;
    }
    std::set<int> unique;
    for(int actor:parties)
        if(!member(actor) || actor==issuer || !unique.insert(actor).second) return false;
    auto& title=titles.try_emplace(site,SiteTitle{{site}}).first->second;
    std::erase_if(title.grants,[&](auto& g){return g.until && g.until<=time;});
    for(int actor:parties){
        auto existing=std::find_if(title.grants.begin(),title.grants.end(),[&](auto& g){
            return g.issuer==issuer && g.recipient==actor && g.until==until;
        });
        if(existing==title.grants.end()) title.grants.push_back({issuer,actor,rights,until});
        else existing->rights|=rights;
    }
    return true;
}
bool willingHolders(const SiteTitle& t) const {
    return std::all_of(t.holders.begin(),t.holders.end(),[&](int actor){
        return adult(actor) && people[actor].consent;
    });
}
bool pendingTitle(const SiteTitle& t) const {
    return t.candidate>=0 && time<=t.expires && adult(t.candidate) &&
        people[t.candidate].consent && willingHolders(t);
}
void declineTitle(int holder,int candidate,const std::string& action){
    auto it=titles.find(offeredSite(holder,action));
    if(it==titles.end()) return;
    auto& t=it->second;
    if(t.candidate==candidate && t.replace==action.starts_with("transfer-")) t.clearProposal();
}
bool titleOffer(int site,int holder,int candidate,bool replace) const {
    if(!adult(holder) || !adult(candidate) || holder==candidate || !people[holder].consent ||
       !people[candidate].consent || !holdsTitle(site,holder) || people[site].work!=180 ||
       (!replace && holdsTitle(site,candidate))) return false;
    auto it=titles.find(site);
    if(it==titles.end()) return true;
    auto& t=it->second;
    if(replace && t.holders.size()==1 && t.holds(candidate)) return false;
    if(!willingHolders(t)) return false;
    return !pendingTitle(t) || (t.candidate==candidate && t.replace==replace &&
        std::find(t.approvals.begin(),t.approvals.end(),holder)==t.approvals.end());
}
bool approveTitle(int site,int holder,int candidate,bool replace,bool offerAccepted){
    if(!offerAccepted || !titleOffer(site,holder,candidate,replace)) return false;
    auto& t=titles.try_emplace(site,SiteTitle{{site}}).first->second;
    if(!pendingTitle(t)){
        t.clearProposal();
        // Keep the first request's reply window across all signatures.
        auto& offer=inbox[candidate];
        t.expires=offer.sender==holder && titleActionName(offer.choice.action)?offer.expires:time+offerWindow;
    }
    t.candidate=candidate;
    t.replace=replace;
    t.approvals.push_back(holder);
    // A holder receiving sole title accepted the proposal in person.
    if(t.holds(candidate) && std::find(t.approvals.begin(),t.approvals.end(),candidate)==t.approvals.end())
        t.approvals.push_back(candidate);
    if(t.approvals.size()==t.holders.size()){
        if(replace) t.holders.clear();
        t.holders.push_back(candidate);
        t.clearProposal();
        logEvent(holder,Cooperation,replace?"transferred shelter title":"shared shelter title",candidate);
    }else logEvent(holder,Promises,"approved shelter title / awaiting other holders",candidate);
    return true;
}
// A target is always a person. Qualify another builder's site in the verb
// so the two parties see the same site even when they share several homes.
std::string siteAction(int site,int actor,std::string action) const {
    if(site!=actor) action+="-"+std::to_string(site+1);
    return action;
}
int offeredSite(int actor,const std::string& action) const {
    auto separator=action.rfind('-');
    if(action=="share-title" || action=="transfer-title" || action=="revoke-extraction" ||
       (grantAction(action) && action.find('-',6)==std::string::npos)) return actor;
    if(separator==std::string::npos || separator+1==action.size() ||
       action[separator+1]<'0' || action[separator+1]>'9') return -1;
    auto base=action.substr(0,separator);
    if(base!="share-title" && base!="transfer-title" && base!="invite" && base!="revoke-extraction" &&
       (!grantAction(base) || base.find('-',6)!=std::string::npos)) return -1;
    for(auto& [site,t]:titles)
        if(t.holds(actor) && action==siteAction(site,actor,base)) return site;
    return -1;
}
static bool titleActionName(const std::string& action){
    return action.starts_with("share-title") || action.starts_with("transfer-title");
}
static int grantAction(const std::string& action){
    if(!action.starts_with("grant-")) return 0;
    auto suffix=action.find('-',6);
    if(suffix!=std::string::npos) return grantAction(action.substr(0,suffix));
    if(action=="grant-passage") return Pass;
    if(action=="grant-use") return UseSite;
    if(action=="grant-alteration") return Alter;
    if(action=="grant-extraction") return Extract;
    return 0;
}
void welcomeGuest(int site,int guest){
    auto& host=people[site];
    people[guest].bed=site;
    if(host.guest<0 && assignedBeds(site).mainBeds>=2) host.guest=guest;
    else host.project.extension.guest=guest;
    note(guest,"moves in by invitation");
}
bool validTitle(int site,const SiteTitle& t) const {
    auto validSlot=[&](int i){return i>=0 && i<size();};
    if(!builtSite(site) || t.holders.empty()) return false;
    std::set<int> seen;
    for(int actor:t.holders) if(!validSlot(actor) || !seen.insert(actor).second) return false;
    if(t.candidate==-1){
        if(t.expires || t.replace || !t.approvals.empty()) return false;
    }else{
        if(t.expires<=0 || !validSlot(t.candidate) || (!t.replace && t.holds(t.candidate)) ||
           t.approvals.empty() || t.approvals.size()>=t.holders.size()) return false;
        seen.clear();
        for(int actor:t.approvals) if(!t.holds(actor) || !seen.insert(actor).second) return false;
        if(t.holds(t.candidate) && !seen.contains(t.candidate)) return false;
    }
    std::set<std::array<int,3>> terms;
    for(auto& g:t.grants)
        if(!validSlot(g.issuer) || !validSlot(g.recipient) || g.issuer==g.recipient ||
           !g.rights || (g.rights&~(Pass|UseSite|Alter|Extract)) || g.until<0 ||
           !terms.insert({g.issuer,g.recipient,g.until}).second) return false;
    return true;
}
