// Count completed responsibilities in the participants' own camp. The
// opening division of work and raw population never count towards readiness.
bool replayBeforeCharters=false;
void civicDuty(int camp){
    auto& law=council(camp).charter;
    if(replayBeforeCharters || law.duties>=2) return;
    if(!law.duties){
        law.firstDuty=time;
        law.duties=1;
    }else if(time-law.firstDuty>=60) law.duties=2;
}
bool charterReady(int camp) const {return council(camp).charter.duties>=2;}
bool civicPower(int i,int power) const {
    if(!adult(i)) return false;
    auto& law=councilFor(i).charter;
    if(!law.form || law.suspended(power)) return false;
    if((power==Charter::Work && time>=law.workUntil) || (power==Charter::Stock && time>=law.stockUntil)) return false;
    if(power!=Charter::Work && power!=Charter::Stock) return false;
    if((power==Charter::Work && !law.work) || (power==Charter::Stock && !law.stock)) return false;
    return law.form==Charter::Assembly || (law.seated(i) &&
        !(law.suspended(Charter::Appoint) && law.target==i));
}
bool civicSupport(int i,int actor,int motion,int rules) const {
    auto& p=people[i];
    if(!p.consent || p.collapse) return false;
    auto& law=councilFor(i).charter;
    auto& relation=p.ties[actor];
    double confidence=p.trust+relation.trust+relation.thanks-relation.anger;
    switch(motion){
        case Charter::Assembly: return p.giving+p.social>=.55;
        case Charter::Council: return p.trust+p.social>=(rules&1?.85:.65);
        case Charter::Nominee: return confidence>=.35;
        case Charter::Crown: return confidence>=.5 && (p.giving>=.4 || ballots[i]==size()+actor+1);
        case Charter::Appoint:
            return people[actor].consent && !people[actor].collapse &&
                (actor==i || confidence>=(law.form==Charter::Council?.3:.4));
        case Charter::Work: return p.social+p.trust>=.5;
        case Charter::Stock: return p.giving+p.trust>=.7;
        case Charter::Resolve:
            if(law.dispute==Charter::Appoint){
                auto& link=p.ties[law.target];
                return !people[law.target].consent || p.trust+link.trust+link.thanks-link.anger<.3;
            }
            return law.dispute==Charter::Work?p.social+p.trust<.5:p.giving+p.trust<.7;
        default: return false;
    }
}
// The observer requests a question, never a result. Only binding decisions
// use this ballot. A single resident can put an existing grant under review.
bool convene(int actor,int motion,int rules=0,int officer=-1){
    if(motion>=Charter::Cooperate && motion<=Charter::Recognize)
        return !rules && askAssociation(actor,officer,motion);
    if(motion==Charter::GameReport && !rules && officer==-1) return discussGame(actor,motion,0);
    if(motion==Charter::HuntLimit && officer==-1 && (rules==0 || rules==1))
        return discussGame(actor,motion,rules?reportLife/2:reportLife);
    if(motion==Charter::Pledge && !rules) return pledgeMarker(actor,officer);
    if(motion==Charter::SurveyVote && officer==-1) return approveSurvey(actor,rules);
    if(!member(actor) || !fireside || talking() || tactical() || motion<Charter::Assembly || motion>Charter::Resolve ||
       rules<0 || rules>3 || (motion>Charter::Crown && rules)) return false;
    int camp=campOf(actor);
    auto& law=council(camp).charter;
    if(!charterReady(camp) || (motion!=Charter::Recall && officer!=-1)) return false;
    if(motion>=Charter::ContestWork && motion<=Charter::Recall){
        if(law.dispute || (motion==Charter::ContestWork && !law.work) ||
           (motion==Charter::ContestStock && !law.stock) ||
           (motion==Charter::Recall && !law.seated(officer))) return false;
        law.dispute=motion==Charter::Recall?Charter::Appoint:motion==Charter::ContestWork?Charter::Work:Charter::Stock;
        if(motion==Charter::Recall) law.target=officer;
        refreshSurvey(camp);
        auto& board=council(camp);
        if(!replayBeforeDissent && board.groupPlan.civic){
            int chair=board.groupPlan.planner-1;
            bool halted=!civicPower(chair,Charter::Work) || !surveyMandate(camp,Charter::Work);
            bool held=board.trailSurvey.reserved && (!civicPower(chair,Charter::Stock) || !surveyMandate(camp,Charter::Stock));
            logEvent(actor,Strategy,halted?"Survey on hold pending vote":held?"Marker on hold pending vote":
                "Survey continues pending vote",officer);
        }
        std::string action=Charter::label(motion);
        if(officer>=0) action+=" / "+people[officer].name;
        logEvent(actor,Strategy,action+(law.pause?" / suspended":" / continues"),officer);
        return true;
    }
    if((motion==Charter::Work || motion==Charter::Stock) && time>std::numeric_limits<int>::max()-Charter::term) return false;
    if(!adult(actor) || (motion<=Charter::Crown)==bool(law.form) ||
       (motion==Charter::Resolve && !law.dispute) ||
       (motion==Charter::Work && law.work) || (motion==Charter::Stock && law.stock)) return false;
    if(motion==Charter::Appoint && (law.form==Charter::Assembly || law.seated(actor) ||
       law.officers.size()>=(law.form==Charter::Council?3u:1u))) return false;
    law.question=motion;
    law.enrolled=law.yes=0;
    for(int i=0;i<size();++i) if(adult(i) && campOf(i)==camp){
        ++law.enrolled;
        if(civicSupport(i,actor,motion,rules)) ++law.yes;
    }
    bool passed=law.yes>law.enrolled/2;
    int reviewedGrant=motion==Charter::Resolve?law.dispute:0;
    int target=law.target;
    int planner=council(camp).groupPlan.civic?council(camp).groupPlan.planner-1:-1;
    if(motion==Charter::Resolve){
        if(passed){
            if(law.dispute==Charter::Work){law.work=false;law.workUntil=0;}
            if(law.dispute==Charter::Stock){law.stock=false;law.stockUntil=0;}
            if(law.dispute==Charter::Appoint) std::erase(law.officers,law.target);
        }
        law.dispute=0;
        law.target=-1;
    }else if(passed){
        if(motion<=Charter::Crown){
            law.form=motion;
            law.unanimous=bool(rules&1);
            law.pause=bool(rules&2);
        }else if(motion==Charter::Appoint) law.officers.push_back(actor);
        else if(motion==Charter::Work){law.work=true;law.workUntil=time+Charter::term;}
        else if(motion==Charter::Stock){law.stock=true;law.stockUntil=time+Charter::term;}
    }
    refreshSurvey(camp);
    if(reviewedGrant && !replayBeforeDissent) witnessReview(actor,reviewedGrant,target,planner,passed);
    std::string result=Charter::label(motion);
    if(reviewedGrant && !replayBeforeDissent) result+=passed?" / revoked":" / upheld";
    if(reviewedGrant) result+=" / "+std::string(Charter::label(reviewedGrant));
    if(target>=0) result+=" / "+people[target].name;
    logEvent(actor,Strategy,result+(passed?" passed / ":" failed / ")+
        std::to_string(law.yes)+" of "+std::to_string(law.enrolled),target);
    return true;
}
void leaveOffice(int i){
    auto& law=councilFor(i).charter;
    std::erase(law.officers,i);
    if(law.target==i){
        law.dispute=0;
        law.target=-1;
    }
}
bool validCharter(int camp) const {
    auto& law=council(camp).charter;
    auto validTerm=[&](bool active,int endTime){
        return active?endTime>time && endTime-time<=Charter::term:endTime==0;
    };
    if(!validTerm(law.work,law.workUntil) || !validTerm(law.stock,law.stockUntil)) return false;
    if(law.duties<0 || law.duties>2 || (law.duties?law.firstDuty<0:law.firstDuty!=-1) ||
       law.firstDuty>time || (law.duties==2 && time-law.firstDuty<60) ||
       law.form<0 || law.form>Charter::Crown ||
       law.question<0 || law.question>Charter::Resolve || law.yes<0 || law.yes>law.enrolled ||
       law.enrolled<0 || law.enrolled>campSize(camp) || (law.question && !charterReady(camp)) ||
       (law.form && !law.question) || (law.question && !law.enrolled) ||
       (law.question && law.question<=Charter::Crown &&
          law.form!=(law.yes>law.enrolled/2?law.question:0)) || (!law.form && (law.work || law.stock || law.pause || law.unanimous ||
          !law.officers.empty() || law.dispute)) ||
       (law.dispute && (law.dispute<Charter::Appoint || law.dispute>Charter::Stock)) ||
       (law.dispute==Charter::Work && !law.work) || (law.dispute==Charter::Stock && !law.stock) ||
       (law.dispute==Charter::Appoint?!law.seated(law.target):law.target!=-1) ||
       (law.form==Charter::Assembly && !law.officers.empty()) ||
       (law.form!=Charter::Council && law.officers.size()>1)) return false;
    std::set<int> unique;
    for(int i:law.officers) if(!adult(i) || campOf(i)!=camp || !unique.insert(i).second) return false;
    return true;
}
