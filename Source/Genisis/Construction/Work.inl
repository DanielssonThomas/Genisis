double aptitude(int i,int stageId) const {
    using namespace Construction;
    auto& p=people[i];
    auto& course=sequence[stageId];
    double score=course.heavy?.014*p.effective()+.006*p.stamina:.016*p.dexterity+.006*p.skill;
    if(course.tool==Tool::Axe) score+=.19*p.tool+.12*p.skills[Timber];
    if(course.tool==Tool::Maul) score+=.21*p.skills[Masonry];
    if(course.tool==Tool::Lash) score+=.23*p.skills[Rope];
    int board=boardFor(p,course);
    if(board>=0 && p.boards()[board]!=Unsorted){
        auto type=p.boards()[board];
        auto& spec=timber(type);
        score+=.16*(spec.quality-.75)-(.08-.05*p.tool)*(spec.hardness-.5);
        score+=type==course.preferred?.04:-.015;
    }
    if(p.guest>=0 && people[p.guest].helped==i && course.heavy) score+=.11;
    return std::clamp(score+.017*std::min(p.project.practice,18)-.19*p.tired-.1*mud,0.,1.4);
}
Construction::Anchor constructionAnchor(int i) const {
    using namespace Construction;
    auto& p=people[i];
    auto& a=p.project;
    if(!a.claimed() || !canAlterProject(i) || p.collapse || talking() ||
       (tactical() && (committedToTurn(i) || !continuousTurnWait())) ||
       p.load || p.partner>=0 || p.pos.distance(a.entry(p.workSite()))>.38) return {};
    const bool upgrade=p.job.type>=100 && p.job.type<100+ItemCount;
    if(upgrade){
        if(!a.safe() || p.work!=180) return {};
    }else if(p.job.type>=0 || p.task!=Build || !ready(p)) return {};
    int work=(p.patching() || upgrade)?p.work:p.progress();
    int k=stage(work);
    auto& c=sequence[k];
    int begin=k?sequence[k-1].end:0;
    // Local front faces of the standing posts in Art/Architecture/Workshop.py.
    // A raised lodge has a taller post, the builder still stands on the ground.
    const bool bough=a.design==Bough;
    Point joint=a.local(p.workSite(),bough?1.09:1.07,bough?1.26:.54);
    bool extra=p.workSite().distance(p.site)>1.;
    bool spacious=extra?a.extension.spacious:a.spacious;
    auto stake=a.stake(extra);
    // The front jamb is within the working reach of the entrance.
    Interiors::Layout layout{extra};
    double jamb=layout.jamb*.01;
    if(spacious) joint=a.local(p.workSite(),(layout.postX()+8)*.01,jamb);
    if(upgrade){
        const auto& item=kit[p.job.type-100];
        double effort=item.fittingSeconds();
        auto implement=p.bronzeAxes && item.wood && p.job.remaining>12?Tool::Axe:Tool::Hands;
        return {true,joint,a.out(),1.05,unit(1-p.job.remaining/effort),effort,k,item.id.c_str(),implement};
    }
    if(k==Occupied){
        double ticks=repairSeconds(p);
        return {true,joint,a.out(),.85,a.mending/ticks,ticks,k,a.needsShore()?"Shore":"Brace",p.bronzeAxes && !replayBeforeMasonry?Tool::Axe:Tool::Hands};
    }
    double done=(work-begin+a.fraction)/(c.end-begin);
    // Stakes and cord mark the low work before the upright is present.
    if(k<Frame) joint=a.local(p.workSite(),stake.x,spacious?jamb:stake.y);
    if(k==Frame && !spacious) joint=a.local(p.workSite(),1.10,.54);
    auto tool=c.tool;
    if(tool==Tool::Axe && !p.bronzeAxes && !p.tool && !p.skills[StoneAxe]) tool=Tool::Hands;
    int passes=k==Drain?drainagePasses(p.workSite(),a,extra):1;
    return {true,joint,a.out(),c.height,done,(c.end-begin)*passes*a.plan().effort,k,c.name,tool};
}
void advanceBuild(int i){
    using namespace Construction;
    auto& p=people[i];
    auto& a=p.project;
    if(!canWork(i,Build) || !canAlterProject(i)){p.task=Think;return;}
    if(!a.claimed()){
        p.work=std::min(180,p.work+1+int(!legacy && p.skill>60 && time%4==0));
        witnessWork(i,p.site,Alter);
    }else{
        if(!ready(p)){p.task=Think;return;}
        if(p.patching()){mend(i);return;}
        int& work=p.extending()?a.extension.work:p.work;
        if(!p.extending() && !stageKit(p)){retireSite(i,false);return;}
        auto k=stage(work);
        auto& course=sequence[k];
        int board=boardFor(p,course);
        if(board>=0 && board!=course.timber-1)
            std::swap(p.boards()[board],p.boards()[course.timber-1]);
        double skillScore=aptitude(i,k);
        double speed=(.64+.9*skillScore)/a.plan().effort;
        bool bronze=course.tool==Tool::Axe && p.bronzeAxes>0;
        if(bronze) speed*=1.5;
        if(k==Drain) speed*=a.prepare?.68/(1+assessGround(p.workSite()).preparation):2.4;
        if(k==Drain && a.prepare) speed/=drainagePasses(p.workSite(),a,p.extending());
        a.fraction+=speed;
        int progress=int(a.fraction);
        a.fraction-=progress;
        if(progress) witnessWork(i,p.workSite(),Alter);
        work=std::min(course.end,work+progress);
        a.lastChange=time;
        if(work<course.end) return;
        a.fraction=0;
        ++a.practice;
        if(bronze){
            ++p.bronzeCourses;
            bronzeJob(i,k);
            logEvent(i,Shelter,std::string("Bronze axe / completed ")+course.name);
        }
        else if(course.tool==Tool::Axe) stoneJob(i,k,1);
        if(k==Drain && a.prepare){
            a.reinforced=true;
            logEvent(i,Shelter,"Compacted and drained the footing bed");
        }
        // One roll per finished joint group, independent of interruptions and frame rate.
        if(k==Footing || k==Frame || k==Roof){
            unsigned draw=std::mt19937(seed+unsigned(p.id)*8719u+unsigned(k)*701u+unsigned(a.practice))()%1000;
            double siteRisk=p.extending() && !replayBeforeSections?assessGround(p.workSite()).hazard():a.risk;
            if(draw<1000*std::clamp(.36+.2*siteRisk-.46*skillScore,0.,.59)){
                ++a.defects;
                if(replayBeforeSections) a.condition-=.086;
                else if(p.extending()){
                    ++a.extension.defects;
                    a.extension.damageJoint(k);
                }else a.damageJoint(k);
                logEvent(i,Shelter,std::string(course.name)+" / poor fit, brace before leaks");
            }
        }
        if(!ready(p)) p.task=Think;
        if(a.extension.side){
            if(work==180){
                logEvent(i,Shelter,"Sleeping bay / joints checked");
                p.task=Think;
            }
            return;
        }
        if(p.work==180) p.house=a.plan().room;
    }
    if(p.work==180){
        if(p.firstUse) p.priorityUntil=time+30;
        if(p.guest>=0) interact(p.guest,i,Kept);
        note(i,p.firstUse?"roof ready / guest first":"roof finished");
        p.task=Think;
    }
}
