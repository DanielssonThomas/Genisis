if(FParse::Param(args,TEXT("ConstructionStudy"))){
    auto& p=s.people[0];
    if(f==1){
        s.explored.set();
        p.project.design=Clearing::Construction::Bough;
        p.pos=p.project.entry(p.site);
        p.wood=6;p.work=180;
    }
    Focus=p.site;Zoom=43;Tilt=28;
    Angle=90.*((f/50)%4)+22;
    if(f%50==42) shot(FString::Printf(TEXT("View%d"),f/50));
    if(f>204) quit();
    return;
}
if(FParse::Param(args,TEXT("ConstructionAtlas"))){
    using namespace Clearing::Construction;
    const int frame=f-100;
    int panel=FMath::Clamp(frame/50,0,15);
    auto& p=s.people[0];
    auto& a=p.project;
    if(f==1){
        s.explored.set();
        s.beasts.clear();
        p.site={5.5,6.8};p.pos={3.5,9.5};
        a.design=Byre;a.choice="Short haul / soft";
        p.task=Clearing::Think;
        s.time=360;s.start=900;s.end=1200;
    }
    Focus=p.site;Zoom=panel<5?33:panel==11?32:36;Tilt=29;Angle=-26.;
    if(panel<5) Focus.y+=1.2;
    if(frame>=0 && frame<800 && frame%50==0){
        if(panel<8){
            constexpr int work[]={0,12,30,54,78,112,137,180};
            constexpr int wood[]={0,2,4,4,4,5,6,6};
            p.work=work[panel];p.wood=wood[panel];
        }else if(panel<12){
            a.design=panel-8;p.house=a.plan().room;
            a.reinforced=panel==11;
        }else if(panel==12){
            a.design=Lodge;p.house=Clearing::Hut;a.risk=.82;a.reinforced=false;
            s.time=150;p.sticks=2;
            for(int j=0;j<6;++j){s.time+=30;s.inspectStructure(0);}
        }else if(panel==13){
            p.task=Clearing::Build;p.pos=a.entry(p.site);
            for(int j=0;j<24;++j) s.advanceBuild(0);
        }else if(panel==14){
            s.time=120;a.risk=.96;a.reinforced=false;a.repaired=false;
            p.pos={3.5,9.5};
            for(int j=0;j<20 && a.claimed() && a.condition>.25;++j){s.time+=30;s.inspectStructure(0);}
        }else if(panel==15){
            for(int j=0;j<5;++j){s.time+=30;s.inspectStructure(0);}
        }
        UE_LOG(LogTemp,Display,TEXT("Panel %d condition %.4f plan %d wood %d work %d"),panel,a.condition,a.design,p.wood,p.work);
    }
    if(panel==15){Focus={6.2,8.4};Zoom=32;}
    if(panel==12 && frame%50>=36 && !FParse::Param(args,TEXT("Reel"))){
        Inspect=true;InspectorSlide=1;Inspected=Picking::Subject::Site;ObjectIndex=0;HiddenUI=false;
        if(frame%50==44) shot(TEXT("Inspector"));
    }
    if(frame>=0 && frame<800 && frame%50==30 && !FParse::Param(args,TEXT("Reel"))){
        if(panel==0 || panel==4 || panel==15) Grove->SurveyLot({5.5,6.8},panel);
        shot(FString::Printf(TEXT("Plate%02d"),panel));
    }
    if(frame>=0 && frame<800 && FParse::Param(args,TEXT("Reel"))) {
        Angle+=9.*((frame%50)/50.);
        shot(FString::Printf(TEXT("Frame%04d"),frame));
    }
    if(frame==802 && !FParse::Param(args,TEXT("Reel"))){
        p.site={5.5,6.8};a.design=Stilt;p.work=12;p.wood=3;
        p.sticks=4;p.stone=4;p.fibre=2;
        if(!s.stageKit(p)){UE_LOG(LogTemp,Error,TEXT("Missing raised kit"));}
    }
    if(frame==838 && !FParse::Param(args,TEXT("Reel"))) shot(TEXT("Kit"));
    if(frame>842) quit();
    return;
}
// Offline observer tape. Only the camera and cadence are scripted.
if(FParse::Param(args,TEXT("ConstructionTour")) && s.size()==8){
    const int frame=f-100;
    if(frame>=0 && frame<1440 && frame%2==0){
        s.step();
        if(frame==612){
            auto record=s.snapshot();
            if(!s.restore(record) || record!=s.snapshot()){
                UE_LOG(LogTemp,Error,TEXT("Construction mid-phase restore FAILED"));
                quit();return;
            }
            UE_LOG(LogTemp,Display,TEXT("Construction snapshot round trip PASS t=%d"),s.time);
        }
    }
    auto& p=s.people[2];
    Focus=p.site;Zoom=frame<520?33:36;Tilt=32;Angle=150+frame*.009;
    if(frame<520) Focus.y-=1.1;
    if(frame<54){Focus={};Zoom=39;Tilt=41;Angle=-15;}
    else if(frame>=370 && frame<510){Focus={};Zoom=13;Tilt=58;Angle=10;}
    else if(frame>=824 && frame<1040){Focus=s.people[1].site;Zoom=34;Angle=-27;}
    if(frame>=0 && frame<1440){
        if(frame%20==0) UE_LOG(LogTemp,Display,TEXT("Tour %d t=%d plan=%d wood=%d work=%d roofs=%d calls=%d"),
            frame,s.time,p.project.design,p.wood,p.work,s.roofs(),owner.Minds.Calls);
        if(FParse::Param(args,TEXT("Reel")) || frame%50==20)
            shot(FString::Printf(TEXT("Frame%04d"),frame));
    }
    if(frame>1443) quit();
    return;
}
