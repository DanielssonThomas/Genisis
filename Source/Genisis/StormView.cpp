#include "StormView.h"
#include "Grove.h"
#include "Construction/ExtensionReview.h"
#include "Construction/TerritoryReview.h"
#include "Plans/ResidenceReview.h"
#include "Environment/HuntingReview.h"
#include "Environment/KeeperReview.h"
#include "Environment/FishingReview.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "VillageFiles.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Slate/SceneViewport.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

// UE_LOG can be compiled out in Shipping. Mirror the actual test outcomes
// into the isolated run directory only when explicitly requested.
static void AcceptanceReceipt(const FString& name,bool passed){
    if(!FParse::Param(FCommandLine::Get(),TEXT("Receipt"))) return;
    const auto path=FPaths::ProjectSavedDir()/TEXT("Acceptance.txt");
    FFileHelper::SaveStringToFile((passed?name:TEXT("FAIL ")+name)+TEXT("\n"),*path,
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
}

#include "UI/Sheet.h"
#include "UI/Journey.h"
#include "UI/Icons.h"
#include "UI/Portrait.h"
#include "UI/Navigation.inl"
#include "UI/WorldOverview.inl"
#include "Interiors/Camera.inl"
#include "UI/WorldInspection.inl"
#include "UI/Interface.inl"
#include "UI/ResourceCheck.inl"
#include "UI/Inspector.inl"
#include "UI/ModelPicker.inl"
#include "UI/Roster.inl"
#include "UI/DesktopCheck.inl"
#include "UI/ShelterTitleCheck.inl"
#include "UI/CampPartitionCheck.inl"
#include "UI/InteriorCheck.inl"
#include "CampPanel.inl"
#include "UI/Rendering.inl"
#include "Experiment.inl"
#include "Chronicle.inl"
#include "Route.inl"
#include "UI/DisplayCheck.inl"
#include "Release/SoundBudget.inl"
#include "Release/RendererProbe.inl"
#include "Release/SoundRoute.inl"
#include "Selection/Review.inl"
#include "Selection/OpeningWalk.inl"
#include "Lakeside/Review.inl"

AStormMode::AStormMode(){
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    HUDClass=AStormView::StaticClass();
    DefaultPawnClass=nullptr;
}

AStormMode& AStormView::Camp() const {
    return *GetWorld()->GetAuthGameMode<AStormMode>();
}
void AStormView::SaveCamp(bool automatic){
    Camp().SaveCamp(automatic);
}
void AStormView::LoadCamp(bool automatic){
    Camp().LoadCamp(automatic);
    Panel=true;
}
void AStormMode::FinishSave(){
    if(!Saving.IsValid()) return;
    auto result=Saving.Get();
    Saving=TFuture<FString>();
    if(!result.IsEmpty()) Message=result;
}
void AStormMode::Write(Storm copy,bool automatic){
    int delay=0;
    if(FParse::Param(FCommandLine::Get(),TEXT("TickCheck")))
        FParse::Value(FCommandLine::Get(),TEXT("CheckpointDelay="),delay);
    Saving=Async(EAsyncExecution::ThreadPool,[copy=std::move(copy),automatic,delay]() mutable {
        if(delay>0) FPlatformProcess::Sleep(FMath::Min(delay,1000)*.001f);
        auto result=Clearing::VillageFiles::save(copy,automatic);
        return automatic && result==TEXT("Camp saved")?FString():result;
    });
}
void AStormMode::SaveCamp(bool automatic){
    if(LoadRequest>=0){Message=TEXT("Restore queued");return;}
    Clearing::VillageFiles::identify(Sim);
    if(Saving.IsValid()){
        if(!automatic){
            QueuedSave.Emplace(Sim);
            Message=TEXT("Latest manual checkpoint queued");
        }
        return;
    }
    if(!automatic) Message=TEXT("Saving camp...");
    Write(Sim,automatic);
}
void AStormMode::LoadCamp(bool automatic){
    Rate=0;
    Minds.StepRequested=false;
    LoadRequest=int(automatic);
    Message=TEXT("Waiting for checkpoint");
}
void AStormMode::PollStorage(){
    if(Saving.IsValid() && !Saving.IsReady()) return;
    FinishSave();
    if(QueuedSave.IsSet()){
        Write(MoveTemp(QueuedSave.GetValue()),false);
        QueuedSave.Reset();
    } else if(LoadRequest>=0){
        Message=Clearing::VillageFiles::load(Sim,LoadRequest!=0,LoadId,LoadEarlier,Setup);
        LoadEarlier=false;
        LoadId.Empty();
        LoadRequest=-1;
        if(Message==TEXT("Camp restored")){
            Minds.invalidate(Sim);
            Seconds=0;
            Rate=0;
            Setup=false;
            ++Restores;
        }
    }
}
void AStormMode::ShareGpu(bool active){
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
void AStormMode::StopSpeech(){
    if(Speaker.IsValid()){
        if(FPlatformProcess::IsProcRunning(Speaker)) FPlatformProcess::TerminateProc(Speaker);
        FPlatformProcess::CloseProc(Speaker);
        Speaker=FProcHandle();
    }
    if(!VoiceJob.IsEmpty()) IFileManager::Get().Delete(*VoiceJob);
    VoiceJob.Empty();
}
bool AStormMode::SpeechBusy(){
    if(FParse::Param(FCommandLine::Get(),TEXT("SoundBudget"))) return false;
    if(RendererRequested() || SoundCheck) return false;
    if(Setup || !Sim.hold || !Voices || FParse::Param(FCommandLine::Get(),TEXT("NoSound"))){
        if(Speaker.IsValid()) StopSpeech();
        return false;
    }
    if(Speaker.IsValid()){
        if(FPlatformProcess::IsProcRunning(Speaker) && FPlatformTime::Seconds()-VoiceStarted<90) return true;
        int32 code=-1;
        if(!FPlatformProcess::GetProcReturnCode(Speaker,&code) || code) Message=TEXT("Voice unavailable / continuing with text");
        StopSpeech();
    }
    if(!Rate || Spoken==int(Sim.transcript.size())) return false;
    Spoken=int(Sim.transcript.size());
    auto& line=Sim.transcript.back();
    auto exe=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("VoiceRuntime/Python/python.exe"));
    auto script=FPaths::ConvertRelativePathToFull(FPaths::ProjectConfigDir()/TEXT("Voice.py"));
    VoiceJob=FPaths::CreateTempFilename(FPlatformProcess::UserTempDir(),TEXT("GenisisVoice"),TEXT(".txt"));
    auto data=FString::Printf(TEXT("%u\n%s"),Sim.people[line.actor].voiceId,UTF8_TO_TCHAR(line.words.c_str()));
    if(FFileHelper::SaveStringToFile(data,*VoiceJob,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
        auto args=FString::Printf(TEXT("-B \"%s\" \"%s\""),*script,*VoiceJob);
        Speaker=FPlatformProcess::CreateProc(*exe,*args,false,true,true,nullptr,0,nullptr,nullptr);
    }
    VoiceStarted=FPlatformTime::Seconds();
    if(Speaker.IsValid()) return true;
    StopSpeech();Voices=false;Message=TEXT("Local speech runtime missing");
    return false;
}
void AStormMode::EndPlay(const EEndPlayReason::Type reason){
    if(SoundCheck){
        StopRenderer(*this);
        Super::EndPlay(reason);
        return;
    }
    StopSpeech();
    ShareGpu(false);
    FinishSave();
    if(QueuedSave.IsSet()) {Write(MoveTemp(QueuedSave.GetValue()),false);FinishSave();}
    if(!Minds.Tape.finish(Sim)){UE_LOG(LogTemp,Error,TEXT("Replay write failed"));}
    Super::EndPlay(reason);
}
void AStormView::ApplyFidelity(bool routeDefaults){
    const bool m1=FParse::Param(FCommandLine::Get(),TEXT("LakeM1Light"));
    if(Eye){
        auto& post=Eye->GetCameraComponent()->PostProcessSettings;
        post.bOverride_AmbientOcclusionIntensity=true;
        post.AmbientOcclusionIntensity=m1?.8f:(Fidelity>=2?1.14f:.85f);
    }
    if(routeDefaults) return; // The historical route supplies engine scalability directly.
    const auto& level=Meadow::Levels[Graphics.Resolution];
    const auto& shadow=Meadow::Levels[Graphics.Shadow];
    auto set=[](const TCHAR* name,float value){
        if(auto* var=IConsoleManager::Get().FindConsoleVariable(name)) var->Set(value,ECVF_SetByGameSetting);
    };
    set(TEXT("r.ScreenPercentage"),level.Scale);
    set(TEXT("r.AntiAliasingMethod"),level.AA);
    bool shadows=(EnvironmentEffects&Meadow::Shadows)!=0;
    bool indirect=(EnvironmentEffects&Meadow::Lighting)!=0;
    bool reflective=(EnvironmentEffects&Meadow::Reflections)!=0;
    set(TEXT("r.ShadowQuality"),shadows?shadow.Shadow:0);
    set(TEXT("r.ContactShadows"),shadows && Graphics.Shadow>=2);
    set(TEXT("r.VolumetricFog"),(EnvironmentEffects&Meadow::Atmosphere)!=0);
    set(TEXT("r.AmbientOcclusionLevels"),indirect?2:1);
    set(TEXT("r.SSGI.Quality"),indirect?2:1);
    set(TEXT("r.Shadow.MaxResolution"),shadow.ShadowSize);
    set(TEXT("r.Shadow.MaxCSMResolution"),shadow.ShadowSize);
    set(TEXT("r.Shadow.RadiusThreshold"),.003f);
    set(TEXT("r.Streaming.MipBias"),Meadow::Levels[Graphics.Textures].TextureBias);
    set(TEXT("r.MaxAnisotropy"),Meadow::Levels[Graphics.Textures].Anisotropy);
    set(TEXT("r.Tonemapper.Sharpen"),m1?(level.AA==2?.45f:.12f):(level.AA==2?.26f:.08f));
    set(TEXT("r.SSR.Quality"),reflective?4:0);
    if(Eye){
        auto& post=Eye->GetCameraComponent()->PostProcessSettings;
        post.bOverride_ReflectionMethod=true;
        post.bOverride_DynamicGlobalIlluminationMethod=true;
        post.DynamicGlobalIlluminationMethod=indirect?EDynamicGlobalIlluminationMethod::ScreenSpace:EDynamicGlobalIlluminationMethod::None;
        post.ReflectionMethod=reflective?EReflectionMethod::ScreenSpace:EReflectionMethod::None;
        post.bOverride_ScreenSpaceReflectionQuality=true;
        post.ScreenSpaceReflectionQuality=100;
        post.bOverride_ScreenSpaceReflectionMaxRoughness=true;
        post.ScreenSpaceReflectionMaxRoughness=.65f;
        post.bOverride_ColorGain=true;
        post.ColorGain=m1 && Fidelity==3?FVector4(1.035,1.,.98,1):FVector4(1,1,1,1);
        post.bOverride_ColorContrast=true;
        post.ColorContrast=Fidelity>=2?(m1?FVector4(1.06,1.055,1.04,1):FVector4(.99,.995,1.,1)):FVector4(1,1,1,1);
        post.bOverride_BloomIntensity=true;
        post.BloomIntensity=.14f;
    }
    if(Grove && !Grove->Reconfigure(Graphics,EnvironmentEffects)){Grove->Destroy(); Grove=nullptr;}
}

void AStormView::BeginPlay(){
    Super::BeginPlay();
    if(FParse::Param(FCommandLine::Get(),TEXT("SoundBudget"))) return;
    const bool diagnostic=SoundRouteRequested();
    if(diagnostic && !SoundRouteAllowed(GetWorld())) return;
    FParse::Value(FCommandLine::Get(),TEXT("WoodlandDensity="),WoodlandDensity);
    WoodlandDensity=FMath::Clamp(WoodlandDensity,.35,1.65);
    if(!diagnostic){
        if(auto* viewport=GetWorld()->GetGameViewport()){
            auto& closing=viewport->OnWindowCloseRequested();
            if(!closing.IsBound()) closing.BindWeakLambda(this,[this](){return !Roster.guard();});
        }
    }
    if(diagnostic){
        Fidelity=RenderPreset=1;
        Graphics.Preset(Fidelity);
        EnvironmentEffects=Meadow::Effects[Fidelity];
    } else ReadDisplay(DisplaySection);
    if(FParse::Value(FCommandLine::Get(),TEXT("Fidelity="),Fidelity)){
        Fidelity=FMath::Clamp(Fidelity,0,3);
        Graphics.Preset(Fidelity);
        EnvironmentEffects=Meadow::Effects[Fidelity];
        CustomGraphics=false;
    }
    if(FParse::Value(FCommandLine::Get(),TEXT("EnvironmentEffects="),EnvironmentEffects)){
        EnvironmentEffects&=Meadow::AllEffects;
        CustomGraphics|=EnvironmentEffects!=Meadow::Effects[Fidelity];
    }
    Eye=GetWorld()->SpawnActor<ACameraActor>();
    int routeSpeed=0;
    ApplyFidelity(diagnostic || FParse::Value(FCommandLine::Get(),TEXT("Route="),routeSpeed));
    auto* lens=Eye->GetCameraComponent();
    lens->SetFieldOfView(32);
    auto& settings=lens->PostProcessSettings;
    settings.bOverride_AutoExposureMethod=true;
    settings.AutoExposureMethod=AEM_Manual;
    settings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    settings.AutoExposureApplyPhysicalCameraExposure=false;
    settings.bOverride_AutoExposureBias=true;
    settings.AutoExposureBias=-2.1f;
    lens->bConstrainAspectRatio=false;
    settings.bOverride_MotionBlurAmount=true;
    settings.MotionBlurAmount=0;
    settings.bOverride_VignetteIntensity=true;
    settings.VignetteIntensity=.16f;
    GetOwningPlayerController()->SetViewTarget(Eye);
    if(!diagnostic && !FParse::Param(FCommandLine::Get(),TEXT("OpeningWalk"))) StartRoute();
}

void AStormView::EndPlay(const EEndPlayReason::Type reason){
    if(Trial && Trial->LoadHandle.IsValid()) FCoreDelegates::OnSyncLoadPackage.Remove(Trial->LoadHandle);
    if(auto* viewport=GetWorld()->GetGameViewport()){
        auto& closing=viewport->OnWindowCloseRequested();
        if(closing.IsBoundToObject(this)) closing.Unbind();
    }
    Roster.release();
    Super::EndPlay(reason);
}

void AStormView::FollowSubject(double dt){
    auto& Sim=Camp().Sim;
    if(Following && (!InConversation || ManualCamera)){
        Clearing::Point destination=Sim.people[Selected].pos;
        // Camera follows the interpolated visual. Simulation may already be
        // a full stride or an entire bound ahead of the displayed pose.
        if(Grove && Inspect && Grove->Locate(Sim,Current(),destination) &&
            (Inspected==Subject::Resident || Inspected==Subject::Wildlife)){
            FVector shown=Inspected==Subject::Resident?Grove->Character(Selected):Grove->Animal(ObjectIndex);
            destination={shown.Y*.01,-shown.X*.01};
        }
        Focus.x=FMath::FInterpTo(Focus.x,destination.x,dt,9.);
        Focus.y=FMath::FInterpTo(Focus.y,destination.y,dt,9.);
    }
}

void AStormView::PlaceEye(double dt,FVector& target,FRotator& view){
    double distance=60000/Zoom;
    RoomCamera(Camp().Sim,dt,target,view,distance);
    Eye->SetActorLocationAndRotation(target-view.Vector()*distance,view);
}

void AStormView::DrawHUD(){
    auto& owner=Camp();
    if(FParse::Param(FCommandLine::Get(),TEXT("SoundBudget"))) return;
    if(SoundRouteRequested()){
        if(owner.SoundCheck && !owner.Finished) DrawSoundRoute(FPlatformTime::Seconds());
        return;
    }
    auto& Sim=owner.Sim;
    auto& Minds=owner.Minds;
    static const bool openingWalk=FParse::Param(FCommandLine::Get(),TEXT("OpeningWalk"));
    if(openingWalk && (!owner.Opening || !OpeningWalkReview())) return;
    Minds.ensureSlots(Sim.size());
    auto& Setup=owner.Setup;
    auto& Rate=owner.Rate;
    auto& Seconds=owner.Seconds;
    auto& Message=owner.Message;
    double stamp=FPlatformTime::Seconds();
    UIDelta=FMath::Clamp(float(stamp-UIStamp),0.f,.066f);
    UIStamp=stamp;
    if(FParse::Param(FCommandLine::Get(),TEXT("CampPartitionCheck"))){
        CampPartitionCheck();
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("UIReview"))) InterfaceCheck();
    if(FParse::Param(FCommandLine::Get(),TEXT("DesktopCheck"))) DesktopCheck();
    if(FParse::Param(FCommandLine::Get(),TEXT("DisplayCheck"))) DisplayCheck();
    if(FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))) InspectionCheck();
    if(FParse::Param(FCommandLine::Get(),TEXT("ShelterTitleCheck"))) ShelterTitleCheck();
    if(FParse::Param(FCommandLine::Get(),TEXT("ResourceCheck"))) ResourceCheck();
    const bool interiorGate=FParse::Param(FCommandLine::Get(),TEXT("InteriorCheck"));
    if(interiorGate) InteriorCheck();
    const bool lake=FParse::Param(FCommandLine::Get(),TEXT("Lakeside"));
    if(lake && !LakeFrame){
        Setup=false;
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeAtlas"))){
            int worldSeed=731;
            FParse::Value(FCommandLine::Get(),TEXT("LakeSeed="),worldSeed);
            const bool original=FParse::Param(FCommandLine::Get(),TEXT("LakeLegacyAtlas"));
            Sim=Clearing::Storm(worldSeed,false,8,Clearing::Forest,false,original?0:2);
            Clearing::VillageFiles::definitions(Sim);
            Sim.settle();
            Sim.explored.set();
            Sim.time=360;
            Sim.start=605; Sim.end=699;
        }else if(FParse::Param(FCommandLine::Get(),TEXT("LakeField"))){
            int population=8;
            FParse::Value(FCommandLine::Get(),TEXT("LakePopulation="),population);
            Sim=Clearing::Storm(473,false,FMath::Clamp(population,1,Clearing::PublicPopulation));
            Clearing::VillageFiles::definitions(Sim);
            Sim.settle();
            if(FParse::Param(FCommandLine::Get(),TEXT("LakeMature"))){
                for(int ticks=0;Sim.time<1200 && ticks<12000;ticks++) Sim.step();
                UE_LOG(LogTemp,Display,TEXT("Aged camp t=%d roofs=%d"),Sim.time,Sim.roofs());
            }else if(!FParse::Param(FCommandLine::Get(),TEXT("ConstructionBench")) &&
                     !FParse::Param(FCommandLine::Get(),TEXT("ConstructionStory")) &&
                     !FParse::Param(FCommandLine::Get(),TEXT("ConstructionTour"))) Sim.time=285;
        }else Sim=Clearing::Lakeside::opening();
        Rate=0; owner.Voices=false;
        if(FCString::Strifind(FCommandLine::Get(),TEXT("-LakeOutput="))){
            RenderPreset=3;
            FParse::Value(FCommandLine::Get(),TEXT("LakeRange="),RenderPreset);
            RenderPreset=FMath::Clamp(RenderPreset,0,3);
            UE_LOG(LogTemp,Display,TEXT("Survey range=%d population=%d terrain=%d"),DrawMetres[RenderPreset],Sim.size(),Sim.terrainVersion);
        }
        Focus=Clearing::Lakeside::Meeting;
        Angle=0; Tilt=26; Zoom=Desired=69;
        InConversation=ManualCamera=true;
        OldFocus=Focus; OldTilt=Tilt; OldZoom=Zoom;
        Recreate();
    }
    if(SeenRestore!=owner.Restores){SeenRestore=owner.Restores;Panel=false;Recreate();}
    using namespace Clearing;
    auto* PC=GetOwningPlayerController();
    Traverse=WorldOpen || (Setup && !Form.focus && !Form.menu && !ModelMenu && !Roster.typing() && DeleteId.IsEmpty());
    int page=WorldOpen?4+WorldTab:SettingsPage?3:VillageTab;
    if(!Traverse || page!=FocusPage || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        FocusIndex=-1;
    if(Traverse && PC->WasInputKeyJustPressed(EKeys::Tab) && ControlCount){
        bool reverse=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
        FocusIndex=(FMath::Max(reverse?0:-1,FocusIndex)+ControlCount+(reverse?-1:1))%ControlCount;
    }
    FocusPage=page;
    ControlCount=0;
    if(!Setup) PreviewWorld.Reset();
    if(RouteRate && !Trial) Route();
    PC->bShowMouseCursor=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("WorldLibraryCheck"))){
        if(!CheckFrame++){
            bool passed=VillageFiles::libraryCheck();
            if(FParse::Param(FCommandLine::Get(),TEXT("CharterCheck"))){
                passed=passed && VillageFiles::charterCheckpoint();
                UE_LOG(LogTemp,Display,TEXT("Charter and survey checkpoint: %s provider calls=%d"),passed?TEXT("PASS"):TEXT("FAIL"),Minds.Calls);
            }
            AcceptanceReceipt(TEXT("WorldLibrary"),passed && !Minds.Calls);
            UE_LOG(LogTemp,Display,TEXT("Library gate: %s"),passed?TEXT("PASS"):TEXT("FAIL"));
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("KeeperCheck"))){
        if(!CheckFrame++){
            Clearing::Storm camp;
            const bool passed=Clearing::KeeperReview::cycle(camp) && !Minds.Calls;
            AcceptanceReceipt(TEXT("Keeper"),passed);
            UE_LOG(LogTemp,Display,TEXT("Keeper gate: %s provider calls=%d"),passed?TEXT("PASS"):TEXT("FAIL"),Minds.Calls);
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StorageCheck"))){
        if(!CheckFrame++){
            bool passed=VillageFiles::storageCheck();
            AcceptanceReceipt(TEXT("Storage"),passed && !Minds.Calls);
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
    if(FParse::Param(FCommandLine::Get(),TEXT("ActivityCheck"))){
        if(!CheckFrame++){
            Setup=false;Rate=0;Sim=Storm(731,false,8);Sim.settle();
            Sim.turns=0;
            const Task actions[]={Gather,Drink,Eat,Walk,Build,Deliver,Rest,Study};
            for(int i=0;i<8;i++){
                Sim.people[i].task=actions[i];
                Sim.people[i].pos={double(i%4)*2-3,i<4?1.5:-1.5};
            }
            Zoom=Desired=26;
        }
        if(CheckFrame==25) FScreenshotRequest::RequestScreenshot(TEXT("Activities.png"),false,false);
        if(CheckFrame>26 && !FScreenshotRequest::IsScreenshotRequested()) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }
    const bool firesideGate=FParse::Param(FCommandLine::Get(),TEXT("FiresideCheck"));
    const bool localGate=FParse::Param(FCommandLine::Get(),TEXT("LocalCheck")) || firesideGate;
    if(localGate && !Minds.ForcedOffline && Setup){
        Setup=false;
        Sim=Storm(731,false,firesideGate?3:1);
        if(firesideGate){
            Sim.settle();
            ChatTab=1;
        }
        Chronicle=true;
        Desired=Zoom=10;
        Minds.Locked=false;
        Minds.Strict=!FParse::Param(FCommandLine::Get(),TEXT("ContinuousCheck"));
        Minds.scan(firesideGate);
        Rate=25;
        Inspect=!firesideGate;
        Following=!firesideGate;
        Page=7;
    }
    if(localGate && !Minds.ForcedOffline && ((CheckFrame>2 && !Minds.Pending.IsValid() && Minds.Models.IsEmpty()) || (Sim.modelDecisions>=(firesideGate?6:3) && (Sim.time>0 || firesideGate)) || Minds.Failed>=3 || ++CheckFrame>18000)){
        if(!GatePicture){
            GatePicture=true;
            Rate=0;
            UE_LOG(LogTemp,Display,TEXT("Local gate models=%d calls=%d failed=%d task=%d time=%d status=%s"),Sim.modelDecisions,Minds.Calls,Minds.Failed,int(Sim.people[0].task),Sim.time,*Minds.Status);
            FScreenshotRequest::RequestScreenshot(firesideGate?TEXT("Fireside.png"):TEXT("Decision.png"),false,false);
        } else if(!FScreenshotRequest::IsScreenshotRequested()){
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
    }
    if(Setup){
        if(!StartedDiscovery && !Minds.ForcedOffline){
            StartedDiscovery=true;
            Minds.Locked=false;
            Minds.scan(true,true);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DecisionCheck")) && !CheckFrame){
            bool passed=Council::fixtures();
            UE_LOG(LogTemp,Display,TEXT("Decision fixtures: %s"),passed?TEXT("PASS"):TEXT("FAIL"));
            SettingsPage=true;
            if(Minds.OpeningLimit) DecisionTab=2;
            Sim=Storm(WorldSeed,false,Count);
            CheckFrame=1;
        }
        if(!Minds.ForcedOffline && Minds.Active<0 && Minds.Pending.IsValid()){
            CampUI::Sheet loading(*this,Canvas);
            loading.box(0,0,loading.w,loading.h,CampUI::Ink);
            loading.text(0,loading.h/2,loading.w,TEXT("Finding available models ..."),CampUI::Mint,16,true,1);
            return;
        }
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
            AcceptanceReceipt(TEXT("Observer"),pass);
            UE_LOG(LogTemp,Display,TEXT("Observer gate: %s time=%d selected=%d follow=%d inspector=%d timeline=%d calls=%d"),
                pass?TEXT("PASS"):TEXT("FAIL"),Sim.time,Selected+1,int(Following),int(Inspect),int(Chronicle),Minds.Calls);
            FScreenshotRequest::RequestScreenshot(TEXT("Chronicle.png"),false,false);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("RateCheck"))){
            // Keep the original pause, step and follow assertions before
            // continuing through the real keyboard speed controls.
            press(238,EKeys::K);
            constexpr int rates[]={1,5,25};
            const FKey buttons[]={EKeys::One,EKeys::Two,EKeys::Three};
            for(int j=0;j<3;++j){
                int begin=244+j*120;
                press(begin,buttons[j]);
                if(CheckFrame==begin) RateStart=Sim.time;
                if(CheckFrame==begin+118){
                    bool ok=Rate==rates[j] && Sim.time>RateStart && !Minds.Calls && Following;
                    AcceptanceReceipt(FString::Printf(TEXT("Rate%d"),rates[j]),ok);
                    UE_LOG(LogTemp,Display,TEXT("Rate key %s requested=%d actual=%d advanced=%d calls=%d"),
                        ok?TEXT("PASS"):TEXT("FAIL"),rates[j],Rate,Sim.time-RateStart,Minds.Calls);
                }
            }
            press(606,EKeys::SpaceBar);
            if(CheckFrame==610) RateStart=Sim.time;
            if(CheckFrame==646){
                bool ok=!Rate && Sim.time==RateStart && !Minds.Calls;
                AcceptanceReceipt(TEXT("Pause"),ok);
                UE_LOG(LogTemp,Display,TEXT("Pause key %s t=%d calls=%d"),ok?TEXT("PASS"):TEXT("FAIL"),Sim.time,Minds.Calls);
                UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
            }
        }else if(CheckFrame==242) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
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
    auto key=[&](FKey K){return !ModelMenu && !HelpOpen && PC->WasInputKeyJustPressed(K);};
    if(WorldOpen){
        if(Grove) Grove->Highlight({},Current());
        WorldOverview();
        if(!WorldOpen) Rate=ResumeRate;
        return;
    }

    // A restore or restart destroys Grove before HUD navigation. Never use
    // an old roster index in the replacement world.
    if(!Grove){
        EnteredRoom=CameraRoom={};
        RoomProgress=0;
    }
    const bool leaveRoom=CameraRoom && !Panel && !HelpOpen && !PauseMenu && !QuitAfterSave &&
        (key(EKeys::Escape) || key(EKeys::Enter));
    if(leaveRoom) ChooseRoom({});
    // Let the topmost surface consume Escape before the pause menu.
    if(!leaveRoom && !QuitAfterSave && key(EKeys::Escape) && !SettingsPage && !Panel &&
       (PauseMenu || HiddenUI || Debug || (!HelpOpen && !Inspect && !Chronicle))){
        PauseMenu=!PauseMenu;
        if(PauseMenu){ResumeRate=Rate;Rate=0;Minds.StepRequested=false;}
        else Rate=ResumeRate;
    }
    if(PauseMenu){
        if(Grove) Grove->Highlight({},Current());
        using namespace CampUI;
        Sheet ui(*this,Canvas);
        float px=(ui.w-320)/2,py=(ui.h-447)/2;
        ui.panel(px,py,320,447);
        ui.heading(px+22,py+27,270,TEXT("PAUSED"));
        if(QuitAfterSave && !owner.Saving.IsValid() && !owner.QueuedSave.IsSet()){
            QuitAfterSave=false;
            if(Message==TEXT("Camp saved")){UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);return;}
        }
        ui.click&=!QuitAfterSave;
        if(ui.button(px+20,py+47,280,40,TEXT("Resume"),true)){PauseMenu=false;Rate=ResumeRate;}
        if(ui.button(px+20,py+96,280,40,TEXT("Save world"))) SaveCamp(false);
        if(ui.button(px+20,py+145,280,40,TEXT("Save and close"))){SaveCamp(false);QuitAfterSave=true;}
        if(ui.button(px+20,py+194,280,40,TEXT("Main menu without saving"))){PauseMenu=false;NewCamp();}
        if(ui.button(px+20,py+243,280,40,owner.Voices?TEXT("Local voices   On"):TEXT("Local voices   Off"))) owner.Voices=!owner.Voices;
        if(ui.button(px+20,py+292,280,40,owner.PaceDialogue?TEXT("Dialogue   Follow speed"):TEXT("Dialogue   Read at 1x"))){
            owner.PaceDialogue=!owner.PaceDialogue;
            GConfig->SetBool(TEXT("Genisis.Playback"),TEXT("PaceDialogue"),owner.PaceDialogue,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        if(ui.button(px+20,py+341,280,40,TEXT("Exit game without saving"))){
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);return;
        }
        ui.text(px+20,py+410,280,Message,Gold,11);
        return;
    }
    if(!Panel && key(EKeys::M)){
        owner.Voices=!owner.Voices;
        Message=owner.Voices?TEXT("Local speech on"):TEXT("Speech off");
    }
    if(!SettingsPage && key(EKeys::SpaceBar)){
        Rate=Rate?0:1;
        if(!Rate) Minds.StepRequested=false;
    }
    if(!SettingsPage && key(EKeys::One)) Rate=1;
    if(!SettingsPage && key(EKeys::Two)) Rate=5;
    if(!SettingsPage && key(EKeys::Three)) Rate=25;
    if(key(EKeys::N)){NewCamp();return;}
    if(key(EKeys::F2)){Panel=!Panel;SettingsPage=false;}
    if(SettingsPage && !Panel) SettingsPage=false;
    if(key(EKeys::F8)){Panel=true;Rate=0;Minds.StepRequested=false;}
    if(!Inspect || (!Panel && (key(EKeys::Tab) || key(EKeys::LeftBracket) || key(EKeys::RightBracket))))
        Inspected=Subject::Resident;
    if(!leaveRoom && !Panel && Inspect && Inspected==Subject::Site && key(EKeys::Enter)){
        FHomeRoom main{ObjectIndex};
        if(main.complete(Sim)) ChooseRoom(main);
    }
    if(!Panel && key(EKeys::F)){EnteredRoom={};Following=!Following;Inspect=true;if(Following) ManualCamera=true;}
    if(key(EKeys::Home) && !Panel){Focus=Inspected==Subject::Resident?Sim.people[Selected].pos:ObjectSpot;Following=false;}
    if(key(EKeys::K) && !Panel){Chronicle=!Chronicle;Offset=0;}
    if(key(EKeys::Tab) && !Panel){Page=Inspect?(Page+1)%9:0;Inspect=true;InspectorMore=false;}
    if(!Panel && key(EKeys::LeftBracket)) Selected=CampUI::cycleResident(Sim,Selected,-1);
    if(!Panel && key(EKeys::RightBracket)) Selected=CampUI::cycleResident(Sim,Selected,1);
    if(!Panel && !SettingsPage && Inspect && Inspected==Subject::Resident && Page==0 && Selected>=0 && Selected<Sim.size()){
        if(key(EKeys::G)) CivicMotion=CivicMotion%Clearing::Charter::Recognize+1;
        auto& law=Sim.councilFor(Selected).charter;
        if(key(EKeys::J)){
            if(CivicMotion==Charter::Recall || CivicMotion==Charter::Pledge || CivicMotion>=Charter::Cooperate) ++RecallIndex;
            else if(CivicMotion==Charter::SurveyVote) SurveyLimit=SurveyLimit==Survey::crewLimit?2:SurveyLimit+1;
            else CivicRules=(CivicRules+1)%4;
        }
        if(key(EKeys::V)){
            int rules=CivicMotion<=Clearing::Charter::Crown?CivicRules:0;
            if(CivicMotion==Charter::SurveyVote) rules=SurveyLimit;
            if(CivicMotion==Charter::HuntLimit) rules=CivicRules&1;
            int officer=CivicMotion==Charter::Recall?law.recallCandidate(RecallIndex):-1;
            if(CivicMotion==Charter::Pledge) officer=Sim.markerPlanner(Selected,RecallIndex);
            if(CivicMotion>=Charter::Cooperate) officer=Sim.associationPartner(Selected,RecallIndex);
            if(Sim.convene(Selected,CivicMotion,rules,officer)) Minds.Tape.civic(Sim,Selected,CivicMotion,rules,officer);
            else Message=TEXT("Check duties, meeting, office and grants");
        }
    }
    if(key(EKeys::Period) && !Panel && !Rate){Seconds=1;Minds.StepRequested=true;}
    if(!SettingsPage) for(auto button:{EKeys::T,EKeys::C,EKeys::I}) if(key(button)) WeatherInput(button);
    if(!SettingsPage && key(EKeys::F5)){SaveCamp(false);Panel=true;}
    if(!SettingsPage && (key(EKeys::F9)||key(EKeys::F10))){
        LoadCamp(key(EKeys::F10));
    }
    if(!SettingsPage && (key(EKeys::R)||key(EKeys::D))){
        Sim=key(EKeys::R)?Storm(FMath::Rand(),false,Sim.size(),Sim.biome,Sim.equal,Storm::ContinentalTerrain,Sim.density):Storm();
        Message=VillageFiles::definitions(Sim);
        if(!Sim.legacy) Sim.settle();
        Focus={};
        EnteredRoom=CameraRoom={};
        RoomProgress=0;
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
    if(lake && ReviewPixel.X>=0) ReviewPointer(ReviewPixel);
    CampUI::Sheet pointer(*this,Canvas);
    bool overOverlay=!HiddenUI && ((Chronicle && pointer.over(18,80,308,LogHeight)) ||
        (Inspect && pointer.over(pointer.w-326,80,308,InspectorHeight)) ||
        pointer.over(18,18,434,34) || pointer.over(pointer.w-338,18,320,34) ||
        pointer.over(18,pointer.h-50,128,32));
    if(!Panel && !HelpOpen && !overOverlay){
        if(key(EKeys::MouseScrollUp)) Desired=FMath::Min(110.,Desired*1.2);
        if(key(EKeys::MouseScrollDown)) Desired=FMath::Max(.16,Desired/1.2);
    }
    double dt=GetWorld()->GetDeltaSeconds();
    if(InConversation!=Sim.talking()){
        InConversation=Sim.talking();
        if(InConversation) ManualCamera=false;
        if(InConversation){
            OldFocus=Focus;OldZoom=Desired;OldTilt=Tilt;
            if(Sim.listener<0){Chronicle=true;ChatTab=1;ChatOffset=ChatPage=0;}
        }
        else if(!ManualCamera){Focus=OldFocus;Desired=OldZoom;Tilt=OldTilt;}
    }
    // Indoor dialogue uses the room blend over the unchanged exterior pose.
    // Avoid the ordinary dialogue recentre and its one-frame jump on return.
    if(InConversation && !ManualCamera && !FHomeRoom::dialogue(Sim) && !CameraRoom){
        Point center=Sim.meetingCenter(Sim.meetingCamp);
        if(Sim.listener>=0){
            auto a=Sim.people[Sim.initiator].pos,b=Sim.people[Sim.listener].pos;
            center={(a.x+b.x)*.5,(a.y+b.y)*.5};
            if(Sim.third>=0){
                auto c=Sim.people[Sim.third].pos;
                center={(a.x+b.x+c.x)/3,(a.y+b.y+c.y)/3};
            }
        }
        Focus.x=FMath::FInterpTo(Focus.x,center.x,dt,6.);
        Focus.y=FMath::FInterpTo(Focus.y,center.y,dt,6.);
        Desired=Sim.listener>=0?39:Sim.size()>12?25:32;
        Tilt=FMath::FInterpTo(Tilt,40.,dt,5.);
    }
    Zoom=FMath::FInterpTo(Zoom,Desired,dt,9.);
    auto down=[&](FKey button){return int(!Panel && !HelpOpen && PC->IsInputKeyDown(button));};
    if(!Panel) Angle+=dt*70*(down(EKeys::E)-down(EKeys::Q));
    Tilt=FMath::Clamp(Tilt+dt*42*(down(EKeys::PageUp)-down(EKeys::PageDown)),26.,81.);
    FVector move=FRotator(0,Angle,0).RotateVector(FVector(down(EKeys::Up)-down(EKeys::Down),down(EKeys::Right)-down(EKeys::Left),0))*dt*500/Zoom;
    float cursorX=0,cursorY=0;
    if(!Panel && !overOverlay && down(EKeys::MiddleMouseButton) && PC->GetMousePosition(cursorX,cursorY)){
        if(DraggingMap){
            double metresPerPixel=1200.*tan(16.*PI/180.)/(Zoom*FMath::Max(1,Canvas->SizeX));
            move+=FRotator(0,Angle,0).RotateVector(FVector((cursorY-DragY)/sin(Tilt*PI/180.),DragX-cursorX,0))*metresPerPixel;
        }
        DraggingMap=true;DragX=cursorX;DragY=cursorY;
        Following=false;ManualCamera=true;
    } else DraggingMap=false;
    if(Panel) move=FVector::ZeroVector;
    if(!move.IsNearlyZero()){
        Following=false;
        if(CameraRoom) ChooseRoom({});
    }
    FollowSubject(dt);
    const double extent=Sim.mapRadius()-20.;
    Focus.x=FMath::Clamp(Focus.x+move.Y,-extent,extent);
    Focus.y=FMath::Clamp(Focus.y-move.X,-extent,extent);
    if((Check||gate) && LastCapture!=Sim.time){
        LastCapture=Sim.time;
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
    }
    float W=Canvas->SizeX,H=Canvas->SizeY;
    bool review=FParse::Param(FCommandLine::Get(),TEXT("GroveReview"));
    bool poseReview=review && Fidelity==3 && FParse::Param(FCommandLine::Get(),TEXT("DetailReview"));
    bool strideReview=poseReview && CheckFrame>=309 && !FParse::Param(FCommandLine::Get(),TEXT("CharacterGallery"));
    const bool gallery=review && FParse::Param(FCommandLine::Get(),TEXT("CharacterGallery"));
    double galleryHeight=0;
    const bool environment=review && FParse::Param(FCommandLine::Get(),TEXT("EnvironmentReview"));
    const bool huntingReview=review && FParse::Param(FCommandLine::Get(),TEXT("HuntingReview"));
    const bool fishingReview=review && FParse::Param(FCommandLine::Get(),TEXT("FishingReview"));
    if(fishingReview){
        ++CheckFrame;
        Rate=0;
        HiddenUI=false;
        const int bank=FMath::Min(Clearing::fishCount-1,(CheckFrame-1)/90);
        const int frame=CheckFrame-90*bank;
        if(frame==1){
            Sim=Clearing::FishingReview::opening(bank);
            if(Grove) Grove->Destroy();
            Grove=nullptr;
            Selected=0;
        }
        Focus=Sim.fishingBank(bank);
        const bool atSea=bank==Clearing::coastBank;
        if(atSea) Focus.x+=4;
        Desired=Zoom=atSea?22:55;
        // East maps to +Y and south to -X. Look across each water.
        Angle=bank==0?-90.:bank==1?180.:73.;
        Tilt=29;
        const auto& fish=Clearing::fishKinds[bank];
        if(frame%10==0 && frame<=10*(1+fish.practice)){
            if(!Clearing::FishingReview::cast(Sim))
                UE_LOG(LogTemp,Error,TEXT("Fishing review failed to choose Eat on bank %d"),bank);
        }
        if(frame==60){
            const bool ok=Clearing::FishingReview::storeAndReload(Sim,bank);
            UE_LOG(LogTemp,Display,TEXT("Fishing review %s / %s / stock %d / practice %d"),
                ok?TEXT("PASS"):TEXT("FAIL"),UTF8_TO_TCHAR(fish.name),Sim.shoals[bank].units,Sim.people[0].casts);
        }
        if(frame==75){
            const TCHAR* captures[]={TEXT("LakeCatch.png"),TEXT("RiverCatch.png"),TEXT("CoastCatch.png")};
            FScreenshotRequest::RequestScreenshot(captures[bank],true,false);
        }
        if(CheckFrame==90*Clearing::fishCount) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }else if(huntingReview){
        ++CheckFrame;
        Rate=0;
        HiddenUI=false;
        if(CheckFrame==1){
            Sim=Clearing::HuntingReview::opening();
            if(Grove) Grove->Destroy();
            Grove=nullptr;
        }
        // Approach, a continuous reservation, then the ordinary offline fallback.
        if(CheckFrame>=40 && CheckFrame<=100 && (CheckFrame-40)%15==0){
            Sim.waiting[0]=Sim.hunting();
            Sim.step();
        }
        if(CheckFrame==108){
            Sim.waiting[0]=false;
            Sim.fallback[0]=true;
            Sim.step();
        }
        if(CheckFrame==146){
            Sim.step();
            Sim.fallback[0]=false;
        }
        Focus=Sim.people[0].pos;
        Focus.x+=1.3;
        Desired=Zoom=55;
        Angle=92;
        Tilt=29;
        if(CheckFrame==30 || CheckFrame==90 || CheckFrame==135 || CheckFrame==180){
            const auto* label=CheckFrame==30?TEXT("Approach"):CheckFrame==90?TEXT("Decision"):
                CheckFrame==135?TEXT("Choice"):TEXT("Outcome");
            UE_LOG(LogTemp,Display,TEXT("Hunting review %s / time %d / %s / scout %.2f"),label,
                Sim.time,UTF8_TO_TCHAR(Sim.instinct.c_str()),Sim.people[1].pos.x);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Hunting%s.png"),label),false,false);
        }
        if(CheckFrame==188) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }else if(environment){
        ++CheckFrame;
        Rate=0;
        HiddenUI=true;
        if(CheckFrame==1){
            Sim=Storm(731,false,8);
            Sim.settle();
            Sim.explored.set();
            if(Grove) Grove->Destroy();
            Grove=nullptr;
        }
        int scene=FMath::Min(2,(CheckFrame-1)/60);
        Sim.time=scene==0?115:scene==1?268:690;
        Focus={0,0};
        Zoom=scene==0?14:scene==1?28:41;
        Angle=scene==0?30:128;
        Tilt=scene==0?35:23;
        if(CheckFrame%60==54){
            const TCHAR* views[]={TEXT("Morning"),TEXT("Clearing"),TEXT("Firelight")};
            FScreenshotRequest::RequestScreenshot(FString(views[scene])+TEXT(".png"),false,false);
        }
        if(CheckFrame==180) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    } else if(gallery){
        // Isolated, paused presentation of the actual eight selectable styles.
        constexpr int views=6,frames=12;
        int view=(CheckFrame/frames)%views,style=CheckFrame/(frames*views);
        if(style>=8){
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
            return;
        }
        HiddenUI=true;
        Rate=0;
        if(!view && CheckFrame%frames==0){
            Sim=Storm(731,false,1);
            auto& resident=Sim.people[0];
            resident.style=style;
            resident.female=style%2!=0;
            resident.pos={-1,0};
            resident.task=Clearing::Think;
            if(Grove) Grove->Destroy();
            Grove=nullptr;
        }
        auto& model=Sim.people[0];
        model.outfit=view==4?Clearing::Outfit::Winter:view==5?Clearing::Outfit::Unclothed:Clearing::Outfit::Summer;
        Focus=model.pos;
        const double angles[]={151,242,22,151,151,151};
        Angle=angles[view];
        Tilt=view<3?10:14;
        Zoom=view<3?160:81;
        galleryHeight=view<3?149:96;
        if(CheckFrame%frames==frames-2){
            const TCHAR* labels[]={TEXT("Front"),TEXT("Profile"),TEXT("Back"),TEXT("Summer"),TEXT("Winter"),TEXT("Bare")};
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Design%d-%s.png"),style+1,labels[view]),false,false);
        }
        ++CheckFrame;
    } else if(review){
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
        if(FParse::Param(FCommandLine::Get(),TEXT("DetailReview"))){
            if(CheckFrame<=50){
                auto& outfit=Sim.people[0].outfit;
                if(CheckFrame==1) outfit=Clearing::Outfit::Winter;
                if(CheckFrame==18) FScreenshotRequest::RequestScreenshot(TEXT("Winter.png"),false,false);
                if(CheckFrame==21) outfit=Clearing::Outfit::Unclothed;
                if(CheckFrame==30) FScreenshotRequest::RequestScreenshot(TEXT("Unclothed.png"),false,false);
                if(CheckFrame==33) outfit=Clearing::Outfit::Summer;
                if(Fidelity==3 && CheckFrame==49)
                    FScreenshotRequest::RequestScreenshot(TEXT("Portrait.png"),false,false);
            }
            if(shot==0){Zoom=Fidelity==3 && CheckFrame>=45 && CheckFrame<=50?145:78; Tilt=19; Angle=153;}
            if(Fidelity==3 && CheckFrame==191){
                Sim=Storm();
                while(Sim.time<361) Sim.step();
            }
            if(Fidelity==3 && CheckFrame>150 && CheckFrame<=190){
                auto& model=Sim.people[0];
                Focus=model.pos;
                model.task=CheckFrame<=161?Clearing::Rest:CheckFrame<=173?Clearing::Gather:Clearing::Deliver;
                model.tool=true;
                model.load=CheckFrame>173?1:0;
                if(CheckFrame==159 || CheckFrame==171 || CheckFrame==186)
                    FScreenshotRequest::RequestScreenshot(CheckFrame==159?TEXT("Seated.png"):
                        CheckFrame==171?TEXT("Gathering.png"):TEXT("Hauling.png"),false,false);
            }
            if(shot==1){Focus={-21,4};Zoom=67; Tilt=16; Angle=-49;}
        }
        if(CheckFrame<=300 && CheckFrame%50==43){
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
        if(strideReview){
            auto& walker=Sim.people[0];
            walker.task=Clearing::Walk;
            walker.load=0;
            if(CheckFrame==310 || CheckFrame==340){
                ++Sim.time;
                walker.pos.x+=CheckFrame==310?1.3:2.6;
            }
            Focus=walker.pos;
            Focus.x-=(CheckFrame<340?1.3:2.6)*(1.-((CheckFrame-310)%30+1)/30.);
            Zoom=74;Angle=154;Tilt=16;
            if(CheckFrame==334 || CheckFrame==354)
                FScreenshotRequest::RequestScreenshot(CheckFrame==334?TEXT("Walking.png"):TEXT("Running.png"),false,false);
        }
        if(CheckFrame==(poseReview?365:310)) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }
    if(lake) LakeReview();
    if(Trial && !Finished) MeasureTrial();
    const double visualStart=Trial?FPlatformTime::Seconds():0;
    const bool audit=(review && CheckFrame%30==1) || (lake && LakeFrame%30==1);
    auto state=audit?Sim.snapshot():std::string{};
    // Offline fixtures can replace the simulation outside the setup and
    // restore handlers. Recreate scene components before the first sync.
    if(Grove && !Grove->FitsRoster(Sim)){
        Grove->Destroy();
        Grove=nullptr;
    }
    if(!Grove){
        Grove=GetWorld()->SpawnActor<AGrove>();
        Grove->Create(Sim,Graphics,EnvironmentEffects);
        Grove->SetRange(DrawMetres[RenderPreset]);
#if WITH_EDITOR
        if(review || lake) FAssetCompilingManager::Get().FinishAllCompilation();
        if(lake && GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
    }
    Grove->Compose(Eye->GetCameraComponent()->PostProcessSettings,Zoom);
    FVector target=Grove->Ground(Focus);
    if(gallery) target.Z+=galleryHeight-140;
    if(review && (Zoom==78 || strideReview)) target.Z-=44;
    if(review && Zoom==67) target.Z=24;
    if(environment && Zoom==41) target.Z-=53;
    if(lake && (Sim.bankStone>=0 || FParse::Param(FCommandLine::Get(),TEXT("LakeField")))) target.Z-=52*FMath::SmoothStep(24.,58.,Zoom);
    else if(InConversation) target.Z+=84;
    if(lake && (FParse::Param(FCommandLine::Get(),TEXT("LakeHare")) ||
        (Zoom==133 && (FParse::Param(FCommandLine::Get(),TEXT("LakeOrbit")) || FParse::Param(FCommandLine::Get(),TEXT("LakeProof")))))) target.Z-=51;
    if(lake && FParse::Param(FCommandLine::Get(),TEXT("LakeGarden"))){
        if(Zoom>100) target.Z+=41;
        else if(Zoom>60) target.Z-=52;
        else if(Zoom==26) target.Z+=189;
        else if(Zoom==22) target.Z+=260;
        else if(Zoom==45 && Focus.x<-14) target.Z+=34;
    }
    if(lake && (FParse::Param(FCommandLine::Get(),TEXT("ConstructionTour")) ||
                FParse::Param(FCommandLine::Get(),TEXT("ConstructionContacts")) ||
                FParse::Param(FCommandLine::Get(),TEXT("ConstructionAtlas")))){
        if(Zoom>=32) target.Z+=90;
    }
    int bodyStudy=0;
    if(lake && FParse::Value(FCommandLine::Get(),TEXT("MotionStudy="),bodyStudy)){
        if(bodyStudy==4) target.Z-=48;
        if(bodyStudy==5) target.Z-=33;
        if(bodyStudy>=12 && bodyStudy<=15) target.Z-=bodyStudy==13?47:23;
    }
    if(lake && FParse::Param(FCommandLine::Get(),TEXT("EcoFox"))) target.Z-=51;
    if(lake && FParse::Param(FCommandLine::Get(),TEXT("EcoDetail"))){
        if(Zoom==22) target.Z+=190;
        if(Zoom==128 || Zoom==96) target.Z-=55;
    }
    FRotator view(-Tilt,Angle,0);
    target.Z+=review && Zoom==67?0.:140*FMath::SmoothStep(24.,58.,Zoom);
    PlaceEye(dt,target,view);
    {
    TRACE_CPUPROFILER_EVENT_SCOPE(CampVisuals);
    Grove->ClearSight(Eye->GetActorLocation(),target,CameraRoom || InConversation || (Following && Inspect));
    Grove->Prioritize(Current());
    int study=0;
    if(lake) FParse::Value(FCommandLine::Get(),TEXT("MotionStudy="),study);
    bool foxStudy=lake && FParse::Param(FCommandLine::Get(),TEXT("EcoFox"));
    bool poses=study>0 && study!=9 && study!=10 && study!=16;
    const bool mixed=lake && FCString::Strifind(FCommandLine::Get(),TEXT("-MotionView=3"));
    if(lake && FParse::Param(FCommandLine::Get(),TEXT("ConstructionTour")))
        Grove->Sync(Sim,1./12,target,6);
    else if(lake && FParse::Param(FCommandLine::Get(),TEXT("ConstructionContacts")))
        Grove->Sync(Sim,1./30,target,1);
    else if(lake && StoryRate)
        Grove->Sync(Sim,1./30,target,StoryRate);
    else {
        const double frameDelta=huntingReview?1./30:foxStudy?1./24:(environment || strideReview || poses)?1./30:Rate || mixed?dt:0;
        Grove->Sync(Sim,frameDelta,target,huntingReview || strideReview || poses || mixed?1:Rate,Trial?&Trial->Costs:nullptr);
    }
    if(Trial) Trial->Visual=1000*(FPlatformTime::Seconds()-visualStart);
    if(audit){
        if(state!=Sim.snapshot()){UE_LOG(LogTemp,Error,TEXT("Rendering changed simulation state"));}
        else UE_LOG(LogTemp,Display,TEXT("Graphics invariant PASS frame %d state %08x"),lake?LakeFrame:CheckFrame,FCrc::MemCrc32(state.data(),int32(state.size())));
    }
    }
    if(gate && Sim.time>=1200) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    if(Inspect && (!Grove->Locate(Sim,Current(),ObjectSpot) ||
       (Inspected==Subject::Wildlife && InspectedAnimal && Sim.beasts[ObjectIndex].id!=InspectedAnimal)))
        Inspect=Following=false;
    if(openingWalk) OpeningWalkCamera();
    if(HiddenUI || Panel){
        UnderCursor={};
        Grove->Highlight({},HiddenUI?Picking::Target{}:Current());
    }
    if(HiddenUI) return;
    if(Panel){
        Observer(W,H,gate);
        return;
    }
    LastMenu=-1;
    OverSpeech=false;

    {
        using namespace CampUI;
        Sheet ui(*this,Canvas);
        Icons.resize(Sim.size());
        TrustFlash.resize(Sim.size());
        for(int i=0;i<Sim.size();i++){
            if(!Sim.member(i)) continue;
            auto& resident=Sim.people[i];
            auto& icon=Icons[i];
            int symbol=resident.task;
            if(resident.job.type>=100) symbol=Build;
            if(resident.job.type==80) symbol=Eat;
            if(icon.intent!=symbol){
                icon.intent=symbol;icon.began=UIStamp;
            }
            int need=resident.thirst>=.73?Drink:resident.hunger>=.73?Eat:resident.tired>=.73?Rest:resident.cold>=.73?99:0;
            if(icon.need!=need){icon.need=need;icon.warning=UIStamp;}
            FVector2D pixel;
            if(!PC->ProjectWorldLocationToScreen(Grove->Character(i)+FVector(0,0,124),pixel)) continue;
            float cx=pixel.X/ui.scale,cy=pixel.Y/ui.scale;
            auto& flash=TrustFlash[i];
            flash.points.resize(Sim.size());
            for(int j=0;j<Sim.size();j++) if(i!=j && Sim.member(j)){
                int value=FMath::RoundToInt(resident.ties[j].trust*100.);
                if(flash.identity==resident.voiceId && value!=flash.points[j]){
                    flash.change=value-flash.points[j];
                    flash.other=j;
                    flash.start=UIStamp;
                }
                flash.points[j]=value;
            }
            flash.identity=resident.voiceId;
            if(Sim.hold && Sim.transcript.back().actor==i){
                auto& line=Sim.transcript.back();
                float lo=Chronicle?336.f:10.f;
                float hi=ui.w-(Inspect?660.f:334.f);
                float left=FMath::Clamp(cx-162,lo,FMath::Max(lo,hi));
                float tall=44+18*ui.wrap(296,str(line.words)).Num();
                float top=FMath::Clamp(cy-tall-6,90.f,ui.h-tall-12);
                if(cy<tall+90) top=ui.h-tall-75;
                OverSpeech|=ui.over(left,top,324,tall);
                ui.panel(left,top,324,tall);
                FString title=str(resident.name);
                if(line.replyTo) title+=TEXT("   /   Reply to ")+str(Sim.people[Sim.transcript[line.replyTo-1].actor].name)+TEXT(" #")+number(line.replyTo);
                else title+=TEXT("   /   ")+str(line.choice);
                ui.text(left+14,top+18,296,title,line.tone<0?Gold:line.tone>0?Mint:Muted,12,true);
                ui.paragraph(left+14,top+40,296,str(line.words),Paper);
                continue;
            }
            if(Zoom<1.15 && Sim.fireside) continue;
            bool thinking=Minds.busy(i) && Minds.Waiting[i];
            if(thinking || (!InConversation && symbol!=Think && UIStamp-icon.began<3.2)){
                ui.activity(cx,cy-20,thinking?Think:symbol,thinking?float(fmod(UIStamp,2.)):float(UIStamp-icon.began));
                cy-=40;
            }
            if(!InConversation && need && UIStamp-icon.warning<3.2){
                ui.activity(cx,cy-20,need,float(UIStamp-icon.warning));
                ui.text(cx+8,cy-32,14,TEXT("!"),Gold,14,true,1);
            }
        }
    }
    Interface();
    Grove->Highlight(UnderCursor,Current());
    if((Sim.fireside || huntingReview || fishingReview) && (!HelpOpen || fishingReview)){
        using namespace CampUI;
        Sheet overlay(*this,Canvas);
        if(fishingReview && !Sim.people[0].lots.empty()){
            const auto& lot=Sim.people[0].lots.front();
            if(lot.group==Clearing::Inventory::FoodGroup::Fish){
                const float left=(overlay.w-340)/2;
                overlay.panel(left,92,340,56);
                overlay.text(left+16,120,308,FString(TEXT("Catch   /   "))+str(lot.name()),Gold,13,true,1);
            }
        }
        if(Sim.combatant>=0 && Sim.time-Sim.encounterAt<6){
            float left=(overlay.w-500)/2;
            overlay.panel(left,92,500,112);
            auto& survivor=Sim.people[Sim.combatant];
            FString title=str(survivor.name)+TEXT("  /  Encounter resolved");
            if(Sim.tactical()){
                int actor=Sim.turnActor();
                title=Sim.hunting()?
                    FString::Printf(TEXT("Game   /   %d s   /   "),Sim.time):
                    FString::Printf(TEXT("Clock held   /   Round %d   /   "),Sim.turnRound);
                if(actor<0) title+=TEXT("Resolving");
                else title+=str(Sim.people[actor].name)+TEXT(" deciding");
            }
            overlay.text(left+16,107,470,title,Gold,13,true);
            FString detail=str(Sim.instinct);
            if(Sim.hunting() && Sim.turnActor()>=0){
                detail+=TEXT("   /");
                for(auto& action:Sim.tacticalMenu(Sim.turnActor())) detail+=TEXT("  ")+str(action.action);
            }
            overlay.paragraph(left+16,131,468,detail+(Rate || huntingReview?TEXT(""):TEXT("   Space to resume")),Paper);
        }
        for(int i=0;i<Sim.size();i++){
            if(!Sim.member(i)) continue;
            auto& flash=TrustFlash[i];
            float age=float((UIStamp-flash.start)/2.8);
            if(age<0 || age>=1 || flash.other<0 || flash.other>=Sim.size()) continue;
            FVector2D pixel;
            if(!PC->ProjectWorldLocationToScreen(Grove->Character(i)+FVector(0,0,132),pixel)) continue;
            auto color=flash.change>0?Mint:Gold;
            color.A=FMath::Min(1.f,(1-age)*3);
            FString label=FString::Printf(TEXT("%+d trust  "),flash.change)+str(Sim.people[flash.other].name);
            float x=pixel.X/overlay.scale-90,y=pixel.Y/overlay.scale-18-age*68;
            overlay.box(x,y-12,180,24,FLinearColor(.025f,.055f,.065f,.9f*color.A),9);
            overlay.text(x,y,180,label,color,12,true,1);
        }
    }
    auto& p=Sim.people[Selected];
    if(Check && Helper>=0 && CheckFrame==10008 && (Selected!=Helper || p.helped<0 || p.helpedAt<=0)){
        UE_LOG(LogTemp,Error,TEXT("Observer failed to select the helper and retrieve a haul"));
    }
    if(Check && (CheckFrame==12 || CheckFrame==24 || (Helper>=0 && CheckFrame==10008))){
        UE_LOG(LogTemp,Display,TEXT("Observer frame=%d t=%d rate=%d focus=%.2f zoom=%.2f selected=%c target=%d helped=%d at=%d last=%s"),
            CheckFrame,Sim.time,Rate,Focus.x,Zoom,65+Selected,Helper,p.helped,p.helpedAt,UTF8_TO_TCHAR(p.last.c_str()));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Observer%d.png"),CheckFrame),false,false);
    }
}

void AStormMode::BeginPlay(){
    Super::BeginPlay();
    int32 daily=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("CallsPerDay="),daily) && daily>0) Minds.OpeningLimit=daily;
    if(FParse::Param(FCommandLine::Get(),TEXT("SoundBudget"))){
        Voices=false;
        Minds.ForcedOffline=true;
        SetActorTickEnabled(false);
        RejectSoundBudget(GetWorld());
        return;
    }
    if(SoundRouteRequested()){
        Voices=false;
        Minds.ForcedOffline=true;
        Minds.Locked=true;
        SoundCheck=true;
        if(!SoundRouteAllowed(GetWorld())) StopSoundRoute(*this,TEXT("invalid launch"));
        else if(RendererRequested() && !BeginRenderer(*this)) StopSoundRoute(*this,TEXT("renderer guard"));
        return;
    }
    GConfig->GetBool(TEXT("Genisis.Playback"),TEXT("PaceDialogue"),PaceDialogue,GGameUserSettingsIni);
    if(FParse::Param(FCommandLine::Get(),TEXT("FieldTrial"))) PaceDialogue=FParse::Param(FCommandLine::Get(),TEXT("PaceDialogue"));
    Minds.ForcedOffline=FParse::Param(FCommandLine::Get(),TEXT("OfflineLock"));
    if(FParse::Param(FCommandLine::Get(),TEXT("OpeningWalk"))){
        Minds.ForcedOffline=true;
        Voices=false;
        Opening.Emplace();
        if(!Opening->Configure()) Opening->Finish(*this,TEXT("invalid flags or non-isolated output"));
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("CampPartitionCheck"))){
        Minds.ForcedOffline=true;
        Voices=false;
        Rate=0;
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StormTrace"))){
        Setup=false;
        Rate=16;
    }
}

void AStormMode::Tick(float dt){
    Super::Tick(dt);
    if(FParse::Param(FCommandLine::Get(),TEXT("CampPartitionCheck"))) return;
    if(Opening){
        if(Finished) return;
        // Start simulation sets 1x. Hold the opening frame until the same
        // bracket-selection and follow actions used by a player have settled.
        if(!Setup && !CompletedSteps && Opening->Phase!=FOpeningWalk::EPhase::Walk) Rate=0;
        if(++Opening->Frames>21600 || !Minds.ForcedOffline || Minds.Calls || Sim.modelDecisions){
            Opening->Finish(*this,TEXT("frame budget or offline invariant"));
            return;
        }
    }
    if(SoundCheck && (Setup || Finished)) return;
    if(!SoundCheck) PollStorage();
    bool voicing=!SoundCheck && SpeechBusy();
    bool local=false;
    if(!Minds.Locked && !Minds.ForcedOffline)
        for(int i=0;i<Sim.size() && !local;i++) local=!Minds.effective(i).IsEmpty();
    ShareGpu(local);
    // Exercise the real fractional Tick branch with a ready fake reply and
    // fixed accumulated time. A slow editor frame must not cross a step here.
    if(FParse::Param(FCommandLine::Get(),TEXT("HandoffCheck"))){
        ++TickFrame;
        dt=0;
        if(TickFrame==1){
            Setup=false;
            Rate=0;
            Seconds=.25;
            TickPassed=Clearing::Council::queuedFixture(Sim,Minds);
            Minds.Next=0;
        }
        if(TickFrame==2){
            TickPassed&=!Minds.Calls && Sim.time==1 && Sim.phaseIndex==1;
            Rate=1;
        }
        if(TickFrame==3){
            TickPassed&=Minds.Calls==1 && Minds.Active==0 && Minds.Arrivals==2;
        }
        if(TickFrame==4){
            TickPassed&=Minds.Calls==1 && Minds.Pending.IsValid() && !Minds.Completed &&
                !Sim.modelDecisions && Sim.time==1 && Sim.phaseIndex==1 && Seconds==.25;
            UE_LOG(LogTemp,Display,TEXT("Handoff gate: %s time=%d calls=%d completed=%d"),
                TickPassed?TEXT("PASS"):TEXT("FAIL"),Sim.time,Minds.Calls,Minds.Completed);
            AcceptanceReceipt(TEXT("Handoff"),TickPassed);
            UKismetSystemLibrary::QuitGame(this,GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);
            return;
        }
    }
    const bool tickGate=FParse::Param(FCommandLine::Get(),TEXT("TickCheck"));
    if(tickGate && TickFrame<7){
        ++TickFrame;
        if(TickFrame==1){
            Setup=false;
            Sim=Storm(731,false,1);
            Rate=0;
            Minds.Strict=true;
            // Force a synthetic pending generation without ever installing a transport model.
            Minds.Locked=false;
            Minds.ForcedOffline=false;
            Minds.Global=Minds.Pinned=TEXT("fixture");
            Minds.Next=FPlatformTime::Seconds()+3600;
        }
        if(TickFrame==2 || TickFrame==5){
            Seconds=1;
            Minds.StepRequested=true;
        }
        if(TickFrame==3){
            TickPassed&=Sim.time==0 && Minds.StepRequested && Minds.Waiting[0] && Minds.Blocked==1;
            Minds.Active=0;
            Minds.Snapshot=Sim.options(0);
            Clearing::Reply reply;
            reply.Action={"drink",0};
            reply.Serial=Minds.Serial;
            reply.Actor=1;
            Minds.Pending=MakeFulfilledPromise<Clearing::Reply>(MoveTemp(reply)).GetFuture();
        }
        if(TickFrame==4){
            TickPassed&=Sim.time==1 && Sim.modelDecisions==1 && !Minds.StepRequested;
            Minds.Locked=true;
            Minds.ForcedOffline=true;
            Minds.invalidate(Sim);
        }
        if(TickFrame==7){
            int delay=0;
            if(FParse::Value(FCommandLine::Get(),TEXT("CheckpointDelay="),delay) && delay>0){
                SaveCamp(false);
                Sim.people[0].giving=.375;
                SaveCamp(false);
                LoadCamp(false);
                TickPassed&=Saving.IsValid() && QueuedSave.IsSet() && !Restores;
                return;
            }
        }
    }
    if(tickGate && TickFrame==7 && LoadRequest<0){
            ++TickFrame;
            int delay=0;
            if(FParse::Value(FCommandLine::Get(),TEXT("CheckpointDelay="),delay) && delay>0){
                TickPassed&=Restores==1 && Sim.people[0].giving==.375;
                UE_LOG(LogTemp,Display,TEXT("Overlap gate: delay=%d ms frames=%d restored=%d"),delay,StorageFrames,Restores);
            }
            TickPassed&=Sim.time==2 && !Rate && !Minds.Calls && !Minds.StepRequested;
            AcceptanceReceipt(TEXT("Tick"),TickPassed);
            UE_LOG(LogTemp,Display,TEXT("Tick gate: %s time=%d models=%d calls=%d"),TickPassed?TEXT("PASS"):TEXT("FAIL"),Sim.time,Sim.modelDecisions,Minds.Calls);
            UKismetSystemLibrary::QuitGame(this,GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);
    }
    if(Setup || LoadRequest>=0 || Finished){
        if(tickGate && LoadRequest>=0) ++StorageFrames;
        Minds.advance(Sim,false);
        return;
    }
    const auto* args=FCommandLine::Get();
    const bool Check=FParse::Param(args,TEXT("StormCheck"));
    const bool gate=FParse::Param(args,TEXT("VillageCheck"));
    const bool observerGate=FParse::Param(args,TEXT("ObserverCheck"));
    const bool localGate=FParse::Param(args,TEXT("LocalCheck")) || FParse::Param(args,TEXT("FiresideCheck"));

    if(!SoundCheck && FParse::Param(FCommandLine::Get(),TEXT("RecordRun")) && !Minds.Tape.out.is_open() && !Finished){
        auto path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Replays")/(FGuid::NewGuid().ToString()+TEXT(".txt")));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(path),true);
        Minds.Tape.begin(*path,Sim);
        UE_LOG(LogTemp,Display,TEXT("Replay %s"),*path);
        if(!Minds.Tape.out.is_open()) Message=TEXT("Cannot write replay");
    }
    double simStart=FPlatformTime::Seconds();
    {
    TRACE_CPUPROFILER_EVENT_SCOPE(CampStep);
    // Keep a small catch-up window at 25x. Run every proposal, perception
    // cohort and turn in order. Never jump the clock past a blocked decision.
    const int speed=Sim.talking() && !PaceDialogue?FMath::Min(1,Rate):Rate;
    Seconds=FMath::Min(Seconds+dt*speed,4.);
    auto perceive=[&](){
        while(!Sim.tactical() && Sim.phaseIndex<5 && Seconds>=(Sim.phaseIndex+1)*.2) Sim.sense();
    };
    perceive();
    Elapsed+=dt;
    if((!Rate && !Minds.StepRequested) || Seconds<1 || (localGate && Minds.Models.IsEmpty())){
        if(Rate>0 && Seconds<1 && !(voicing && Sim.hold==1))
            Minds.serviceLocalQueue(Sim);
        else Minds.advance(Sim,false);
    }
    while(Seconds>=1 && (Rate || Minds.StepRequested) && (!localGate || !Minds.Models.IsEmpty())){
        if(voicing && Sim.hold==1){Seconds=1;break;}
        const int before=Sim.time;
        if(!Minds.advance(Sim,true)){
            Seconds=1;
            if(Minds.ProviderPaused){
                Rate=0;Minds.StepRequested=false;
                Message=TEXT("ChatGPT stopped. F8 for details or Space to retry.");
                Minds.ProviderPaused=false;
            }
            break;
        }
        ++Progress;
        WorldProgress+=Sim.time-before;
        ++CompletedSteps;
        if(Opening){
            Opening->Sample(Sim);
            // Pause only at checkpoints and terminal observations.
            if(Opening->Pause()) Rate=0;
        }
        if(SoundCheck){
            if(!Clearing::SoundRoute::fullRoster(Sim)){
                StopSoundRoute(*this,TEXT("invalid roster"));
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck step ns=%lld step=%d before=%d time=%d phase=%d decisions=%d"),
                int64(FPlatformTime::Seconds()*1.e9),CompletedSteps,before,Sim.time,Sim.phaseIndex,Sim.decisions);
        }
        if(!SoundCheck && !Sim.tactical() && !Sim.talking() && Sim.time>0 && Sim.time%720==0 && !tickGate && !gate && !observerGate && !Check && !localGate &&
           !FParse::Param(FCommandLine::Get(),TEXT("StormTrace"))) SaveCamp(true);
        Seconds--;
        if(!PaceDialogue && Sim.talking()) Seconds=FMath::Min(Seconds,.4);
        if(Seconds>=1 && !voicing && Sim.hold && Voices && Spoken!=int(Sim.transcript.size()))
            voicing=SpeechBusy();
        if(Opening) break;
        if(Seconds>=1) perceive();
        if(!Sim.talking() && Sim.time%60==0){
            UE_LOG(LogTemp,Display,TEXT("Storm t=%d roofs=%d pairs=%d wetA=%.2f"),Sim.time,Sim.roofs(),Sim.pairs,Sim.people[0].wet);
        }
        if(Sim.time==720 && (Check||FParse::Param(FCommandLine::Get(),TEXT("StormTrace")))) UKismetSystemLibrary::QuitGame(this,GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);
    }
    }
    if(Elapsed>=1){
        Achieved=Progress/Elapsed;
        WorldSpeed=WorldProgress/Elapsed;
        Elapsed=0;Progress=WorldProgress=0;
    }
    SimMs=(FPlatformTime::Seconds()-simStart)*1000;
}
