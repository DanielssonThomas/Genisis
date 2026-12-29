#if WITH_EDITOR
#include "BraceStudy.inl"
#endif

// A full, surveyed home is the opening condition. After the initial local
// choice the observer only advances the offline clock, reloads and films it.
if(FParse::Param(args,TEXT("ExtensionRun"))){
    using namespace Clearing;
    using namespace Construction;
    if(f==1 && !fullHousehold(s)){
        UE_LOG(LogTemp,Error,TEXT("Sleeping bay opening failed"));
        quit();return;
    }
    auto& p=s.people[0];
    auto& a=p.project;
    auto& bay=a.extension;
    Focus=a.local(p.site,0,Extension::offset*bay.side/2);
    Zoom=28;Tilt=39;Angle=90.*a.orientation-20;
    if(f<99) return;
    if(f==99) shot(TEXT("Run00"));
    if(f>=100 && f<1400 && bay.work<180){
        auto before=stage(bay.work);
        int transit=p.load,delivered=bay.wood;
        int previous=p.source;
        s.step();
        if(p.task==Gather && p.source>=0 && p.source!=previous)
            UE_LOG(LogTemp,Display,TEXT("Bay gather t=%d stand=%d stock=%d"),s.time,p.source,s.trees[p.source].stock);
        if(transit!=p.load || delivered!=bay.wood){
            UE_LOG(LogTemp,Display,TEXT("Bay supply t=%d x=%.3f y=%.3f load=%d delivered=%d used=%d beds=%d"),
                s.time,p.pos.x,p.pos.y,p.load,bay.wood,used(bay.work),s.shelter(0).capacity);
            if(!transit && p.load && !delivered){
                auto record=s.snapshot();
                if(!s.restore(record) || record!=s.snapshot()){
                    UE_LOG(LogTemp,Error,TEXT("Bay in-transit restore FAILED"));
                    quit();return;
                }
                UE_LOG(LogTemp,Display,TEXT("Bay in-transit restore PASS"));
                return;
            }
        }
        auto now=stage(bay.work);
        if(now!=before){
            UE_LOG(LogTemp,Display,TEXT("Bay live t=%d phase=%d work=%d boards=%d beds=%d"),
                s.time,int(now),bay.work,bay.wood,s.shelter(0).capacity);
            shot(FString::Printf(TEXT("Run%02d"),int(now)));
        }
        if(bay.work==180 && s.shelter(0).capacity==3){
            UE_LOG(LogTemp,Display,TEXT("Bay live PASS t=%d"),s.time);
            return;
        }
    }
    if(f>=1400 || bay.work==180){
        if(bay.work<180 || s.shelter(0).capacity!=3){
            UE_LOG(LogTemp,Error,TEXT("Sleeping bay offline run unfinished at %d"),bay.work);
        }
        quit();
    }
    return;
}
// Frozen phase control like ConstructionAtlas. The haul/reload fixture covers supply.
if(FParse::Param(args,TEXT("ExtensionStudy"))){
    using namespace Clearing;
    using namespace Construction;
    auto& p=s.people[0];
    auto& a=p.project;
    if(f==1){
        s.explored.set();
        s.beasts.clear();
        s.turns=s.hold=0;
        s.time=330;s.start=680;s.end=800;
        p.site={5.5,6.8};
        a={};a.design=Lodge;
        a.extension.side=-1;
        p.work=180;p.wood=6;p.house=Hut;
        p.furniture[Roll]=true;
        p.skills[Timber]=true;
        p.pos=a.entry(a.bay(p.site));
        p.task=Build;
        p.tired=.14;
    }
    Focus=a.local(p.site,0,-Extension::offset/2);
    Zoom=34;Tilt=34;Angle=-24;
    auto& bay=a.extension;
    const int frame=f-100;
    if(frame>=0 && frame<9*28){
        const int panel=frame/28;
        if(frame%28==0){
            // Supply at the existing pile. Advance the same course and joint
            // checks used by a working builder, stopping on each stage change.
            for(int step=0;int(stage(bay.work))<panel && step<500;++step){
                if(!s.ready(p) && bay.wood<6) bay.deliveries[bay.wood++]=Oak;
                if(!s.ready(p)){
                    UE_LOG(LogTemp,Error,TEXT("Bay control stalled at %d"),bay.work);
                    quit();return;
                }
                p.task=Build;
                s.advanceBuild(0);
            }
            if(int(stage(bay.work))!=panel){
                UE_LOG(LogTemp,Error,TEXT("Sleeping bay missed panel %d"),panel);
                quit();return;
            }
            UE_LOG(LogTemp,Display,TEXT("Sleeping bay panel %d work=%d boards=%d beds=%d"),panel,bay.work,bay.wood,s.shelter(0).capacity);
            if(panel==Walls){
                auto record=s.snapshot();
                if(!s.restore(record) || record!=s.snapshot()){
                    UE_LOG(LogTemp,Error,TEXT("Sleeping bay restore FAILED"));
                    quit();return;
                }
                UE_LOG(LogTemp,Display,TEXT("Sleeping bay restore PASS"));
                return;
            }
        }
        if(frame%28==22) shot(FString::Printf(TEXT("Bay%02d"),panel));
    }
    if(frame>9*28+6) quit();
    return;
}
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
