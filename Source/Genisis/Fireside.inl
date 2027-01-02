// A conversation owns the floor until the last line has been displayed.
// Tasks and reservations remain intact while the simulation clock is stopped.
struct Line {
    int at=0,session=0,actor=0,other=-1,tone=0;
    std::string choice,words;
    ActorSet audience;
    int proposal=0,ballot=0;
    int replyTo=0; // one-based transcript ID, zero for a new topic
};
std::vector<Line> transcript;
bool fireside=false;
ActorSet finishedSpeaking;
bool finishedTurn(int i) const {return finishedSpeaking.contains(i);}
int session=0,turn=0,turns=0,initiator=-1,listener=-1,third=-1,hold=0;
std::vector<int> stimulusUntil{};
std::vector<int> warned{},cooldown{},intentUntil{};
std::vector<Point> destination{};
bool talking() const {return turns>0 || hold>0;}
bool participant(int i) const {
    if(!adult(i)) return false;
    return listener<0?campOf(i)==meetingCamp:i==initiator || i==listener || i==third || visitors.contains(i);
}
#include "Delegation.inl"
int addressed() const {
    if(transcript.empty() || transcript.back().session!=session) return -1;
    auto& line=transcript.back();
    auto eligible=[&](int k){
        return k!=line.actor && (line.audience.contains(k)) && participant(k) && hears(line.actor,k)
            && (listener>=0 || !workPlan[k] || (extraReplies<2 && contributions(k)<2));
    };
    // A one-to-one invitation already has a target, even without an @ tag.
    if(line.choice=="ask" && listener>=0 && eligible(listener)) return listener;
    auto directed=[&](size_t afterName){
        auto tail=line.words.substr(afterName);
        auto stop=tail.find_first_of(".!?");
        // A lead-in can precede the actual question. Don't attribute a later tag's question to this name.
        auto question=tail.find('?');
        if(question!=std::string::npos && question<tail.find('@')) return true;
        auto clause=foldedSpeech(tail.substr(0,stop));
        auto first=clause.find_first_not_of("},:;-");
        if(first==std::string::npos) return false;
        clause.erase(0,first);
        if(clause.find("goodcall")!=std::string::npos || clause.starts_with("thanks") ||
           clause.starts_with("you'vegot") || clause.starts_with("welldone")) return false;
        for(auto verb:{"please","take","scout","gather","help","find","bring","get","lookfor","idisagree","canyou","couldyou","wouldyou","willyou"})
            if(clause.starts_with(verb)) return true;
        return line.proposal!=0;
    };
    for(auto at=line.words.find('@');at!=std::string::npos;at=line.words.find('@',at+1)){
        auto startName=line.words.find_first_not_of(" {",at+1);
        if(startName==std::string::npos) break;
        auto endName=line.words.find_first_of(" },.!?:;-",startName);
        auto name=line.words.substr(startName,endName-startName);
        auto lower=[](unsigned char ch){return ch>='A' && ch<='Z'?ch+32:int(ch);};
        for(int k=0;k<size();k++){
            if(!eligible(k)) continue;
            auto& candidate=people[k].name;
            if(directed(startName+name.size()) && std::equal(name.begin(),name.end(),candidate.begin(),candidate.end(),
                [&](char a,char b){return lower(a)==lower(b);})) return ambiguousName(k)?-1:k;
        }
    }
    for(int k=0;k<size();k++) if(eligible(k)){
        auto& name=people[k].name;
        if(((line.words.starts_with(name+",") || line.words.starts_with(name+"!") ||
            line.words.starts_with(name+":")) && directed(name.size())) || line.words.ends_with(", "+name+"?")) return ambiguousName(k)?-1:k;
    }
    if(listener>=0 && line.words.find('?')!=std::string::npos){
        if(line.replyTo && eligible(transcript[line.replyTo-1].actor)) return transcript[line.replyTo-1].actor;
        if(line.other>=0 && eligible(line.other)) return line.other;
    }

    return -1;
}
int contributions(int i) const {
    int count=0;
    for(auto it=transcript.rbegin();it!=transcript.rend() && it->session==session;++it)
        count+=it->actor==i;
    return count;
}
bool introducing(int i) const {return listener<0 && contributions(i)==0;}
int speaker() const {
    if(!turns || hold) return -1;
    if(exchange) return goalSpeaker();
    if(int direct=addressed();direct>=0 && !finishedTurn(direct)) return direct;
    if(listener>=0 && turn==1 && !finishedTurn(listener)) return listener;
    // Draw once per floor change, independently of polling frequency and other RNGs.
    std::vector<int> pool(size());
    int count=0,best=2147483647;
    for(int k=0;k<size();k++){
        if(!participant(k) || finishedTurn(k)) continue;
        int score=contributions(k)*2+int(turn && transcript.back().actor==k);
        if(score<best){best=score;count=0;}
        if(score==best) pool[count++]=k;
    }
    std::mt19937 draw(seed+session*137u+turn*997u);
    return count?pool[draw()%count]:-1;
}
bool hears(int i,int j) const {
    if(listener<0 && talking() && !sameCamp(i,j)) return false;
    return people[i].pos.distance(people[j].pos)<=(listener<0 && talking()?6.:3.);
}
bool openSite(int i,Point point) const {
    if(!reachable(point)||flooded(point)||point.distance({})<4) return false;
    for(int j=0;j<size();j++) if(i!=j && people[j].site.distance(point)<4.5) return false;
    for(auto node:resources) if(node.distance(point)<3) return false;
    for(auto& tree:trees) if(tree.pos.distance(point)<2.6) return false;
    bool empty=true;
    nearbyTrunks(point,2.7,[&](Point spot){if(spot.distance(point)<2.7) empty=false;});
    if(!empty) return false;
    return true;
}
void settle(int requestedCamps=1){
    partitionCamps(requestedCamps);
    fireside=true;
    stockWilds();
    for(auto& tree:trees) for(int c=0;c<campCount();++c)
        if(tree.pos.distance(meetingCenter(c))<5) tree.pos.x+=10;
    rebuild();
    for(auto& p:people) p.site={};
    std::array<int,3> placed{};
    for(int i=0;i<size();i++){
        auto& p=people[i];
        int c=campOf(i),seat=placed[c]++,count=campSize(c);
        auto center=meetingCenter(c);
        int inner=count>19?11:0;
        double angle=6.28318530718*(seat<inner?double(seat)/inner:double(seat-inner)/(count-inner));
        double radius=seat<inner?1.55:count>12?2.95:2.;
        p.pos={radius*cos(angle),radius*sin(angle)};
        facing[i]=atan2(-p.pos.y,-p.pos.x);
        if(campCount()>1){
            p.pos.x+=center.x;
            p.pos.y+=center.y;
        }
        p.goal.clear();
        // Survey a visible candidate. Only a later, feasible decision can bind it.
        auto preview=survey(i,true);
        if(!preview.project.claimed()){
            double heading=facing[i];
            facing[i]+=3.14159265359;
            auto other=survey(i,true);
            if(other.project.claimed() || !preview.location.distance({})) preview=other;
            facing[i]=heading;
        }
        p.site=preview.location;
        observe(p);
    }
    for(int i=0;i<size();i++) tickStart[i]=people[i].pos;
    if(size()>1) openMeeting(0);
}
Point waypoint(int i,int k) const {
    double angle=k*.7853981633974483;
    auto pos=people[i].pos;
    return {pos.x+9*cos(angle),pos.y+9*sin(angle)};
}
bool canChat(int i,int j) const {
    if(j<0 || j>=size()) return false;
    // Either participant can be deciding what to do next while their
    // hands are still on the fitting. Finish the turn before speaking.
    if(!passages.empty() && (threshold(i)>=0 || threshold(j)>=0)) return false;
    auto& q=people[j];
    return adult(i) && adult(j) && fireside && trips[i].guide<0 && trips[j].guide<0 && i!=j && time>=cooldown[i] && time>=cooldown[j] &&
        people[i].consent && q.consent && !q.collapse && q.partner<0 && q.job.type<0 &&
        q.task!=Sleep && !urgent(q) && !awaitingAnswer(j) && inbox[j].sender<0 &&
        people[i].pos.distance(q.pos)<=3;
}
int guestFor(int i,int j) const {
    for(int k=0;k<size();k++) if(k!=j && canChat(i,k) && hears(j,k)) return k;
    return -1;
}
// Six public contributions, plus a final answer if the last line asks for one.
static constexpr int chatBudget=6;
void closeChat(const std::string& reason){
    if(listener<0) return;
    for(int k=0;k<size();++k) if(participant(k)){
        finishedSpeaking.add(k);
        cooldown[k]=std::max(cooldown[k],time+90);
    }
    approaching=0;
    turns=0;
    logEvent(initiator,Cooperation,reason,listener);
}
bool repeatedPoint(int i,const std::string& words) const {
    auto keys=terms(words);
    for(auto it=transcript.rbegin();it!=transcript.rend() && it->session==session;++it){
        if(it->actor!=i) continue;
        if(foldedSpeech(it->words)==foldedSpeech(words)) return true;
        auto old=terms(it->words);
        int common=0;
        for(auto& key:keys) common+=int(old.count(key));
        if(common>=4 && common*2>=int(std::min(keys.size(),old.size()))) return true;
    }
    return false;
}
static std::string spokenLandmarks(std::string words){
    std::string lower=words;
    for(char& ch:lower) if(ch>='A' && ch<='Z') ch+=32;
    for(auto label:{"tree","wood","trunk"}){
        size_t at=0;
        while((at=lower.find(label,at))!=std::string::npos){
            at+=std::string(label).size();
            auto hash=lower.find_first_not_of(" ",at);
            if(hash==std::string::npos || lower[hash]!='#') continue;
            auto digits=lower.find_first_not_of(" ",hash+1);
            if(digits==std::string::npos || lower[digits]<'0' || lower[digits]>'9') continue;
            auto after=lower.find_first_not_of("0123456789",digits);
            words.erase(at,after-at);
            lower.erase(at,after-at);
        }
    }
    return words;
}
void speak(int i,const Choice& c,std::string words,int proposal=0){
    words=spokenLandmarks(words);
    if(workCode(words)) words=c.action.starts_with("ask")?"Can we talk?":"I'm not sure.";
    if(c.action=="ask" || c.action=="ask-group"){
        visitors=approaching=noticed=0;
        initiator=i;listener=c.target-1;turn=0;finishedSpeaking=0;++session;
        third=-1;
        if(c.action=="ask-group"){
            third=guestFor(i,listener);
            if(third>=0) cooldown[third]=time+55;
        }
        cooldown[initiator]=cooldown[listener]=time+55;
    }
    else if(!exchange && listener>=0 && repeatedPoint(i,words)){
        closeChat("Discussion ended / repeated point");
        return;
    }
    int j=listener<0?-1:i==initiator?listener:initiator;
    int tone=(c.action=="join" || c.action=="trust")?1:(c.action=="disagree" || c.action=="dislike")?-1:0;
    int reply=!exchange && addressed()==i?int(transcript.size()):c.action.starts_with("ask")?0:c.target;
    ActorSet heard;
    for(int k=0;k<size();k++) if(participant(k) && hears(i,k)) heard.add(k);
    transcript.push_back({time,session,i,j,tone,c.action,words,heard,proposal,listener<0?ballots[i]:0,reply});
    auto text=people[i].name+" ("+c.action+"): "+words;
    if(listener<0 && ballots[i]) text+=" / "+endorsement(ballots[i]);
    for(int k=0;k<size();k++) if(heard.contains(k)){
        if(k!=i && listener>=0) introduce(k,i);
        people[k].remember(text);
        if(k!=i){
            auto& tie=people[k].ties[i];
            int previousTrust=trustPoints(tie.trust);
            tie.trust=std::clamp(tie.trust+.04*tone,-1.,1.);
            if(tone) recordReflection(k,"Discussion","",i,trustPoints(tie.trust)-previousTrust,
                people[i].name+(tone>0?" agreed to help.":" disagreed."),int(transcript.size()));
            if(tone<0) tie.anger=std::min(1.,tie.anger+.05);
        }
    }
    logEvent(i,tone<0?Refused:Cooperation,text,j);
    ++turn;
    hold=std::clamp(2+int(words.size()/25),3,6);
    if(exchange) return;
    if(c.action=="finish") finishedSpeaking.add(i);
    int direct=addressed();
    if(listener>=0 && turn>=chatBudget){
        if(turn>chatBudget || direct<0){
            closeChat("Discussion ended / returning to tasks");
            return;
        }
        // Only the requested answer remains. Visitors cannot extend the exchange.
        for(int k=0;k<size();++k) if(participant(k)) finishedSpeaking.add(k);
        approaching=0;
    }
    if(direct>=0) finishedSpeaking.remove(direct);
    turns=0;
    for(int k=0;k<size();k++) if(participant(k) && !finishedTurn(k)) ++turns;
    if(!turns){
        if(listener>=0) closeChat("Discussion closed by participants");
        else logEvent(i,Cooperation,"Discussion closed by participants");
    }
}
void standDown(int i){
    finishedSpeaking.add(i);
    turns=0;
    for(int k=0;k<size();k++) if(participant(k) && !finishedTurn(k)) ++turns;
    if(!turns && listener>=0) closeChat("Discussion ended");
    else logEvent(i,Cooperation,turns?"listens quietly":"discussion ended",initiator);
}
void conversationStep(){
    if(hold){if(listener>=0) approachDiscussion();--hold;return;}
    int i=speaker();
    if(i<0 || (controlled[i] && !fallback[i])) return;
    auto& p=people[i];
    if(listener<0){
        int sponsor=-1;
        int requested=proposedJob(i,&sponsor);
        int job=!turn?1:requested && p.social>.48?requested:1+int((seed+i*3u)%4);
        if(job==1 && restrictedWork(i)) job=2;
        const char* lines[]={"","I'll collect wood for shelter.","I'll search for water.","I'll look for food.","I'll scout the area."};
        // Rules can endorse a concrete offer they heard and freely adopted.
        // Silent fallback and historical tapes keep their original abstention.
        int vote=0;
        if(!replayBeforePlans && !controlled[i] && p.consent && sponsor>=0 && requested==job &&
           p.social>.48 && p.giving>=.55 && p.ties[sponsor].anger<.15 && p.assist(sponsor)>1.2) vote=sponsor+1;
        if(controlled[i]) delegateWork(i,job,0,0,"",0);
        else if(addressed()==i){
            auto& asker=people[transcript.back().actor];
            auto reply=asker.name+", "+(requested && requested==job?"yes, ":"here's my plan. ")+lines[job];
            delegateWork(i,job,vote,0,reply);
        }
        else delegateWork(i,job,vote,0,turn?lines[job]:"Could we all gather wood for houses?",turn?0:1);
        decision(i,controlled[i]?"Fallback":"Rules",duty(job));
        return;
    }
    if(exchange){
        auto optionsHere=responses(i);
        auto response=p.social>.32?optionsHere.back():optionsHere.front();
        const std::string silent;
        if(controlled[i]) response={"refuse",0};
        resolveExchange(i,response,controlled[i]?&silent:nullptr);
        decision(i,controlled[i]?"Fallback":"Rules",response.action);
        return;
    }
    bool intro=introducing(i);
    bool yes=p.social>.48;
    std::string action=intro?"say":yes?"join":"disagree";
    std::string words;
    if(addressed()==i){
        auto question=terms(transcript.back().words);
        if(question.count("wood") || question.count("timber") || question.count("trees")){
            int source=nearestWood(i);
            if(source<0) words="I don't see any usable wood nearby.";
            else {
                auto pos=trees[source].pos;
                words="I see usable wood about "+std::to_string(int(p.pos.distance(pos)+.5))+" metres "+
                    (std::abs(pos.x-p.pos.x)>std::abs(pos.y-p.pos.y)?(pos.x>p.pos.x?"east":"west"):(pos.y>p.pos.y?"south":"north"))+" of me.";
            }
        } else words=yes?"Yes, I can help.":"Sorry, I have other plans.";
        action="reply";
    } else if(listener>=0){
        auto& prior=transcript.back();
        if(turn==1) words=yes?"Sure. What do you need?":"I'm busy. Can this wait?";
        else if(turn==2){
            action="reply";
            words=prior.tone<0?"Of course. Let's catch up later.":p.thirst>p.hunger?"Can we find water together?":"Could you help me look for something to eat?";
        } else words=yes?"I'll come along when I'm done here.":"Sorry, I have plans of my own.";
    }
    // The offline policy signs off when satisfied. A sociable participant
    // can ask a follow-up before leaving, while a question takes priority.
    if(!intro && addressed()!=i){
        bool curious=p.social>.67 && contributions(i)==1 && people[transcript.back().actor].id!=p.id;
        if(curious){
            action="say";
            words=p.thirst>p.hunger?"Has anyone seen fresh water nearby?":"What should we do if someone needs help?";
        } else if(contributions(i)>0 || !yes){
            action="finish";
            words=yes?"That works for me. I'll get started.":"I'll make my own plans. See you later.";
        }
    }
    int parent=intro || action=="say" || transcript.back().actor==i?0:int(transcript.size());
    if(redundant(i,words,parent) && addressed()!=i){standDown(i);return;}
    speak(i,{action,parent},words);
    decision(i,controlled[i]?"Fallback":"Rules",action);
}
bool chanceEncounter(){
    if(!fireside || !time || time%37 || size()<2) return false;
    for(int n=0;n<size();n++){
        int i=(time/37+n)%size();
        if(controlled[i] || people[i].task!=Think || people[i].social<.45 || !boundary(i) || inbox[i].sender>=0) continue;
        for(int j=0;j<size();j++) if(canChat(i,j)){
            openExchange(i,{people[i].thirst>people[i].hunger?"query-water":"query-wood",j+1});
            return true;
        }
    }
    return false;
}
void signalDecision(int i){
    if(fireside && time>=warned[i] && people[i].task!=Think)
        stimulusUntil[i]=time+6;
}
bool lowReserves(const Person& p) const {
    return std::max({p.thirst,p.hunger,p.tired})>=.73;
}
bool reconsider(int i) const {
    auto& p=people[i];
    return fireside && time>=warned[i] && !urgent(p) && p.partner<0 && p.job.type<0 &&
        (p.task==Gather || p.task==Deliver || p.task==Walk || p.task==Build || p.task==Study) &&
        (stimulusUntil[i]>time || lowReserves(p));
}
