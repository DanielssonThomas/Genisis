// Private memories are facts for the resident's own next decision. The
// inspector also retains a reflection with the actual change in trust.
bool replayBeforeDissent=false;
bool refuseSurvey(int i,int planner){
    if(replayBeforeDissent) return false;
    auto& p=people[i];
    std::string words;
    if(urgentCare(i)) words="I refuse the survey. "+people[p.helped].name+" needs urgent care.";
    else if(i!=planner && p.ties[planner].trust<-.2)
        words="I refuse the survey. I distrust "+people[planner].name+".";
    else return false;
    note(i,words);
    logEvent(i,Refused,words,planner);
    recordReflection(i,"Survey",words);
    return true;
}
void witnessReview(int speaker,int reviewedPower,int target,int planner,bool revoked){
    auto& board=councilFor(speaker);
    bool hasSurveyPlanner=planner>=0;
    int responsible=target>=0?target:hasSurveyPlanner?planner:speaker;
    std::string outcome=std::string(Charter::label(reviewedPower))+(revoked?" revoked":" upheld");
    if(hasSurveyPlanner){
        if(reviewedPower==Charter::Stock) outcome+=revoked?" / no new markers":" / marker grant stands";
        else outcome+=board.groupPlan.civic?" / survey continues":" / survey cancelled";
    }
    for(int j=0;j<size();++j){
        if(!adult(j) || !sameCamp(j,speaker) || people[j].collapse || !hears(j,speaker)) continue;
        auto& p=people[j];
        int delta=0;
        if(j!=responsible && (target>=0 || hasSurveyPlanner)){
            auto& tie=p.ties[responsible];
            int before=trustPoints(tie.trust);
            tie.trust=std::clamp(tie.trust+(revoked?-.25:.1),-.5,.5);
            delta=trustPoints(tie.trust)-before;
        }
        std::string reply=outcome;
        if(delta) reply+=" / "+people[responsible].name+" trust "+(delta>0?"+":"")+std::to_string(delta);
        note(j,reply);
        recordReflection(j,"Challenge vote",reply,responsible,delta,outcome);
    }
}

// Field experience includes observed misses and reports the listener accepted.
// Only the fireside warning has a deadline.
static constexpr int reportLife=120;
bool heardGame(int i) const {
    return people[i].gameReport>=0 && time-people[i].gameReport<reportLife;
}
bool limitActive(int i) const {
    auto& board=councilFor(i);
    auto& limit=board.gameLimit;
    return time<limit.until && mandate(campOf(i),limit,limit.workVotes,Charter::Work,true);
}
bool validLimit(int c) const {
    auto& board=council(c);
    auto& limit=board.gameLimit;
    int votes=0;
    for(int i=0;i<size();++i) if(limit.workVotes.contains(i)){
        if(campOf(i)!=c || !limit.witnesses.contains(i)) return false;
        ++votes;
    }
    if(!limit.voters) return !votes && !limit.yes && !limit.until && !limit.duration && !limit.witnesses;
    if(limit.duration!=reportLife && limit.duration!=reportLife/2) return false;
    return limit.yes==votes && votes<=limit.voters && limit.voters<=campSize(c) &&
        (board.charter.form!=Charter::Council || limit.voters<=3) &&
        (board.charter.form<Charter::Nominee || limit.voters==1) &&
        (!limit.voters || board.charter.form) && limit.until>=0 &&
        (!limit.until || (board.charter.work && limit.until<=board.charter.workUntil &&
         limit.until>time && limit.until-time<=limit.duration &&
         mandate(c,limit,limit.workVotes,Charter::Work,false)));
}
bool discussGame(int i,int motion,int duration){
    if(!fireside || !adult(i) || talking() || tactical() || !people[i].consent || people[i].collapse) return false;
    auto& board=councilFor(i);
    auto& law=board.charter;
    if(motion==Charter::GameReport){
        if(people[i].poorHunts<2){
            note(i,"I have no evidence of poor hunting returns.");
            return true;
        }
        for(int j=0;j<size();++j){
            if(!member(j) || !sameCamp(i,j) || !hears(j,i) || people[j].collapse) continue;
            people[j].gameReport=time;
            people[j].remember(people[i].name+" reports poor hunting returns");
        }
        note(i,"Game has been hard to catch. Let the hares breed.");
        logEvent(i,Strategy,people[i].last);
        return true;
    }
    if(!heardGame(i) || !civicPower(i,Charter::Work) || board.gameLimit.until>time) return false;
    CampCouncil::HuntingVote vote;
    vote.duration=duration;
    for(int j=0;j<size();++j){
        if(!adult(j) || !sameCamp(i,j) || (law.form!=Charter::Assembly && !law.seated(j))) continue;
        ++vote.voters;
        if(!hears(i,j) || !civicPower(j,Charter::Work) || !heardGame(j) || !civicSupport(j,i,Charter::Work,0) ||
           people[j].hunger>=(duration==reportLife?.55:.73)) continue;
        vote.workVotes.add(j);
        ++vote.yes;
    }
    bool passed=vote.passed(law.form==Charter::Council && law.unanimous,vote.yes);
    if(passed) vote.until=time+std::min(duration,law.workUntil-time);
    for(int j=0;j<size();++j){
        if(!member(j) || !sameCamp(i,j) || !hears(i,j) || people[j].collapse) continue;
        vote.witnesses.add(j);
        people[j].remember(passed?"We voted to rest the snares.":"The snare proposal failed.");
    }
    board.gameLimit=vote;
    note(i,std::string(passed?"Rest snares approved / ":"Rest snares rejected / ")+
        std::to_string(vote.yes)+" of "+std::to_string(vote.voters));
    logEvent(i,Strategy,people[i].last);
    return true;
}
bool heardLimit(int i) const {
    return councilFor(i).gameLimit.witnesses.contains(i) && limitActive(i);
}
bool spareHare(int i) const {
    const auto& p=people[i];
    return !replayBeforeDissent && p.consent && p.hunger<.73 &&
        (heardLimit(i) || (heardGame(i) && p.giving+p.social>=.55));
}
// Explain the actual choice only once, after the encounter is validated.
void explainSnare(int i,bool snared){
    if(replayBeforeDissent) return;
    if(heardLimit(i)){
        if(!snared) note(i,"I will honour the snare vote.");
        else{
            note(i,people[i].hunger>=.73?"I am too hungry to follow the snare limit.":"I reject the snare limit.");
            logEvent(i,Refused,people[i].last);
        }
    }else if(!snared && spareHare(i)) note(i,"I heard about poor returns. Let the hares recover.");
}
