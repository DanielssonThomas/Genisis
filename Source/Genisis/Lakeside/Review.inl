#include "Scenario.h"
#include "RenderTimer.h"

void AStormView::LakeReview(){
    auto& owner=Camp();
    auto& s=owner.Sim;
    auto* pc=GetOwningPlayerController();
    const auto* args=FCommandLine::Get();
    const int f=++LakeFrame;
    FString path;
    if(!FParse::Value(args,TEXT("LakeOutput="),path)) return; // Normal observer controls.
#if WITH_EDITOR
    // Translucent draw permutations may be queued on the first rendered frame.
    if(f==90 && GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
    auto shot=[&](FString name){
        FScreenshotRequest::RequestScreenshot(path/(name+TEXT(".png")),false,false);
        if(!name.StartsWith(TEXT("Frame"))) UE_LOG(LogTemp,Display,TEXT("Lake %s t=%d focus=%.2f,%.2f zoom=%.3f tilt=%.1f yaw=%.1f"),*name,s.time,Focus.x,Focus.y,Zoom,Tilt,Angle);
    };
    auto quit=[&](){UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);};
    HiddenUI=true;
    if(!Following || !FParse::Param(args,TEXT("LakeTrack"))) Focus=Clearing::Lakeside::Meeting;
    Zoom=69; Tilt=26; Angle=0;
#include "GearReview.inl"
    auto wide=[&](){Zoom=14; Tilt=47; Angle=-28; Focus={-12,2.7};};
    auto valley=[&](){Zoom=.16; Tilt=81; Angle=0; Focus={};};
    if(f==1){
        IFileManager::Get().MakeDirectory(*path,true);
        UE_LOG(LogTemp,Display,TEXT("Lake seed=%u tier=%d effects=%d %dx%d cap=%.1f"),s.seed,Fidelity,EnvironmentEffects,Canvas->SizeX,Canvas->SizeY,IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))->GetFloat());
    }
#include "EcologyBench.inl"
#include "EcologyReview.inl"
#if WITH_EDITOR
#include "Stages.inl"
    if(FParse::Param(args,TEXT("LakeStages"))){
        owner.Rate=0;
        if(f<120 || !Grove) return;
        const TCHAR* clips[]={TEXT("Idle"),TEXT("Pace"),TEXT("Pace"),TEXT("Reach"),TEXT("Burden"),TEXT("Idle")};
        const double phases[]={.32,.16,.66,.72,.45,.32};
        const double angles[]={-12,31,-48,-12,31,168};
        constexpr int interval=18;
        const int frame=f-120, sample=frame/interval, pose=sample/4;
        if(pose>=int(UE_ARRAY_COUNT(clips))){quit();return;}
        Grove->Isolate(0);
        const auto at=Grove->Character(0);
        Focus={at.Y*.01,-at.X*.01};
        const bool late=sample%2==1, winter=sample%4>=2;
        const bool detail=pose>=3;
        Zoom=detail?75:46; Tilt=detail?17:35; Angle=angles[pose];
        if(frame%interval==0) Grove->StagePose(late,winter,clips[pose],phases[pose]);
        if(frame%interval==interval-2)
            shot(FString::Printf(TEXT("%02d_%s_%s_%s"),pose,clips[pose],winter?TEXT("Winter"):TEXT("Summer"),late?TEXT("Late"):TEXT("Base")));
        return;
    }
