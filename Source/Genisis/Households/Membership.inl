// The current roster contains adults only. A shared home is a social
// agreement. Bed assignments and guests have independent lifetimes.
bool replayBeforeHouseholds=false;
const Agreement* household(int resident) const {
    for(auto& home:agreements)
        if(home.kind==SharedHome && member(home.from) && member(home.to) && (home.from==resident || home.to==resident)) return &home;
    return nullptr;
}
static bool sharedCare(const Agreement& gift,int i,int j){
    return gift.kind==Gift && gift.outcome==1 &&
        ((gift.from==i && gift.to==j) || (gift.from==j && gift.to==i));
}
int careTogether(int i,int j) const {
    if(!member(i) || !member(j) || replayBeforeHouseholds || household(i) || household(j)) return 0;
    for(auto it=agreements.rbegin();it!=agreements.rend();++it)
        if(sharedCare(*it,i,j)) return it->id;
    return 0;
}
bool willingToShare(int i,int j) const {
    auto& p=people[i];
    return p.consent && !p.collapse && (controlled[i] || p.assist(j)>.9);
}
bool formHousehold(int i,int j){
    int care=careTogether(i,j);
    if(!care || !willingToShare(i,j) || !willingToShare(j,i)) return false;
    int id=promise(i,j,SharedHome,care);
    auto& home=agreements.back();
    home.finished=time;
    home.outcome=1;
    for(int actor:{i,j}){
        int peer=actor==i?j:i;
        people[actor].remember("Household #"+std::to_string(id)+" with "+people[peer].name+" / food gift #"+std::to_string(care));
    }
    logEvent(i,Cooperation,"formed household #"+std::to_string(id),j);
    return true;
}
bool validHouseholds(){
    std::set<int> members;
    for(auto& home:agreements){
        if(home.kind!=SharedHome){
            if(home.care) return false;
            continue;
        }
        auto* gift=fact(home.care);
        if(home.from<0 || home.to<0 || home.from>=size() || home.to>=size() ||
           home.from==home.to || (member(home.from) && member(home.to) &&
           (!members.insert(home.from).second || !members.insert(home.to).second)) ||
           home.deliveriesMade<0 || home.deliveriesMade>2LL*(time-1LL*home.started+1) ||
           home.outcome!=1 || home.started<0 || home.started!=home.finished || home.finished>time ||
           !gift || gift->id>=home.id || gift->started<0 || gift->finished!=gift->started || gift->finished>home.started ||
           !sharedCare(*gift,home.from,home.to)) return false;
    }
    return true;
}
