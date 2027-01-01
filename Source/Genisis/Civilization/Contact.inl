// Sparse, directional memories. Roster slots bind evidence to a resident
// across reloads. A listener only gets a snapshot of what was said.
struct Introduction {
    int observer=-1,visitor=-1,claim=-1,witness=-1,source=-1;
    int response=0,standing=0,observed=0;
    std::string called;
    bool corrected=false;
    bool verified() const {return witness>=0;}
};
std::vector<Introduction> introductions;
bool historicalContact=false;
bool localContacts() const {return !historicalContact && campCount()>1;}
const Introduction* account(int i,int j) const {
    for(auto& row:introductions) if(row.observer==i && row.visitor==j) return &row;
    return nullptr;
}
std::string knownAs(int i,int j) const {
    if(!localContacts() || sameCamp(i,j)) return people[j].name;
    auto* row=account(i,j);
    return row && row->source<0?row->called:"stranger";
}
std::string accountText(const Introduction& row) const {
    std::string text=row.called;
    if(row.source>=0) text+=" / reported by "+people[row.source].name;
    if(row.response) text+=row.response==1?" / welcomed":" / questioned";
    if(row.claim>=0) text+=" / claims Camp "+std::to_string(row.claim+1);
    if(row.verified()) text+=" / Camp "+std::to_string(campOf(row.visitor)+1)+" confirmed by "+rowWitness(row);
    else text+=" / unverified";
    if(row.corrected) text+=" / corrected";
    if(row.standing) text+=row.standing>0?" / kept word":" / broke word";
    return text;
}
std::string rowWitness(const Introduction& row) const {
    return sameCamp(row.observer,row.witness)?people[row.witness].name:"a companion";
}
void learnContact(Introduction news){
    for(auto& row:introductions) if(row.observer==news.observer && row.visitor==news.visitor){
        row=std::move(news);
        return;
    }
    introductions.push_back(std::move(news));
}
void introduce(int i,int j,int response=0,bool pretendLocal=false){
    if(!localContacts() || sameCamp(i,j)) return;
    Introduction row;
    if(auto* prior=account(i,j)){
        if(prior->source<0 && !response && !pretendLocal) return;
        row=*prior;
    }
    row.observer=i;
    row.visitor=j;
    row.source=-1;
    row.called=people[j].name;
    if(response) row.response=response;
    if(row.claim<0 || pretendLocal) row.claim=pretendLocal?campOf(i):campOf(j);
    row.observed=time;
    learnContact(std::move(row));
}
void noteConduct(int observer,int actor,int kind){
    if(!localContacts() || sameCamp(observer,actor) || (kind!=Kept && kind!=Broken)) return;
    for(auto& row:introductions) if(row.observer==observer && row.visitor==actor && row.source<0){
        row.standing=kind==Kept?1:-1;
        row.observed=time;
    }
}
bool welcomeVisitor(int i,int j) const {
    auto* memory=account(i,j);
    if(councilFor(i).charter.form && (!memory || !memory->verified())) return false;
    if(memory && memory->standing) return memory->standing>0;
    // A settled host asks for corroboration before taking a claim on trust.
    return (memory && memory->verified()) || people[i].social+people[i].ties[j].trust>=.5;
}
// Require a second, willing adult who belongs to the visitor's camp,
// recognises the traveller and can speak with both participants here.
int voucher(int i,int j) const {
    for(int k=0;k<size();++k) if(k!=j && sameCamp(k,j) && nearby(i,k) && hears(j,k) &&
        !urgent(people[k]) && account(i,k) && account(i,k)->source<0) return k;
    return -1;
}
const Introduction* newsFor(int i,int j) const {
    for(auto& row:introductions){
        if(row.observer!=i || row.source>=0 || !member(row.visitor)) continue;
        auto* known=account(j,row.visitor);
        if(!known || (!known->verified() && row.verified())) return &row;
        if(known->source<0 || known->verified()!=row.verified()) continue;
        if((row.corrected && !known->corrected) ||
           (row.observed>known->observed && row.corrected==known->corrected &&
           (known->claim!=row.claim || known->standing!=row.standing))) return &row;
    }
    return nullptr;
}
static bool contactVerb(const std::string& verb){
    return verb=="welcome-visitor" || verb=="question-visitor" || verb=="claim-local" ||
        verb=="check-membership" || verb=="report-visitor";
}
bool contactChoice(int i,int j,const std::string& verb) const {
    if(!localContacts() || !canDiscussUse(i,j)) return false;
    if(sameCamp(i,j)) return verb=="report-visitor" && newsFor(i,j);
    auto* prior=account(i,j);
    if(verb=="claim-local") return !prior && !account(j,i);
    if(verb=="check-membership") return prior && prior->source<0 && !prior->verified() && voucher(i,j)>=0;
    if(verb=="question-visitor") return !prior || (!prior->verified() && prior->response!=2);
    return verb=="welcome-visitor" && (!prior || prior->response!=1) &&
        (!councilFor(i).charter.form || (prior && prior->verified()));
}
bool discussVisitor(int i,int j,const std::string& verb){
    if(!contactChoice(i,j,verb)) return false;
    if(verb=="report-visitor"){
        auto report=*newsFor(i,j);
        report.observer=j;
        // A report can correct a belief, never erase a personal meeting.
        if(auto* prior=account(j,report.visitor);prior && prior->source<0){
            report.source=-1;
            report.response=prior->response;
            report.standing=prior->standing;
            report.called=prior->called;
            report.corrected|=prior->claim!=campOf(report.visitor);
        }else{
            report.source=i;
            report.response=0;
        }
        learnContact(std::move(report));
    }else if(verb=="check-membership"){
        auto row=*account(i,j);
        row.witness=voucher(i,j);
        row.observed=time;
        row.corrected|=row.claim!=campOf(j);
        learnContact(std::move(row));
    }else{
        bool bluff=verb=="claim-local";
        introduce(i,j,bluff?0:verb=="welcome-visitor"?1:2);
        introduce(j,i,0,bluff);
    }
    signalDecision(j);
    logEvent(i,Strategy,verb,j);
    return true;
}
bool tryOfflineContact(int i){
    if(!localContacts() || controlled[i] || talking() || scheduled(i) || awaitingAnswer(i) || inbox[i].sender>=0) return false;
    for(int j=0;j<size();++j){
        if(controlled[j] || scheduled(j) || awaitingAnswer(j) || inbox[j].sender>=0 || !canDiscussUse(i,j)) continue;
        auto* row=account(i,j);
        std::string verb;
        if(sameCamp(i,j)){
            if(introductions.empty() || !newsFor(i,j)) continue;
            verb="report-visitor";
        }else if(!row || !row->response){
            verb=welcomeVisitor(i,j)?"welcome-visitor":"question-visitor";
        }else if(!row->verified() && voucher(i,j)>=0) verb="check-membership";
        else continue;
        if(!discussVisitor(i,j,verb)) continue;
        people[i].reason=verb;
        people[i].job={79,-1,0,4};
        return true;
    }
    return false;
}
