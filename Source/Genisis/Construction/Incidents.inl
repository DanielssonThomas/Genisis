// Work remains physical. A local account exists only after a person actually
// sees both the worker and the work. Slot numbers outlive name changes.
struct SiteIncident {
    int site=-1,actor=-1,right=0,seen=0;
    int challenger=-1;
    std::vector<int> informed;
    bool knows(int i) const {
        return std::find(informed.begin(),informed.end(),i)!=informed.end();
    }
};
std::vector<SiteIncident> incidents;
bool historicalIncidents=false;
void witnessWork(int actor,Point spot,int right,int authorizedSite=-1){
    if(historicalIncidents || !member(actor)) return;
    auto key=claimCell(spot);
    for(int site=0;site<size();++site){
        // Ordinary work among campmates stays informal until a household
        // records terms. Other camps must still negotiate at an occupied home.
        if(site==authorizedSite || (sameCamp(site,actor) && !titles.contains(site))) continue;
        // The builder slot identifies the dwelling, even after a transfer.
        if(people[site].work!=180 || claimCell(people[site].site)!=key ||
           !assignedBeds(site).occupants() || permits(site,actor,right)) continue;
        auto found=std::find_if(incidents.begin(),incidents.end(),[&](auto& row){
            return row.site==site && row.actor==actor && row.right==right;
        });
        if(found!=incidents.end() && found->challenger>=0) continue;
        for(int i=0;i<size();++i){
            auto& observer=people[i];
            if(i==actor || !adult(i) || observer.collapse || observer.task==Sleep || !sees(observer,spot) ||
               !sees(observer,people[actor].pos)) continue;
            if(found==incidents.end()){
                incidents.push_back({site,actor,right,time,-1,{}});
                found=std::prev(incidents.end());
            }
            if(found->knows(i)) continue;
            found->informed.push_back(i);
            observer.remember(std::string("Saw ")+knownAs(i,actor)+
                (right==Extract?" extract without terms at site #":" build without terms at site #")+std::to_string(personNumber(i,site)));
            signalDecision(i);
        }
    }
}

static bool useAction(const std::string& verb){
    return verb=="report-use" || verb=="challenge-use" || verb=="tolerate-use" || verb=="make-amends";
}
bool canDiscussUse(int i,int j) const {
    return member(i) && member(j) && nearby(i,j) && available(i) && people[i].task==Think &&
        people[i].consent && !urgent(people[i]) && !urgent(people[j]);
}
bool useChoice(const SiteIncident& row,int i,int j,const std::string& verb) const {
    if(row.challenger>=0)
        return verb=="make-amends" && row.actor==i && row.challenger==j &&
            people[i].availableStock(Good::Stick)>0 && people[j].canCarry(Good::Stick,1);
    if(!row.knows(i) || !member(row.actor)) return false;
    if(verb=="report-use") return holdsTitle(row.site,j) && j!=row.actor && !row.knows(j);
    return (verb=="challenge-use" || verb=="tolerate-use") && j==row.actor && holdsTitle(row.site,i);
}
bool respondToUse(int i,int j,const std::string& verb){
    if(!useAction(verb) || !canDiscussUse(i,j)) return false;
    auto found=std::find_if(incidents.begin(),incidents.end(),[&](const auto& incident){
        return useChoice(incident,i,j,verb);
    });
    if(found==incidents.end()) return false;
    const auto description=std::string(found->right==Extract?"extraction at #":"construction at #")+
        std::to_string(personNumber(j,found->site));
    if(verb=="report-use"){
        found->informed.push_back(j);
        people[j].remember(knownAs(j,i)+" reported "+description+" by "+knownAs(j,found->actor));
        signalDecision(j);
        return true;
    }
    if(verb=="challenge-use"){
        found->challenger=i;
        auto& link=people[i].ties[j];
        link.trust=std::max(-.5,link.trust-.2);
        people[j].remember(knownAs(j,i)+" challenged "+description+" / one stick requested");
        logEvent(i,Refused,"challenged "+description+" / one stick requested",j);
    }else{
        if(verb=="make-amends"){
            people[j].receiveStock(people[i].takeStock(Good::Stick,1));
            auto& link=people[j].ties[i];
            link.trust=std::min(.5,link.trust+.1);
            logEvent(i,Cooperation,"paid one stick for "+description,j);
        }else logEvent(i,Cooperation,"tolerated "+description,j);
        incidents.erase(found);
    }
    signalDecision(j);
    return true;
}
bool tryOfflineUse(int i){
    if(incidents.empty() || controlled[i] || talking() || scheduled(i) || awaitingAnswer(i) || inbox[i].sender>=0) return false;
    for(const auto& row:incidents){
        if(row.challenger>=0 && row.actor!=i) continue;
        if(row.challenger<0 && !row.knows(i)) continue;
        for(int j=0;j<size();++j){
            if(i==j || controlled[j] || scheduled(j) || awaitingAnswer(j) || inbox[j].sender>=0 || !canDiscussUse(i,j)) continue;
            std::string action;
            if(useChoice(row,i,j,"report-use")) action="report-use";
            else if(useChoice(row,i,j,"challenge-use"))
                action=people[i].ties[j].trust>.15?"tolerate-use":"challenge-use";
            else if(useChoice(row,i,j,"make-amends") && people[i].giving>=.4) action="make-amends";
            if(action.empty() || !respondToUse(i,j,action)) continue;
            people[i].reason=action;
            people[i].job={79,-1,0,4};
            return true;
        }
    }
    return false;
}
