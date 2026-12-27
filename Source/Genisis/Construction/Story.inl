// Observe one resident on seed 473. These cuts only advance ordinary rules
// calls and aim the camera. No tasks, weather, skills or stock are supplied.
if(FParse::Param(args,TEXT("ConstructionStory"))){
    using namespace Clearing;
    // Sample the previous completed frame, before advancing the resident or
    // moving the camera. The pickup at the willow used to be hidden for seconds.
    if(StoryStep>=104 && StoryStep<=106 && FParse::Param(args,TEXT("MotionAudit"))){
        const auto eye=Eye->GetActorLocation(),chest=Grove->Character(7);
        const auto hits=Grove->Query(s,eye,(chest-eye).GetSafeNormal(),Canvas->SizeX,0);
        auto first=hits.IsEmpty()?Picking::Target{}:hits[0].target;
        UE_LOG(LogTemp,Display,TEXT("Story sight step=%d first=%d/%d"),StoryStep,int(first.kind),first.index);
    }
    if(s.size()!=8 || s.seed!=473 || !s.ecology()){
        UE_LOG(LogTemp,Error,TEXT("Story requires the eight-person ecology field on 473"));
        quit();return;
    }
    struct Cut {int first,last,stride; double zoom,pitch,yaw;};
    constexpr Cut cuts[]={
        {0,18,6,36,36,-20},     // meeting and survey
        {40,60,6,41,31,-24},    // clear and start drainage
        {100,111,30,42,37,34},  // first timber round trip, 1x
        {171,213,3,33,36,23},   // floor and frame
        {253,263,30,45,29,-34}, // wall delivery at 1x
        {263,292,6,47,24,32},   // hand work and interruption
        {414,452,6,35,38,-24},  // two boards, rain
        {452,495,6,34,32,14},   // roof and inspection
        {495,518,6,40,47,-18},  // occupied cutaway and recovery
        {518,558,3,22,44,12},   // daily life
        {1170,1200,3,11,48,-18} // growing village
    };
    const int frame=f-100;
    int part=0,tick=FMath::Max(0,frame);
    for(;part<UE_ARRAY_COUNT(cuts);++part){
        int length=(cuts[part].last-cuts[part].first)*cuts[part].stride;
        if(tick<length) break;
        tick-=length;
    }
    if(part>=UE_ARRAY_COUNT(cuts)){
        UE_LOG(LogTemp,Display,TEXT("Story end frames=%d calls=%d steps=%d seconds=%d roofs=%d"),
            frame,owner.Minds.Calls,StoryStep,s.time,s.roofs());
        quit();return;
    }
    auto cut=cuts[part];
    StoryRate=30/cut.stride;
    Selected=7;
    if(frame>=0){
        const int steps=cut.first+tick/cut.stride+1;
        while(StoryStep<steps){
            s.step();
            ++StoryStep;
            if(StoryStep==257){
                auto raw=s.snapshot();
                if(!s.restore(raw) || s.snapshot()!=raw){
                    UE_LOG(LogTemp,Error,TEXT("Story transit reload failed"));
                    quit();return;
                }
                UE_LOG(LogTemp,Display,TEXT("Story transit reload PASS t=%d load=%d"),s.time,s.people[Selected].load);
            }
        }
    }
    auto& p=s.people[Selected];
    Inspect=Following=ManualCamera=part!=0 && part!=10;
    Inspected=Subject::Resident;
    Angle=cut.yaw; Tilt=cut.pitch; Zoom=cut.zoom;
    if(part==0 || part==10) Focus={};
    else {
        Angle+=90.*p.project.orientation;
        if(part==2 || part==4 || part==6 || part==9){
            auto at=Grove->Character(Selected);
            Focus={at.Y*.01,-at.X*.01};
        }else Focus=p.project.local(p.site,part==8?.25:1.55,.5);
    }
    if(frame>=0 && !(tick%cut.stride)){
        if(StoryStep==494) Grove->SurveyLot(p.site,StoryStep);
        UE_LOG(LogTemp,Display,TEXT("Story frame=%d part=%d step=%d t=%d task=%d load=%d delivered=%d work=%d shelter=%d tired=%.4f wet=%.4f rain=%d calls=%d"),
            frame,part,StoryStep,s.time,int(p.task),p.load,p.wood,p.work,int(s.covered(Selected)),p.tired,p.wet,int(s.rain()),owner.Minds.Calls);
    }
    if(frame>=0 && (FParse::Param(args,TEXT("Reel")) || (tick%27==19)))
        shot(FString::Printf(TEXT("Frame%04d"),frame));
    return;
}