#endif
#include "../Motion/Study.inl"
#include "../Construction/Contacts.inl"
#include "../Construction/Story.inl"
#include "../Construction/Review.inl"
    if(FParse::Param(args,TEXT("LakeTargets")) || FParse::Param(args,TEXT("LakeTrack"))){
        TargetReview(path,FParse::Param(args,TEXT("LakeTrack")));
        return;
    }
    if(FParse::Param(args,TEXT("LakeAtlas"))){
        valley();
        if(f==206) shot(FString::Printf(TEXT("World%u"),s.seed));
        if(f>=220){Zoom=.31; Tilt=89;}
        if(f==247) shot(FString::Printf(TEXT("Survey%u"),s.seed));
        if(f>=251 && !FParse::Param(args,TEXT("LakeLayers"))){quit();return;}
        if(f>=251){
            valley();
            if(Grove) Grove->SurveyGround();
            if(f==277) shot(TEXT("Bare"));
            if(f==279) pc->ConsoleCommand(TEXT("viewmode unlit"),true);
            if(f==308) shot(TEXT("Pigment"));
            if(f>=313) quit();
        }
        return;
    }
    if(FParse::Param(args,TEXT("LakeProof"))){
        if(f<126) return;
        const int n=(f-126)/24, subject=n/4;
        if(n>=14){quit();return;}
        if(Grove) Grove->Isolate(n>=12?-1:subject);
        const TCHAR* names[]={TEXT("Mara"),TEXT("Finn"),TEXT("Hare")};
        const TCHAR* view[]={TEXT("Front"),TEXT("Quarter"),TEXT("Side"),TEXT("Rear")};
        const double turn[]={0,38,90,180};
        if(n<12){
            Focus=subject==2?s.beasts.front().pos:s.people[subject].pos;
            Angle=(subject==0?44.:subject==1?-44.:58.)+turn[n%4];
            Zoom=subject==2?133:87; Tilt=subject==2?23:12;
        }else if(n==13) wide();
        if((f-126)%24==21) shot(n>=12?FString(n==12?TEXT("Exchange"):TEXT("Village")):
            FString::Printf(TEXT("%s%s"),names[subject],view[n%4]));
        return;
    }
    if(FParse::Param(args,TEXT("LakeOrbit"))){
        const int tick=f-180;
        const int subject=FMath::Clamp(tick/158,0,2);
        // Let the camera and temporal history settle before recording the next subject.
        const int step=tick-subject*158-8;
        if(Grove) Grove->Isolate(subject);
        Focus=subject==2?s.beasts.front().pos:s.people[subject].pos;
        Angle=(subject==0?44.:subject==1?-44.:55.)+2.4*FMath::Max(step,0);
        Zoom=subject==2?133:87; Tilt=subject==2?23:12;
        if(step>=0 && step<150) shot(FString::Printf(TEXT("Frame%04d"),subject*150+step));
        if(tick>=477) quit();
        return;
    }
    if(FParse::Param(args,TEXT("LakeFieldRun")) || FParse::Param(args,TEXT("LakeTurn"))){
        const bool field=FParse::Param(args,TEXT("LakeFieldRun"));
        const int frame=f-180;
        if(field){
            owner.Rate=frame<0?0:1; Focus={}; Tilt=34; Zoom=35; Angle=-15;
            if(frame==240) UE_LOG(LogTemp,Display,TEXT("Field t=%d calls=%d lines=%d"),s.time,owner.Minds.Calls,int(s.transcript.size()));
        }else{
            int half=FMath::Max(0,frame)%120;
            Focus=s.people[frame<120?0:1].pos;
            Angle=(frame<120?44.:-44.)+3.*half;
            Zoom=87; Tilt=12;
        }
        if(frame>=0 && frame<240) shot(FString::Printf(TEXT("Frame%04d"),frame));
        if(frame>=243) quit();
        return;
    }
    const bool field=FParse::Param(args,TEXT("LakeField"));
    if((field && !FParse::Param(args,TEXT("LakeBench")) && !FParse::Param(args,TEXT("LakeZoom"))) || FParse::Param(args,TEXT("LakeGarden"))){
        struct Shot{const TCHAR* label;Clearing::Point location;double scale,pitch,yaw;};
        const Shot camp[]={
            {TEXT("Camp"),{},23,39,-24},{TEXT("Circle"),{},38,25,53},
            {TEXT("Path"),{3.,0.},16,45,144},{TEXT("Bank"),{-10.,3.},32,48,122},
            {TEXT("Observer"),{},29,33,-29},{TEXT("Woods"),{8.,-6.},21,49,135}};
        const Shot garden[]={
            {TEXT("Brook"),{-17.,4.4},45,27,-59},{TEXT("Lagoon"),{-20.6,4.2},23,41,-21},
            {TEXT("Reeds"),{-16.9,3.8},77,19,-83},{TEXT("Stone"),{-9.3,4.85},67,33,12},
            {TEXT("Bark"),{-14.6,-1.25},45,23,45},{TEXT("Timber"),{-11.,.38},66,28,66},
            {TEXT("Spruce"),{-7.3,7.3},26,21,30},{TEXT("Bough"),{-14.8,-1.45},22,23,20},
            {TEXT("Hands"),{-12.45,3.2},110,12,4},{TEXT("Faces"),{-12.45,3.2},108,11,-11},
            {TEXT("Daisies"),{-13.75,3.96},83,30,18}};
        if(f<181) return;
        int n=(f-181)/32;
        if(n>=(field?UE_ARRAY_COUNT(camp):UE_ARRAY_COUNT(garden))){quit();return;}
        const Shot& view=field?camp[n]:garden[n];
        Focus=view.location; Zoom=view.scale; Tilt=view.pitch; Angle=view.yaw;
        HiddenUI=field && n==4?false:true;
        if((f-181)%32==28) shot(view.label);
        return;
    }
    if(FParse::Param(args,TEXT("LakeAngles"))){
        if(f<181) return;
        int n=(f-181)/32;
        if(n>=16){quit();return;}
        Focus={-11.9,2.4};
        Angle=-165.+n*22.5;
        Zoom=n%2?17.8:15.5;
        Tilt=n%2?34.:41.;
        if((f-181)%32==28) shot(FString::Printf(TEXT("View%02d"),n));
        return;
    }
    if(FParse::Param(args,TEXT("LakeStudy"))){
        const int n=(f-1)/50;
        const TCHAR* labels[]={TEXT("Lit"),TEXT("Base"),TEXT("Normal"),TEXT("Unlit"),TEXT("NoShadows"),
            TEXT("NoPost"),TEXT("Mip"),TEXT("LongShadow"),TEXT("Uniform"),TEXT("Moved"),TEXT("Rotated"),TEXT("NoFog")};
        if(n>=UE_ARRAY_COUNT(labels)){quit();return;}
        Zoom=5.4; Tilt=55; Angle=n==10?49:0;
        if(n==9) Focus.x+=12;
        if(f%50==1){
            auto command=[pc](const TCHAR* cmd){pc->ConsoleCommand(cmd,true);};
            command(TEXT("viewmode lit"));
            if(n==1 || n==2){
                command(n==1?TEXT("r.BufferVisualizationTarget BaseColor"):TEXT("r.BufferVisualizationTarget WorldNormal"));
                command(TEXT("showflag.VisualizeBuffer 1"));
            }
            if(n==3){command(TEXT("showflag.VisualizeBuffer 2"));command(TEXT("viewmode unlit"));}
            if(n==4) command(TEXT("showflag.DynamicShadows 0"));
            if(n==5){command(TEXT("showflag.DynamicShadows 2"));command(TEXT("showflag.PostProcessing 0"));}
            if(n==6){command(TEXT("showflag.PostProcessing 2"));command(TEXT("r.MipMapLODBias 4"));}
            if(n==7){command(TEXT("r.MipMapLODBias 0"));command(TEXT("r.Shadow.DistanceScale 4"));}
            if(n==8){command(TEXT("r.Shadow.DistanceScale 1"));command(TEXT("viewmode lightingonly"));}
            if(n==11) command(TEXT("showflag.Fog 0"));
        }
        if(f%50==46) shot(labels[n]);
        return;
    }
    if(FParse::Param(args,TEXT("LakeBench"))){
        wide();
        if(field){Focus={}; Tilt=34; Zoom=35; Angle=-15;}
        if(FParse::Param(args,TEXT("LakeMature"))){Zoom=10;Tilt=51;HiddenUI=false;Chronicle=false;}
        if(f==500 && FParse::Param(args,TEXT("LakeMature"))) shot(TEXT("Settlement"));
        owner.Rate=1;
        int motionView=0;
        if(FParse::Value(args,TEXT("MotionView="),motionView)){
            if(motionView==1){Focus=s.people[0].pos;Zoom=80;Tilt=18;Angle=15;}
            if(motionView==2) valley();
            // Saturate one floor with listeners alongside simultaneous workers.
            if(motionView==3 && s.size()==30){
                owner.Rate=0;
                if(f==1){
                    s.session=2;s.initiator=0;s.listener=1;s.visitors=0x7fff;s.hold=3;
                    s.transcript.push_back({s.time,2,0,-1,1,"join","Yes.",0x7fffu});
                    for(int i=0;i<30;i++){
                        auto& person=s.people[i];
                        person.pos={1.6*(i%6-2),1.6*(i/6-2)};
                        person.task=i<15?Clearing::Think:Clearing::Study;
                        if(i>=15) person.trip=3;
                    }
                }
                s.turn=f==1?1:1+int((FPlatformTime::Seconds()-LakeStamp)/3.)%15;
                s.transcript.back().actor=s.turn-1;
                Zoom=28;Tilt=44;
            }
        }
        int wildlifeView=0;
        if(FParse::Value(args,TEXT("WildlifeView="),wildlifeView)){
            // Fixed subjects for repeatable close, village and valley comparisons.
            if(f==1){
                s.beasts.clear();
                for(int i=0;i<8;i++){
                    Clearing::Point at{-12.+(i%4-1)*2.6,5.+(i/4)*2.5};
                    s.explore(at);
                    s.beasts.push_back({at,i%2?Storm::Bear:Storm::Boar});
                }
                ++s.stockRevision;
            }
            owner.Rate=0;
            Focus=s.beasts[1].pos;
            if(wildlifeView==1){Zoom=60;Tilt=24;Angle=28;}
            if(wildlifeView==3) valley();
        }
        double now=FPlatformTime::Seconds();
        if(f==1) LakeStamp=now;
        if(FParse::Param(args,TEXT("ConstructionBench"))){
            // Hold the pre-roll fixed for paired renderer measurements.
            if(FParse::Param(args,TEXT("ConstructionFreeze"))) owner.Rate=0;
            if(f==1){
                double begin=FPlatformTime::Seconds();
                int ticks=0, target=s.size()==8?260:1800;
                while(s.time<target && ticks++<30000) s.step();
                int sites=0;
                for(auto& p:s.people) if((p.wood||p.work) && p.work<180) sites++;
                UE_LOG(LogTemp,Display,TEXT("Construction bench at %d, %d active, %d roofs, %.3f ms for %d steps"),
                    s.time,sites,s.roofs(),(FPlatformTime::Seconds()-begin)*1000,ticks);
            }
            if(now-LakeStamp>20) valley();
            else {Focus=s.people[0].site; Zoom=40; Angle=24; Tilt=36;}
            if(f==145) shot(TEXT("Inspection"));
        }
        if(now-LakeStamp>10){
            LakeSamples+=FString::Printf(TEXT("%.6f,%.4f,%.4f,%.4f,%d,%d\n"),now-LakeStamp,
                FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
                FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),s.time,owner.Minds.Calls);
        }
        if(now-LakeStamp>=30){
            FFileHelper::SaveStringToFile(LakeSamples,*(path/TEXT("timing.csv")));
            quit();
        }
        return;
    }
    if(FParse::Param(args,TEXT("LakeQuarry"))){
        // Isolate the same extraction rule used by live jobs. Do not advance dialogue.
        Focus=s.resources[Storm::StoneNode]; Zoom=48; Angle=12; Tilt=38;
        if(f<181) return;
        int n=(f-181)/32;
        if(n>Storm::Shelves+1){quit();return;}
        if(n && (f-181)%32==0){
            auto& p=s.people[0];
            p.tool=n>1;
            int units=n==1?Storm::Loose:Storm::ShelfUnits;
            for(int j=0;j<units;j++)
                if(s.takeStone(p)!=1) UE_LOG(LogTemp,Error,TEXT("Invalid stone yield"));
        }
        if((f-181)%32==28) shot(FString::Printf(TEXT("Stone%02d"),s.bankStone));
        return;
    }
    if(FParse::Param(args,TEXT("LakeFit"))){
        if(FParse::Param(args,TEXT("LakeWinter")) && f==1)
            for(auto& p:s.people) p.outfit=Clearing::Outfit::Winter;
        owner.Rate=1;
        Angle=f>120?174:f>75?70:0;
        if(f>152) Tilt=80;
        if(f%12==0 && f<=180) shot(FString::Printf(TEXT("Fit%03d"),f));
        if(f>182) quit();
        return;
    }
    if(FParse::Param(args,TEXT("LakePilot"))){
        owner.Rate=1;
        if(f%8==0 && f<=64) shot(FString::Printf(TEXT("Pilot%02d"),f));
        if(f>66) quit();
        return;
    }
    if(FParse::Param(args,TEXT("LakeHare"))){
        const int frame=f-180;
        owner.Rate=frame<0?0:1;
        if(Grove){
            FVector p=Grove->Animal(0);
            Focus={p.Y*.01,-p.X*.01};
        }
        Zoom=111; Tilt=24; Angle=FMath::Lerp(-8.,47.,FMath::SmoothStep(211.,263.,double(frame)));
        if(frame>=182 && frame<=320) shot(FString::Printf(TEXT("Frame%04d"),frame-182));
        if(frame>323) quit();
        return;
    }
    const bool live=FParse::Param(args,TEXT("LakeLive"));
    if(live || FParse::Param(args,TEXT("LakeFilm"))){
        if(live && f==180){
            UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this,path](int32 w,int32 h,const TArray<FColor>& pixels){
                const auto bytes=MakeArrayView(reinterpret_cast<const uint8*>(pixels.GetData()),pixels.Num()*4);
                if(!FFileHelper::SaveArrayToFile(bytes,*(path/FString::Printf(TEXT("Live%04d.bgra"),LakeRecorded))))
                    UE_LOG(LogTemp,Error,TEXT("Cannot write viewport pixels"));
            });
            LakeStamp=FPlatformTime::Seconds();
        }
        const int frame=live && f>=180?FMath::FloorToInt((FPlatformTime::Seconds()-LakeStamp)*30.):f-180;
        owner.Rate=frame<0?0:1;
        if(frame>=196){
            double t=FMath::SmoothStep(196.,243.,double(frame));
            Zoom=FMath::Lerp(69.,28.,t);
            Tilt=26+13*t;
            Focus.y+=2*t;
            if(frame>270 && Grove){
                FVector at=Grove->Animal(0);
                double follow=FMath::SmoothStep(270.,300.,double(frame));
                Focus.x=FMath::Lerp(Focus.x,at.Y*.01,follow);
                Focus.y=FMath::Lerp(Focus.y,-at.X*.01,follow);
            }
        }
        if(live && frame==LakeRecorded) return;
        LakeRecorded=frame;
        if(frame>=0 && frame<322) shot(FString::Printf(TEXT("Frame%04d"),frame));
        if(frame%30==0) UE_LOG(LogTemp,Display,TEXT("Film %d t=%d hold=%d lines=%d jobs=%d,%d hare=%.2f,%.2f"),frame,s.time,s.hold,int(s.transcript.size()),s.workPlan[0],s.workPlan[1],s.beasts[0].pos.x,s.beasts[0].pos.y);
        if(frame>=324) quit();
        return;
    }
    if(FParse::Param(args,TEXT("LakeZoom"))){
        int frame=f-180;
        double t=.5-.5*cos(PI*FMath::Max(0,frame)/180.);
        double nearZoom=field?110.:69.;
        if(field) Focus=s.people[0].pos;
        Zoom=nearZoom*pow(.16/nearZoom,t); Tilt=26+55*t;
        Focus.x*=1-t; Focus.y*=1-t;
        if(frame>=0 && frame<=360) shot(FString::Printf(TEXT("Frame%04d"),frame));
        if(frame>=363) quit();
        return;
    }
    // Allow scene proxies and asynchronous material permutations to reach the viewport.
    if(f<181) return;
    const bool click=FParse::Param(args,TEXT("LakeClick"));
    const int scene=click?12:(f-181)/42;
    if(scene==1 || scene==4) wide();
    if(scene==2 || scene==5) valley();
    if(scene==3 && (f-180)%42==1) s=Clearing::Lakeside::opening(81);
    if(scene==6 && (f-180)%42==1) s=Clearing::Lakeside::opening();
    if(scene==6) Angle=172;
    if(scene==7){Angle=74;Tilt=34;}
    if(scene==8) Tilt=79;
    if(scene==9){Focus=s.resources[Storm::StoneNode];Zoom=42;Angle=-24;Tilt=40;}
    if(scene==10){Focus={-12.8,2.4};Zoom=10.4;Tilt=44;Angle=-24;}
    if(scene==11){Focus={-12.5,3.3};Zoom=70;Tilt=18;Angle=7;}
    if(scene>=12){
        HiddenUI=false;
        UIDelta=1.f/30;
        int n=click?f-201:(f-181)%42;
        if(click){
            if(n<50) shot(FString::Printf(TEXT("Frame%04d"),n+20));
            if(n>=52) quit();
        }
        if(scene==13){Focus=s.resources[Storm::StoneNode];Zoom=34;Angle=25;Tilt=40;}
        if(scene==14){Focus=s.people[0].site;Zoom=31;Angle=20;Tilt=46;}
        if(n==3 && Grove){
            FVector2D pixel;
            auto at=scene==13?Grove->Ground(s.resources[Storm::StoneNode])+FVector(0,0,35):
                    scene==14?Grove->Ground(s.people[0].site)+FVector(0,0,18):Grove->Character(1);
            if(pc->ProjectWorldLocationToScreen(at,pixel)) ReviewPixel=FIntPoint(int(pixel.X),int(pixel.Y));
            else UE_LOG(LogTemp,Error,TEXT("Lake projection failed scene=%d"),scene);
        }
        if(n==5 || n==6) pc->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),EKeys::LeftMouseButton,n==5?IE_Pressed:IE_Released,n==5?1.f:0.f,false,FPlatformTime::Cycles64()));
        if(n==32){
            bool ok=scene==13?Inspected==Subject::Supply && ObjectIndex==Storm::StoneNode:
                scene==14?Inspected==Subject::Site && ObjectIndex==0:Inspected==Subject::Resident && Selected==1;
            UE_LOG(LogTemp,Display,TEXT("Lake selection %s scene=%d id=%d calls=%d"),Inspect && ok?TEXT("PASS"):TEXT("FAIL"),scene,scene==12?Selected:ObjectIndex,owner.Minds.Calls);
        }
    }
    const TCHAR* labels[]={TEXT("Close"),TEXT("Village"),TEXT("Valley"),TEXT("Night"),TEXT("NightVillage"),TEXT("NightValley"),TEXT("Rear"),TEXT("Side"),TEXT("Above"),TEXT("Stone"),TEXT("Glade"),TEXT("Exchange"),TEXT("Selection"),TEXT("Quarry"),TEXT("Site")};
    if(click) return;
    if(scene<UE_ARRAY_COUNT(labels) && (f-180)%42==38) shot(labels[scene]);
    if(scene==UE_ARRAY_COUNT(labels)){
        Storm saved=s;
        auto wrote=Clearing::VillageFiles::save(saved);
        Storm loaded;
        auto read=Clearing::VillageFiles::load(loaded,false,UTF8_TO_TCHAR(saved.profileId.c_str()));
        bool ok=wrote==TEXT("Camp saved") && read==TEXT("Camp restored") && saved.snapshot()==loaded.snapshot();
        UE_LOG(LogTemp,Display,TEXT("Lake disk reload %s write=%s read=%s"),ok?TEXT("PASS"):TEXT("FAIL"),*wrote,*read);
        quit();
    }
}
