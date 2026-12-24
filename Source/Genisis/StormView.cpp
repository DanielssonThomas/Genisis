#include "StormView.h"
#include "Grove.h"
#include "VillageFiles.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#include "CampPanel.inl"
#include "Experiment.inl"
#include "Chronicle.inl"
#include "Route.inl"

AStormMode::AStormMode(){
    HUDClass=AStormView::StaticClass();
    DefaultPawnClass=nullptr;
}

void AStormView::FinishSave(){
    if(!Saving.IsValid()) return;
    auto result=Saving.Get();
    Saving=TFuture<FString>();
    if(!result.IsEmpty()) Message=result;
}
void AStormView::SaveCamp(bool automatic){
    if(Saving.IsValid()){
        if(automatic) return;
        FinishSave();
    }
    // Only copy at the boundary. Encoding, compression and disk I/O share one worker.
    Saving=Async(EAsyncExecution::ThreadPool,[copy=Sim,automatic]() mutable {
        auto result=Clearing::VillageFiles::save(copy,automatic);
        return automatic && result==TEXT("Camp saved")?FString():result;
    });
}
void AStormView::ShareGpu(bool active){
    // Rendering at saturation can starve the same adapter's inference queue.
    constexpr float limit=120;
    if(active==(PreviousLimit>=0)) return;
    static auto* fps=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
    if(!fps) return;
    const float current=fps->GetFloat();
    if(active){
        if(current>0 && current<=limit) return;
        PreviousLimit=current;
        fps->SetWithCurrentPriority(limit);
        UE_LOG(LogTemp,Display,TEXT("Local inference frame limit %.0f"),fps->GetFloat());
    } else {
        if(current==limit) fps->SetWithCurrentPriority(PreviousLimit);
        PreviousLimit=-1;
    }
}
void AStormView::EndPlay(const EEndPlayReason::Type reason){
    ShareGpu(false);
    FinishSave();
    if(!Minds.Tape.finish(Sim)){UE_LOG(LogTemp,Error,TEXT("Replay write failed"));}
    Super::EndPlay(reason);
}
void AStormView::BeginPlay(){
    Super::BeginPlay();
    Minds.ForcedOffline=FParse::Param(FCommandLine::Get(),TEXT("OfflineLock"));
    Eye=GetWorld()->SpawnActor<ACameraActor>();
    auto* lens=Eye->GetCameraComponent();
    lens->SetFieldOfView(32);
    auto& settings=lens->PostProcessSettings;
    settings.bOverride_AutoExposureMethod=true;
    settings.AutoExposureMethod=AEM_Manual;
    settings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    settings.AutoExposureApplyPhysicalCameraExposure=false;
    settings.bOverride_AutoExposureBias=true;
    settings.AutoExposureBias=-2.1;
    lens->bConstrainAspectRatio=false;
    settings.bOverride_MotionBlurAmount=true;
    settings.MotionBlurAmount=0;
    settings.bOverride_AmbientOcclusionIntensity=true;
    settings.AmbientOcclusionIntensity=.8;
    settings.bOverride_VignetteIntensity=true;
    settings.VignetteIntensity=.16;
    GetOwningPlayerController()->SetViewTarget(Eye);
    StartRoute();
}

