#include "Misc/CoreDelegates.h"
#include "RHIStats.h"

// Use the ordinary playable world, .step() and configured kit. No hand-placed
// roofs, weather overrides, visibility cheats or provider during the lead-in.
void AStormView::StartTrial(const TCHAR* args){
    auto& owner=Camp();
    FFieldTrial& run=Trial.Emplace();
    FString scene,camera;
    FParse::Value(args,TEXT("Scene="),scene);
    FParse::Value(args,TEXT("Viewpoint="),camera);
    FParse::Value(args,TEXT("Warmup="),run.Warmup);
    FParse::Value(args,TEXT("TrialSeconds="),run.Seconds);
    run.Warmup=FMath::Clamp(run.Warmup,1,120);
    run.Seconds=FMath::Clamp(run.Seconds,2,7200);
    run.Local=FParse::Param(args,TEXT("TrialLocal")) && !FParse::Param(args,TEXT("OfflineLock"));
    if(camera==TEXT("Close")) run.Camera=FFieldTrial::EView::Close;
    if(camera==TEXT("Overview")) run.Camera=FFieldTrial::EView::Overview;
    if(camera==TEXT("Travel")) run.Camera=FFieldTrial::EView::Travel;
    for(const TCHAR* name:{TEXT("r.DynamicRes.OperationMode"),TEXT("r.VSync"),TEXT("t.MaxFPS")}){
        if(auto* var=IConsoleManager::Get().FindConsoleVariable(name)) var->Set(0,ECVF_SetByCommandline);
    }
    ApplyFidelity();
    owner.Rate=0;
    owner.Setup=owner.Voices=false;
    const bool early=scene==TEXT("Early");
    const int steps=early?260:scene==TEXT("Building")?929:6400;
    owner.Sim=Storm(early?473:44,false,early?8:30);
    owner.Message=Clearing::VillageFiles::definitions(owner.Sim);
    if(!owner.Message.IsEmpty() || SamplePath.IsEmpty()){
        UE_LOG(LogTemp,Error,TEXT("Missing trial destination or invalid shelter definitions"));
        Finished=owner.Finished=true;
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
        return;
    }
    owner.Sim.settle();
    for(int i=0;i<steps;i++) owner.Sim.step();
    if(run.Local){
        owner.Minds.Locked=false;
        owner.Minds.scan(false,true); // Local-only verification, never subscription discovery.
    }
    run.Buffer=TEXT("phase,wall_s,world_s,calls,decisions,accepted,requests,errors,speed,frame_ms,game_ms,render_ms,gpu_ms,rss_mib,ram_free_mib,vram_mib,vram_free_mib,sim_ms,visual_ms,actor_ms,loads,width,height,tier,scale,people,roofs,wildlife,talking,tactical,rain,day,backlog,draws,primitives,wildlife_ms,building_ms,queue,completed,save_pending,zoom,components,start_utc_ms\n");
    run.LoadHandle=FCoreDelegates::OnSyncLoadPackage.AddWeakLambda(this,[this](const FString&){++Trial->Loads;});
}

void AStormView::MeasureTrial(){
    auto& run=Trial.GetValue();
    auto& owner=Camp();
    auto& minds=owner.Minds;
    const auto& s=owner.Sim;
    const double now=FPlatformTime::Seconds();
    if(!run.Start){
        run.Start=now;
        const auto utc=FDateTime::UtcNow();
        run.EpochMs=utc.ToUnixTimestamp()*1000+utc.GetMillisecond();
    }
    // Keep creation and all first-use costs in the stream. Start the fixed
    // warmup only once a scene exists, even after an unusually slow first frame.
    if(!run.Ready && Grove) run.Ready=now;
    const double wall=now-run.Start;
    const bool base=!run.Base && run.Ready && now-run.Ready>=run.Warmup;
    bool stop=run.Base && now-run.Base>=run.Seconds;
    if(base){
        run.Base=now;
        if(run.Local){
            const FString model=TEXT("qwen3-vl:4b-instruct");
            if(minds.Models.Contains(model) && !minds.ForcedOffline) minds.Global=model;
            else{
                UE_LOG(LogTemp,Error,TEXT("Verified local model not available"));
                stop=true;
            }
        }
        owner.Rate=RouteRate;
    }
    if(now>=run.NextMemory){
        run.Components=Grove?Grove->GetComponents().Num():0;
        const auto memory=FPlatformMemory::GetStats();
        run.ResidentMiB=int(memory.UsedPhysical>>20);
        run.FreeMiB=int(memory.AvailablePhysical>>20);
        const auto gpu=Clearing::GpuCapacity::sample();
        if(gpu.Total>0){
            run.VideoMiB=int(gpu.Used*1024);
            run.VideoFreeMiB=int(gpu.Available*1024);
        }
        run.NextMemory=now+1;
    }
    // DrawHUD-to-DrawHUD elapsed time. The previous presentation and latest
    // available engine timers may be offset by the pipelined renderer.
    const auto ms=[](uint32 cycles){return FPlatformTime::ToMilliseconds(cycles);};
    static auto* scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    run.Buffer.Appendf(TEXT("%s,%.6f,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%.5f,%.5f,%.5f,%d,"),
        base?TEXT("base"):run.Base?TEXT("sample"):TEXT("warmup"),wall,s.time,owner.CompletedSteps,s.decisions,
        s.modelDecisions,minds.Calls,minds.Failed,RouteRate,run.Previous?(now-run.Previous)*1000:0.,
        ms(GGameThreadTime),ms(GRenderThreadTime),ms(RHIGetGPUFrameCycles()),
        run.ResidentMiB,run.FreeMiB,run.VideoMiB,run.VideoFreeMiB,owner.SimMs,run.Visual,run.Costs.Actors,run.Loads);
    run.Buffer.Appendf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.5f,%d,%d,%.5f,%.5f,%d,%d,%d,%.4f,%d,%lld\n"),
        Canvas->SizeX,Canvas->SizeY,Fidelity,scale?scale->GetInt():-1,s.size(),s.roofs(),int(s.beasts.size()),
        int(s.talking()),int(s.tactical()),int(s.rain()),Clearing::daylight(s.time).day,owner.Seconds,
        GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0],run.Costs.Wildlife,run.Costs.Buildings,
        minds.Blocked,minds.Completed,int(owner.Saving.IsValid()),Zoom,run.Components,run.EpochMs);
    run.Previous=now;
    if(stop || run.Buffer.Len()>512*1024){
        if(!FFileHelper::SaveStringToFile(run.Buffer,*SamplePath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                                         &IFileManager::Get(),FILEWRITE_Append)){
            UE_LOG(LogTemp,Error,TEXT("Could not write frame samples"));
            stop=true;
        }
        run.Buffer.Reset();
    }
    if(stop){
        Finished=owner.Finished=true;
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
        return;
    }
    // Override only the observer's camera after automatic conversation framing.
    ManualCamera=true;
    Focus={};Zoom=10;Angle=-15;Tilt=51;
    if(run.Camera==FFieldTrial::EView::Close){
        Focus=s.people[0].pos;
        if(Grove){
            const FVector shown=Grove->Character(0);
            Focus={shown.Y*.01,-shown.X*.01};
        }
        Zoom=65;Tilt=26;
    }else if(run.Camera!=FFieldTrial::EView::Village){
        const double t=run.Camera==FFieldTrial::EView::Travel?
            .5-.5*cos((run.Base?now-run.Base:0.)*PI/12.):1;
        Zoom=10*pow(.016,t);Tilt=51+30*t;Angle=-15+15*t;
    }
    Desired=Zoom;
}
