double aptitude(int i,int stageId) const {
    using namespace Construction;
    auto& p=people[i];
    auto& course=sequence[stageId];
    double score=course.heavy?.014*p.effective()+.006*p.stamina:.016*p.dexterity+.006*p.skill;
    if(course.tool==Tool::Axe) score+=.19*p.tool+.12*p.skills[Timber];
    if(course.tool==Tool::Maul) score+=.21*p.skills[Masonry];
    if(course.tool==Tool::Lash) score+=.23*p.skills[Rope];
    int board=boardFor(p,course);
    if(board>=0 && p.deliveries[board]!=Unsorted){
        auto type=p.deliveries[board];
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
    if(!a.claimed() || p.task!=Build || p.collapse || tactical() || talking() ||
       !ready(p) || p.pos.distance(a.entry(p.site))>.38) return {};
    int k=stage(p.work);
    auto& c=sequence[k];
    int begin=k?sequence[k-1].end:0;
    bool fix=k==Occupied;
    double done=fix?a.mending/24.:(p.work-begin+a.fraction)/(c.end-begin);
    return {true,a.local(p.site,1.15,.52),a.out(),c.height,done,
        fix?24.:(c.end-begin)*a.plan().effort,k,fix?"Brace":c.name,c.tool};
}
void advanceBuild(int i){
    using namespace Construction;
    auto& p=people[i];
    auto& a=p.project;
    if(!a.claimed()){
        p.work=std::min(180,p.work+1+int(!legacy && p.skill>60 && time%4==0));
    }else{
        if(!ready(p)){p.task=Think;return;}
        if(p.work==180){mend(i);return;}
        if(!stageKit(p)){retireSite(i,false);return;}
        auto k=stage(p.work);
        auto& course=sequence[k];
        int board=boardFor(p,course);
        if(board>=0 && board!=course.timber-1)
            std::swap(p.deliveries[board],p.deliveries[course.timber-1]);
        double skillScore=aptitude(i,k);
        double speed=(.64+.9*skillScore)/a.plan().effort;
        if(k==Drain) speed*=a.prepare?.68/(1+assessGround(p.site).preparation):2.4;
        a.fraction+=speed;
        int progress=int(a.fraction);
        a.fraction-=progress;
        p.work=std::min(course.end,p.work+progress);
        a.lastChange=time;
        if(p.work<course.end) return;
        a.fraction=0;
        ++a.practice;
        if(k==Drain && a.prepare){
            a.reinforced=true;
            logEvent(i,Shelter,"Compacted and drained the footing bed");
        }
        // One roll per finished joint group, independent of interruptions and frame rate.
        if(k==Footing || k==Frame || k==Roof){
            unsigned draw=std::mt19937(seed+unsigned(p.id)*8719u+unsigned(k)*701u+unsigned(a.practice))()%1000;
            if(draw<1000*std::clamp(.36+.2*a.risk-.46*skillScore,0.,.59)){
                ++a.defects;
                a.condition-=.086;
                logEvent(i,Shelter,std::string(course.name)+" / poor fit, brace before leaks");
            }
        }
        if(!ready(p)) p.task=Think;
        if(p.work==180) p.house=a.plan().room;
    }
    if(p.work==180){
        if(p.firstUse) p.priorityUntil=time+30;
        if(p.guest>=0) interact(p.guest,i,Kept);
        note(i,p.firstUse?"roof ready / guest first":"roof finished");
        p.task=Think;
    }
}
