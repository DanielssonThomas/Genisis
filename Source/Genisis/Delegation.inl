// One commitment per settler. A directed follow-up can revise it.
std::vector<int> workPlan{},ballots{};
int extraReplies=0;
#include "Plans/Assignments.inl"
static const char* duty(int job){
    constexpr const char* labels[]={"undecided","wood for houses","water","food","scouting"};
    return labels[job];
}
std::string endorsement(int ballot) const {
    if(!ballot) return "";
    int candidate=(ballot-1)%size();
    return std::string(ballot<=size()?"Vote for ":ballot<=2*size()?"Crown ":"Claim leadership: ")+people[candidate].name;
}
void startWork(){
    std::vector<int> support(size()),royal(size()),claims(size());
    for(int k=0;k<size();++k){
        if(!participant(k)) continue;
        int vote=ballots[k];
        if(vote){
            int nominee=(vote-1)%size();
            ++support[nominee];
            if(vote>2*size()) ++claims[nominee];
            else if(vote>size()) ++royal[nominee];
        }
        auto& p=people[k];
        observe(p);
        int job=workPlan[k];
        p.goal=duty(job);
        p.reason="Delegate work / "+p.goal;
        p.remember(p.reason);
        cooldown[k]=time+55;
        if(job==1 && reserveDelivery(k,nearestWood(k))) p.task=Gather;
        else if(job==2 && p.known[0]) p.task=Drink;
        else if(job==3 && p.known[1]) p.task=Eat;
        else {
            for(int n=0;n<8;n++){
                auto point=waypoint(k,(k+n)%8);
                if(reachable(point) && !flooded(point)){destination[k]=point;p.task=Walk;break;}
            }
        }
    }
    auto& board=council(meetingCamp);
    int winner=int(std::max_element(support.begin(),support.end())-support.begin());
    int votes=support[winner];
    if(votes && std::count(support.begin(),support.end(),votes)==1){
        board.leader=winner;
        board.government=royal[winner]>votes/2?"Monarch":claims[winner] && votes==1?"Self-declared leader":"Elected leader";
    }
    std::string result=board.leader<0?"No leader chosen":board.government+" / "+people[board.leader].name+" ("+std::to_string(votes)+" backing)";
    int witness=board.leader<0?0:board.leader;
    while(campOf(witness)!=meetingCamp) ++witness;
    logEvent(witness,Cooperation,"Delegate work complete / "+result);
    for(auto& p:people) if(!p.departed && campOf(p.id-1)==meetingCamp) p.remember(result);
}
static int suggestion(const std::string& verb){
    return verb=="propose-wood"?1:verb=="propose-water"?2:verb=="propose-food"?3:verb=="propose-scout"?4:0;
}
bool meetingReply(int i) const {
    return listener<0 && talking() && addressed()==i;
}
int proposedJob(int i,int* sponsor=nullptr) const {
    if(meetingReply(i)){
        if(sponsor) *sponsor=transcript.back().actor;
        return transcript.back().proposal;
    }
    for(auto line=transcript.rbegin();line!=transcript.rend() && line->session==session;++line){
        if(!line->proposal || line->actor==i || !(line->audience.contains(i))) continue;
        if(line->words.find('@')==std::string::npos || (&*line==&transcript.back() && addressed()==i)){
            if(sponsor) *sponsor=line->actor;
            return line->proposal;
        }
    }
    return 0;
}
static std::string foldedSpeech(const std::string& value){
    std::string lower;
    for(unsigned char c:value) if(c>' ') lower+=char(c>='A' && c<='Z'?c+32:c);
    return lower;
}
static bool workCode(const std::string& value){
    auto lower=foldedSpeech(value);
    for(auto marker:{"delegate:","propose-","myjob=","request=","delegate=","delegate("})
        if(lower.find(marker)!=std::string::npos) return true;
    return false;
}
void delegateWork(int i,int job,int vote,int feeling,std::string words,int proposal=0){
    int parent=meetingReply(i)?int(transcript.size()):0;
    int request=proposedJob(i);
    bool revising=workPlan[i]!=0;
    int match=0;
    for(int n=int(transcript.size());n>0;--n){
        auto& prior=transcript[n-1];
        if(prior.session!=session) break;
        if(prior.actor!=i && (prior.audience.contains(i)) && workPlan[prior.actor]==job &&
            !prior.words.empty() && prior.choice.ends_with(duty(job))){match=n;break;}
    }
    if(revising) ++extraReplies;
    workPlan[i]=job;
    ballots[i]=vote;
    if(feeling){
        int other=std::abs(feeling)-1;
        auto& tie=people[i].ties[other];
        tie.trust=std::clamp(tie.trust+(feeling>0?.12:-.12),-.5,.5);
    }
    bool echo=!parent && match && !revising && !proposal && !words.empty();
    if(!controlled[i] && echo && redundant(i,words,0)) words.clear();
    finishedSpeaking.add(i);
    std::string response=request?(request==job?"Accept / ":"Counter / "):"";
    speak(i,{response+duty(job),parent?parent:echo && !words.empty()?match:0},words,proposal);
    if(words.empty()) hold=0;
    if(vote) logEvent(i,Cooperation,endorsement(vote));
    if(!turns){
        startWork();
        // A silent commitment can finish the meeting before the next step.
        advanceMeeting();
    }
}