void AStormView::DrawHUD(){
    using namespace Clearing;
    auto* PC=GetOwningPlayerController();
    bool local=false;
    if(!Minds.Locked && !Minds.ForcedOffline)
        for(int i=0;i<Sim.size() && !local;i++) local=!Minds.effective(i).IsEmpty();
    ShareGpu(local);
    if(Saving.IsValid() && Saving.IsReady()) FinishSave();
    if(RouteRate) Route();
    PC->bShowMouseCursor=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("StorageCheck"))){
        if(!CheckFrame++){
            bool passed=VillageFiles::storageCheck();
            UE_LOG(LogTemp,Display,TEXT("Storage gate: %s provider calls=%d"),passed?TEXT("PASS"):TEXT("FAIL"),Minds.Calls);
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        return;
    }
    const bool Check=FParse::Param(FCommandLine::Get(),TEXT("StormCheck"));
    const bool gate=FParse::Param(FCommandLine::Get(),TEXT("VillageCheck"));
    const bool observerGate=FParse::Param(FCommandLine::Get(),TEXT("ObserverCheck"));
    if(Setup && (observerGate || Check || gate || FParse::Param(FCommandLine::Get(),TEXT("GroveReview")) || FParse::Param(FCommandLine::Get(),TEXT("StormTrace")))){
        Setup=false;
        if(observerGate){
            Sim=Storm(731,false,8);
            for(int t=0;t<720;t++) Minds.advance(Sim,true);
            Rate=0;
            Selected=2;
        }
        if(gate){
            if(!VillageFiles::exercise()){
                UE_LOG(LogTemp,Error,TEXT("Village gate: journal regression failed"));
            } else {
                UE_LOG(LogTemp,Display,TEXT("Village gate: disk reload, story, ownership, SOUL validation and design passed"));
            }
            Sim=Storm(731,false,30,Marsh);
            Sim.stormNow();
            Rate=16;
            Panel=true;
        }
    }
    const bool localGate=FParse::Param(FCommandLine::Get(),TEXT("LocalCheck"));
    if(localGate && !Minds.ForcedOffline && Setup){
        Setup=false;
        Sim=Storm(731,false,1);
        Chronicle=true;
        Desired=Zoom=10;
        Minds.Locked=false;
        Minds.Strict=true;
        Minds.scan();
        Rate=25;
        Inspect=true;
        Following=true;
        Page=7;
    }
    if(localGate && !Minds.ForcedOffline && ((CheckFrame>2 && !Minds.Pending.IsValid() && Minds.Models.IsEmpty()) || (Sim.modelDecisions>=3 && Sim.time>0) || Minds.Failed>=3 || ++CheckFrame>18000)){
        if(!GatePicture){
            GatePicture=true;
            Rate=0;
            UE_LOG(LogTemp,Display,TEXT("Local gate models=%d calls=%d failed=%d task=%d time=%d status=%s"),Sim.modelDecisions,Minds.Calls,Minds.Failed,int(Sim.people[0].task),Sim.time,*Minds.Status);
            FScreenshotRequest::RequestScreenshot(TEXT("Decision.png"),false,false);
        } else if(!FScreenshotRequest::IsScreenshotRequested()){
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
    }
    if(Setup){
        if(FParse::Param(FCommandLine::Get(),TEXT("DecisionCheck")) && !CheckFrame){
            bool passed=Council::fixtures();
            UE_LOG(LogTemp,Display,TEXT("Decision fixtures: %s"),passed?TEXT("PASS"):TEXT("FAIL"));
            SettingsPage=true;
            Sim=Storm(WorldSeed,false,Count);
            CheckFrame=1;
        }
        Minds.advance(Sim,false);
        Observer(Canvas->SizeX,Canvas->SizeY,false);
        if(FParse::Param(FCommandLine::Get(),TEXT("RosterCheck")) || FParse::Param(FCommandLine::Get(),TEXT("DecisionCheck"))){
            if(++CheckFrame==22) FScreenshotRequest::RequestScreenshot(SettingsPage?TEXT("Decisions.png"):TEXT("Roster.png"),false,false);
            if(CheckFrame==28) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        return;
    }
    if(observerGate){
        ++CheckFrame;
        auto* viewport=PC->GetWorld()->GetGameViewport()->Viewport;
        auto press=[&](int frame,FKey key){
            if(CheckFrame==frame || CheckFrame==frame+1){
                bool down=CheckFrame==frame;
                PC->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),key,down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
            }
        };
        press(5,EKeys::Period);
        press(9,EKeys::F);
        press(12,EKeys::K);
        press(15,EKeys::Tab);
        if(CheckFrame==22){DayOffset=1;Filter=Clearing::Storm::Strategy;}
        if(CheckFrame==235){
            const bool pass=Sim.time==721 && Selected==2 && !Rate && Inspect && Following && Chronicle &&
                Sim.decisions>0 && !Minds.Calls && Focus.distance(Sim.people[Selected].pos)<1;
            UE_LOG(LogTemp,Display,TEXT("Observer gate: %s time=%d selected=%d follow=%d inspector=%d timeline=%d calls=%d"),
                pass?TEXT("PASS"):TEXT("FAIL"),Sim.time,Selected+1,int(Following),int(Inspect),int(Chronicle),Minds.Calls);
            FScreenshotRequest::RequestScreenshot(TEXT("Chronicle.png"),false,false);
        }
        if(CheckFrame==242) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }
    if(Check){
        Debug=true;
        ++CheckFrame;
        auto* viewport=PC->GetWorld()->GetGameViewport()->Viewport;
        auto input=[&](FKey button,EInputEvent event){
            PC->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),button,event,event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if(CheckFrame==10) input(EKeys::SpaceBar,IE_Pressed);
        if(CheckFrame==11) input(EKeys::SpaceBar,IE_Released);
        if(CheckFrame==14) input(EKeys::Right,IE_Pressed);
        if(CheckFrame==19) input(EKeys::Right,IE_Released);
        if(CheckFrame==20) input(EKeys::MouseScrollUp,IE_Pressed);
        if(CheckFrame==21) input(EKeys::MouseScrollUp,IE_Released);
        if(CheckFrame==30) input(EKeys::Three,IE_Pressed);
        if(CheckFrame==31) input(EKeys::Three,IE_Released);
        if(Sim.time>=600 && Helper<0){
            for(int i=1;i<Sim.size();i++) if(Sim.people[i].helped>=0){Helper=i;break;}
            if(Helper>=0){
                Focus=Sim.people[Helper].pos;
                CheckFrame=10000;
                Rate=0;
            }
        }
        if(Helper>=0 && CheckFrame==10003){
            FVector2D pixel;
            if(PC->ProjectWorldLocationToScreen(Grove->Character(Helper),pixel))
                PC->SetMouseLocation(int(pixel.X),int(pixel.Y));
        }
        if(Helper>=0 && CheckFrame==10005) input(EKeys::LeftMouseButton,IE_Pressed);
        if(Helper>=0 && CheckFrame==10006) input(EKeys::LeftMouseButton,IE_Released);
        if(Helper>=0 && CheckFrame==10020) Rate=16;
    }
    auto key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(!SettingsPage && key(EKeys::SpaceBar)){
        Rate=Rate?0:1;
        if(!Rate) Minds.StepRequested=false;
    }
    if(!SettingsPage && key(EKeys::One)) Rate=1;
    if(!SettingsPage && key(EKeys::Two)) Rate=5;
    if(!SettingsPage && key(EKeys::Three)) Rate=25;
    if(key(EKeys::N)){Minds.invalidate(Sim);Minds.Pinned.Empty();SettingsPage=false;Setup=true;Rate=0;Selected=0;Sim=Storm(Sim.seed,false,30,Sim.biome);return;}
    if(key(EKeys::F2)){Panel=!Panel;SettingsPage=false;}
    if(SettingsPage && !Panel) SettingsPage=false;
    if(key(EKeys::F8)){Panel=true;Rate=0;Minds.StepRequested=false;}
    if(!Panel && key(EKeys::F)){Following=!Following;Inspect=true;}
    if(key(EKeys::Home) && !Panel){Focus=Sim.people[Selected].pos;Following=false;}
    if(key(EKeys::K) && !Panel){Chronicle=!Chronicle;Offset=0;}
    if(key(EKeys::Tab) && !Panel){Page=Inspect?(Page+1)%8:0;Inspect=true;}
    if(!Panel && key(EKeys::LeftBracket)) Selected=(Selected+Sim.size()-1)%Sim.size();
    if(!Panel && key(EKeys::RightBracket)) Selected=(Selected+1)%Sim.size();
    if(key(EKeys::Period) && !Panel && !Rate){Seconds=1;Minds.StepRequested=true;}
    if(!SettingsPage && (key(EKeys::T)||key(EKeys::C)||key(EKeys::I))) Minds.invalidate(Sim);
    if(!SettingsPage && key(EKeys::F5)){SaveCamp(false);Message=TEXT("Saving camp...");Panel=true;}
    if(!SettingsPage && (key(EKeys::F9)||key(EKeys::F10))){
        FinishSave();
        Message=VillageFiles::load(Sim,key(EKeys::F10));
        Panel=true;
        if(Message==TEXT("Camp restored")) {Recreate();Rate=0;}
    }
    if(!SettingsPage && key(EKeys::T)) Sim.stormNow();
    if(!SettingsPage && key(EKeys::C)){
        Sim.weather=Climate((Sim.weather+1)%4);
        Sim.start=Sim.time;Sim.end=Sim.time+240;
    }
    if(!SettingsPage && key(EKeys::I)) Sim.intensity=Sim.intensity>=1?.35:std::min(1.,Sim.intensity+.35);
    if(!SettingsPage && (key(EKeys::R)||key(EKeys::D))){
        Sim=key(EKeys::R)?Storm(FMath::Rand(),false,Sim.size(),Sim.biome,Sim.equal):Storm();
        Message=VillageFiles::definitions(Sim);
        Focus={};
        Recreate();
        Zoom=Desired=14;
        Angle=0;
        Tilt=55;
        if(Grove) Grove->Destroy();
        Grove=nullptr;
        Seconds=0;
        Selected=0;
    }

    if(key(EKeys::F3)) Debug=!Debug;
    if(key(EKeys::H)) HiddenUI=!HiddenUI;
    if(key(EKeys::MouseScrollUp)) Desired=FMath::Min(110.,Desired*1.2);
    if(key(EKeys::MouseScrollDown)) Desired=FMath::Max(3.,Desired/1.2);
    double dt=GetWorld()->GetDeltaSeconds();
    Zoom=FMath::FInterpTo(Zoom,Desired,dt,9.);
    auto down=[&](FKey button){return int(PC->IsInputKeyDown(button));};
    Angle+=dt*70*(down(EKeys::E)-down(EKeys::Q));
    Tilt=FMath::Clamp(Tilt+dt*42*(down(EKeys::PageUp)-down(EKeys::PageDown)),26.,81.);
    FVector move=FRotator(0,Angle,0).RotateVector(FVector(down(EKeys::Up)-down(EKeys::Down),down(EKeys::Right)-down(EKeys::Left),0))*dt*500/Zoom;
    if(!move.IsNearlyZero()) Following=false;
    if(Following){
        Focus.x=FMath::FInterpTo(Focus.x,Sim.people[Selected].pos.x,dt,9.);
        Focus.y=FMath::FInterpTo(Focus.y,Sim.people[Selected].pos.y,dt,9.);
    }
    Focus.x=FMath::Clamp(Focus.x+move.Y,-480.,480.);
    Focus.y=FMath::Clamp(Focus.y-move.X,-480.,480.);
    if(Sim.time==0 && FParse::Param(FCommandLine::Get(),TEXT("StormTrace"))) Rate=16;
    if(FParse::Param(FCommandLine::Get(),TEXT("RecordRun")) && !Minds.Tape.out.is_open() && !Finished){
        auto path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Replays")/(FGuid::NewGuid().ToString()+TEXT(".txt")));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(path),true);
        Minds.Tape.begin(*path,Sim);
        UE_LOG(LogTemp,Display,TEXT("Replay %s"),*path);
        if(!Minds.Tape.out.is_open()) Message=TEXT("Cannot write replay");
    }
    double simStart=FPlatformTime::Seconds();
    {
    TRACE_CPUPROFILER_EVENT_SCOPE(CampStep);
    Seconds=FMath::Min(Seconds+dt*Rate,1.4);
    while(Sim.phaseIndex<5 && Seconds>=(Sim.phaseIndex+1)*.2) Sim.sense();
    Elapsed+=dt;
    if(Elapsed>=1){Achieved=Progress/Elapsed;Elapsed=0;Progress=0;}
    if((!Rate && !Minds.StepRequested) || Seconds<1 || (localGate && Minds.Models.IsEmpty())){
        Minds.advance(Sim,false);
    }
    while(Seconds>=1 && (Rate || Minds.StepRequested) && (!localGate || !Minds.Models.IsEmpty())){
        if(!Minds.advance(Sim,true)){Seconds=1;break;}
        ++Progress;
        if(Sim.time%720==0 && !gate && !observerGate && !Check && !localGate &&
           !FParse::Param(FCommandLine::Get(),TEXT("StormTrace"))) SaveCamp(true);
        Seconds--;
        if(Check && (Sim.time==180 || Sim.time==360 || Sim.time==540)){
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Weather%d.png"),Sim.time),false,false);
        }
        if(gate && Sim.time==750){
            Panel=false;
            HiddenUI=true;
            Focus={-3,0}; Desired=Zoom=5; Tilt=62;
        }
        if(gate && Sim.time==1140){
            FScreenshotRequest::RequestScreenshot(TEXT("VillageDay.png"),false,false);
        }
        if(gate && Sim.time==1200){
            int detours=0,learned=0,improvements=0,activeJobs=0;
            for(auto& inhabitant:Sim.people){
                detours+=inhabitant.detours;
                learned+=int(inhabitant.skills.count())-1;
                improvements+=int(inhabitant.furniture.count());
                activeJobs+=inhabitant.job.type>=0;
            }
            UE_LOG(LogTemp,Display,TEXT("Village totals: people=%d flood diversions=%d discoveries=%d upgrades=%d active jobs=%d agreements=%d"),
                Sim.size(),detours,learned,improvements,activeJobs,int(Sim.agreements.size()));
        }
        if(Sim.time%60==0){
            UE_LOG(LogTemp,Display,TEXT("Storm t=%d roofs=%d pairs=%d wetA=%.2f"),Sim.time,Sim.roofs(),Sim.pairs,Sim.people[0].wet);
        }
        if(Sim.time==720 && (Check||FParse::Param(FCommandLine::Get(),TEXT("StormTrace")))) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }
    }
    SimMs=(FPlatformTime::Seconds()-simStart)*1000;
    float W=Canvas->SizeX,H=Canvas->SizeY;
    bool review=FParse::Param(FCommandLine::Get(),TEXT("GroveReview"));
    if(review){
        ++CheckFrame;
        Rate=0;
        HiddenUI=true;
        if(CheckFrame==1 || CheckFrame==151){
            Sim=Storm();
            while(Sim.time<(CheckFrame==1?595:361)) Sim.step();
            if(Grove) Grove->Destroy();
            Grove=nullptr;
        }
        int shot=((CheckFrame-1)%150)/50;
        Focus=shot==0?Sim.people[Sim.rain()?1:0].pos:shot==1?Clearing::Point{-9,0}:Clearing::Point{-6,0};
        Zoom=shot==0?104:shot==1?15:6;
        Angle=shot==0?(Sim.rain()?225:153):-12;
        Tilt=shot==0?26:55;
        if(CheckFrame%50==43){
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Grove%s%d.png"),Sim.rain()?TEXT("Rain"):TEXT("Sun"),shot),false,false);
        }
        if(CheckFrame>=301){
            Zoom=6; Focus={-6,0}; Angle=-12; Tilt=55;
        }
        if(CheckFrame==303 || CheckFrame==308){
            HiddenUI=false;
            Debug=CheckFrame==308;
            FScreenshotRequest::RequestScreenshot(Debug?TEXT("GroveDebug.png"):TEXT("GroveHUD.png"),false,false);
        }
        if(CheckFrame==310) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }
    if(!Grove){
        Grove=GetWorld()->SpawnActor<AGrove>();
        Grove->Create(Sim);
    }
    FVector target=Grove->Ground(Focus);
    FRotator view(-Tilt,Angle,0);
    Eye->SetActorLocationAndRotation(target+FVector(0,0,140*FMath::SmoothStep(24.,58.,Zoom))-view.Vector()*60000/Zoom,view);
    {
    TRACE_CPUPROFILER_EVENT_SCOPE(CampVisuals);
    Grove->ClearSight(Eye->GetActorLocation(),target);
    Grove->Sync(Sim,Rate?dt:0,target,Rate);
    }
    if(gate && Sim.time>=1200) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    if(HiddenUI) return;
    if(Panel){
        Observer(W,H,gate);
        return;
    }
    if(!Message.IsEmpty()) DrawText(Message,FLinearColor::White,25,H-32,GEngine->GetSmallFont(),1.1f);
    float mx=0,my=0;
    PC->GetMousePosition(mx,my);
    double closest=FMath::Max(22.,Zoom*1.6);
    int hover=-1;
    for(int i=0;i<Sim.size();i++){
        FVector2D pixel;
        if(!PC->ProjectWorldLocationToScreen(Grove->Character(i),pixel)) continue;
        double d=std::hypot(mx-pixel.X,my-pixel.Y);
        if(d<closest){hover=i;closest=d;}
    }
    if(key(EKeys::LeftMouseButton) && !(my<114 && mx>W-370) && !(Chronicle && mx<465) && !(Inspect && mx>W-415)){
        Inspect=hover>=0;
        if(Inspect){Selected=hover;Page=0;}
        else Following=false;
    }
    auto label=[&](float x,float y,FString msg,FLinearColor c=FLinearColor::White){
        DrawText(msg,c,x,y,GEngine->GetSmallFont(),1.1f);
    };
    FLinearColor Gold(1,.68,.24),Ink(.018,.049,.057,.96),Blue(.39,.87,.71);
    auto panel=[&](float x,float y,float width,float height){
        for(int j=0;j<16;j++){
            float v=FMath::Abs(j-7.5f);
            float pad=8-FMath::Sqrt(64-v*v);
            DrawRect(Ink,x+pad,y+(j<8?j:height-16+j),width-2*pad,1);
        }
        DrawRect(Ink,x,y+8,width,height-16);
    };
    float left=W-300;

    left+=16;
    auto& p=Sim.people[Selected];
    const TCHAR* tasks[]={TEXT("Deciding"),TEXT("Drink"),TEXT("Eat"),TEXT("Rest"),TEXT("Gather"),TEXT("Deliver"),TEXT("Meet at pole"),TEXT("Joint haul"),TEXT("Build"),TEXT("Shelter"),TEXT("Experiment")};
    auto weather=Sim.windy()?TEXT("Wind"):Sim.freeze()?TEXT("Cold"):Sim.rain()?TEXT("Rain"):Sim.time>=Sim.start-120&&Sim.time<Sim.start?TEXT("Clouds"):TEXT("Sun");
    if(!Debug){
        panel(22,22,323,104);
        label(39,34,FString::Printf(TEXT("G E N I S I S    /    %02d"),Sim.size()),Blue);
        DrawText(TEXT("First Storm"),FLinearColor::White,39,55,GEngine->GetLargeFont(),1.1);
        panel(W-342,22,320,86);
        label(W-326,77,FString::Printf(TEXT("%.1fx actual    %d waiting    . step    F follow"),Achieved,Minds.Blocked),Blue);
        label(W-326,42,FString::Printf(TEXT("%02d:%02d   %s"),Sim.time/60,Sim.time%60,weather));
        const int speeds[]={0,1,5,25};
        for(int j=0;j<4;j++){
            float x=W-213+j*46;
            if(Rate==speeds[j]) DrawRect(Blue,x,33,41,36);
            label(x+8,42,j?FString::Printf(TEXT("%dx"),speeds[j]):TEXT("II"),Rate==speeds[j]?Ink:FLinearColor::White);
            if(key(EKeys::LeftMouseButton)&&mx>=x&&mx<x+41&&my>33&&my<69){
                Rate=speeds[j];
                if(!Rate) Minds.StepRequested=false;
            }
        }
        label(39,77,TEXT("F2  /  Village     N  /  Setup"),Blue);
        if(Minds.Failed && !Minds.Strict){
            panel(22,Chronicle?H-49:130,360,32);
            label(39,Chronicle?H-43:136,FString::Printf(TEXT("Continuous   %d errors   rules after 12s"),Minds.Failed),Gold);
        }
        if(Minds.Blocked && Minds.Strict){
            panel(W-342,110,320,36);
            label(W-326,117,FString::Printf(TEXT("Held    #%d    %.1fs    %s"),Minds.Active+1,Minds.Age,*Minds.Status.Left(24)),Gold);
        }
        label(39,106,TEXT("K Chronicle    Tab Inspector    F8 Decisions"),Blue);
        if(Chronicle) Timeline(W,H);
        if(Inspect && !Check){Details(W,H);return;}
        if(!Inspect && hover<0) return;
        int id=hover>=0?hover:Selected;
        auto& person=Sim.people[id];
        panel(22,H-139,298,117);
        label(40,H-122,FString::Printf(TEXT("%s %02d    /    %s"),UTF8_TO_TCHAR(person.name.c_str()),id+1,tasks[person.task]),Blue);
        label(40,H-98,UTF8_TO_TCHAR(person.reason.c_str()));
        label(40,H-75,FString::Printf(TEXT("Wood %d/6     Wet %.0f%%     Work %ds"),person.wood,100*person.wet,180-person.work));
        label(40,H-52,person.helped>=0?FString::Printf(TEXT("Helped %c haul at %ds"),65+person.helped,person.helpedAt):UTF8_TO_TCHAR(person.last.c_str()),Gold);
        if(!Check) return;
    }
    DrawRect(Ink,W-300,0,300,H);
    label(left,20,TEXT("GENISIS    /    FIRST STORM"),Gold);
    label(left,52,FString::Printf(TEXT("%02d:%02d    %dx    %s"),Sim.time/60,Sim.time%60,Rate,Sim.rain()?TEXT("Cold rain"):Sim.time>=Sim.start-120&&Sim.time<Sim.start?TEXT("Clouds"):TEXT("Clear")),Blue);
    label(left,83,FString::Printf(TEXT("%c    %s    |    Load %d"),'A'+Selected,tasks[p.task],p.load),Gold);
    label(left,110,FString::Printf(TEXT("Thirst %.0f   Hunger %.0f   Fatigue %.0f"),100*p.thirst,100*p.hunger,100*p.tired));
    label(left,134,FString::Printf(TEXT("Wet %.0f   Chill %.0f   Mud %.0f"),100*p.wet,100*p.cold,100*Sim.mud),Blue);
    label(left,160,FString::Printf(TEXT("Wood %d/6    Work left %d"),p.wood,180-p.work));
    label(left,184,FString::Printf(TEXT("Roofs %d   Guest %c   Bed %c   %s"),Sim.roofs(),p.guest<0?45:65+p.guest,p.bed<0?45:65+p.bed,Sim.covered(Selected)?TEXT("Dry"):TEXT("Exposed")));
    label(left,545,UTF8_TO_TCHAR(p.reason.c_str()),Gold);
    label(left,568,FString::Printf(TEXT("Known sources %d    Trust %.2f"),int(p.discovered.size()),p.trust));
    label(left,590,TEXT("Two places per roof  /  owner + guest"));
    label(left,210,FString::Printf(TEXT("Deliveries remembered   %d"),p.memory));
    label(left,236,UTF8_TO_TCHAR(p.last.c_str()));
    if(p.helped>=0) label(left,256,FString::Printf(TEXT("Helped %c haul at %ds"),65+p.helped,p.helpedAt),Gold);
    if(p.mealAt) label(left,615,FString::Printf(TEXT("Last meal   %ds"),p.mealAt));
    label(left,280,TEXT("CLEARING LOG"),Gold);
    for(int j=0;j<6;j++) label(left,310+j*22,UTF8_TO_TCHAR(Sim.feed[j].c_str()));
    label(left,470,TEXT("Space pause    1 / 2 / 3 speed"));
    label(left,495,TEXT("Arrows pan    Wheel zoom    Click inspect"));
    label(left,520,TEXT("D demo 731    R random restart"));
    if(Check && Helper>=0 && CheckFrame==10008 && (Selected!=Helper || p.helped<0 || p.helpedAt<=0)){
        UE_LOG(LogTemp,Error,TEXT("Observer failed to select the helper and retrieve a haul"));
    }
    if(Check && (CheckFrame==12 || CheckFrame==24 || (Helper>=0 && CheckFrame==10008))){
        UE_LOG(LogTemp,Display,TEXT("Observer frame=%d t=%d rate=%d focus=%.2f zoom=%.2f selected=%c target=%d helped=%d at=%d last=%s"),
            CheckFrame,Sim.time,Rate,Focus.x,Zoom,65+Selected,Helper,p.helped,p.helpedAt,UTF8_TO_TCHAR(p.last.c_str()));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Observer%d.png"),CheckFrame),false,false);
    }
}
