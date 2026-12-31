#include "Scalability.h"
#include "DynamicRHI.h"
#include "Misc/FileHelper.h"
#include "Release/FieldTrial.inl"

void AStormView::PrepareRoute(){
    auto& owner=Camp();
    auto& Sim=owner.Sim;
    auto& Setup=owner.Setup;
    auto& Message=owner.Message;
    Scalability::FQualityLevels medium;
    medium.SetFromSingleQualityLevel(1);
    medium.ResolutionQuality=100;
    Scalability::SetQualityLevels(medium,true);
    auto set=[](const TCHAR* name,int value){
        if(auto* var=IConsoleManager::Get().FindConsoleVariable(name)) var->Set(value,ECVF_SetByCommandline);
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("ProfileGraphics"))) ApplyFidelity();
    else set(TEXT("r.ScreenPercentage"),100);
    set(TEXT("r.DynamicRes.OperationMode"),0);
    set(TEXT("r.VSync"),0);
    set(TEXT("t.MaxFPS"),0);
    Setup=false;
    int32 camps=0;
    const bool paired=FParse::Value(FCommandLine::Get(),TEXT("RouteCamps="),camps);
    const bool finiteRoute=paired && FParse::Param(FCommandLine::Get(),TEXT("FiniteRoute"));
    const int terrain=finiteRoute?Storm::ContinentalTerrain:(paired?Storm::CampTerrain:-1);
    Sim=Storm(731,false,Clearing::RouteMeasurement::RouteSeats,Clearing::Forest,false,terrain);
    if(finiteRoute) UE_LOG(LogTemp,Display,TEXT("Finite route terrain=%d"),Sim.terrainVersion);
    Message=Clearing::VillageFiles::definitions(Sim);
    if(paired){
        for(int i=0;i<Sim.size() && Message.IsEmpty();++i)
            Message=Clearing::VillageFiles::setupSoul(Sim,i,false);
        if(!Message.IsEmpty() || (camps!=1 && camps!=2)){
            UE_LOG(LogTemp,Error,TEXT("Invalid paired route setup %s"),*Message);
            return;
        }
        for(auto& actor:Sim.people) actor.limitStartingStats();
        Sim.settle(camps);
    }
    while(Sim.time<165){
        Sim.step();
        if(owner.SoundCheck && !Clearing::SoundRoute::fullRoster(Sim)){
            Message=TEXT("Invalid pre-roll roster");
            return;
        }
    }
}

// The route uses wall time, so strict inference stalls cannot stretch a sample.
void AStormView::StartRoute(){
    auto& Minds=Camp().Minds;
    const TCHAR* args=FCommandLine::Get();
    if(!FParse::Value(args,TEXT("Route="),RouteRate)) return;
    RouteRate=FMath::Clamp(RouteRate,1,25);
    Quick=FParse::Param(args,TEXT("QuickRoute"));
    FParse::Value(args,TEXT("Samples="),SamplePath);
    if(FParse::Param(args,TEXT("FieldTrial"))){
        StartTrial(args);
        return;
    }
    PrepareRoute();
    Camp().Sim.allowance.limit=Minds.OpeningLimit;
    if(FParse::Param(args,TEXT("RouteLocal")) && !Minds.ForcedOffline){
        Minds.Locked=false;
        Minds.Strict=FParse::Param(args,TEXT("RouteStrict"));
        Minds.scan();
    }
    Samples.Reserve(80000);
}

void AStormView::Route(){
    auto& owner=Camp();
    auto& Sim=owner.Sim;
    auto& Minds=owner.Minds;
    auto& Rate=owner.Rate;
    auto& Seconds=owner.Seconds;
    auto& Message=owner.Message;
    auto SimMs=owner.SimMs;
    double now=FPlatformTime::Seconds();
    if(!RouteStart) RouteStart=now;
    double elapsed=now-RouteStart-(Quick?5:60);
    // Keep the full warm-up. Align offline comparisons halfway between simulation
    // ticks so frame jitter cannot move a leg transition across a step boundary.
    if(!LastFrame && elapsed>=0 && FParse::Param(FCommandLine::Get(),TEXT("MatchRouteWindow"))){
        if(Sim.time+Seconds<226.5) elapsed=-1;
        else {
            RouteStart=now-60;
            elapsed=0;
        }
    }
    double duration=Quick?20:180;
    double leg=FMath::Clamp(5*elapsed/duration,0.,4.999);
    if(elapsed>=0 && !LastFrame){
        auto get=[](const TCHAR* name){return IConsoleManager::Get().FindConsoleVariable(name)->GetInt();};
        FString identity;
        if(FPlatformProperties::RequiresCookedData() && !FParse::Param(FCommandLine::Get(),TEXT("ProfileGraphics"))){
            const TCHAR* mode=(Minds.ForcedOffline || Minds.Locked)?TEXT("offline"):(Minds.Strict?TEXT("strict"):TEXT("continuous"));
            identity=FString::Printf(TEXT("package=v1 sg.ShadowQuality=%d mode=%s quick=%d "),
                get(TEXT("sg.ShadowQuality")),mode,int(Quick));
        }
        UE_LOG(LogTemp,Display,TEXT("Route %dx%d scale=%d vsync=%d shadows=%d rate=%d %s%s %s"),
            Canvas->SizeX,Canvas->SizeY,get(TEXT("r.ScreenPercentage")),get(TEXT("r.VSync")),get(TEXT("r.ShadowQuality")),
            RouteRate,*identity,*Minds.Global,*Message);
        UE_LOG(LogTemp,Display,TEXT("Route adults=%d"),Sim.size());
        int32 requestedCamps=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("RouteCamps="),requestedCamps)){
            const TCHAR* policy=(Minds.ForcedOffline || Minds.Locked)?TEXT("offline"):(Minds.Strict?TEXT("strict"):TEXT("continuous"));
            UE_LOG(LogTemp,Display,TEXT("Route camps=%d seed=%u policy=%s"),Sim.campCount(),Sim.seed,policy);
        }
    }
    if(elapsed>=0){
        if(now>NextMemory){
            Resident=FPlatformMemory::GetStats().UsedPhysical/(1024*1024);
            NextMemory=now+1;
        }
        auto frame=Minds.Measurement.sample(Sim,Minds.Waiting,Minds.Queued,now);
        int64 mask=Sim.size()==Clearing::RouteMeasurement::RouteSeats ? int64(frame.eligible) : -1;
        Samples.Add({elapsed,LastFrame?(now-LastFrame)*1000:0,SimMs,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
            Seconds,Sim.time,Sim.pathRequests,Resident,Minds.Arrivals,Minds.Calls,Minds.Completed,Sim.modelDecisions,
            Sim.decisions,Minds.Failed,Minds.Blocked,Sim.roofs(),int(leg),frame.age,frame.peak,mask});
        LastFrame=now;
    }
    if(elapsed>=duration && !Finished){
        Finished=owner.Finished=true;
        FString data=TEXT("seconds,frame,gamems,gpu,backlog,time,paths,rss,arrivals,calls,completed,validated,decisions,failed,queue,roofs,leg,queue_age_s,queue_peak_s,eligible_mask\n");
        for(auto& row:Samples)
            data.Appendf(TEXT("%.6f,%.4f,%.5f,%.4f,%.4f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%lld\n"),
                row.Seconds,row.Frame,row.Sim,row.Gpu,row.Backlog,row.Time,row.Paths,row.Memory,row.Arrivals,row.Calls,
                row.Completed,row.Validated,row.Decisions,row.Failed,row.Queue,row.Roofs,row.Leg,row.QueueAge,row.QueuePeak,row.EligibleMask);
        if(!FFileHelper::SaveStringToFile(data,*SamplePath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
            UE_LOG(LogTemp,Error,TEXT("Cannot write route results"));
        }
        if(Sim.allowance.limit && !Minds.Strict) for(int c=0;c<Sim.campCount();++c){
            auto record=Sim.allowance.on(Sim.time,c);
            UE_LOG(LogTemp,Display,TEXT("Continuous day=%d limit=%d camp=%d calls=%d deferred=%lld"),
                Sim.time/720,Sim.allowance.limit,c+1,record.calls,record.deferred);
        }
        if(!Minds.Tape.finish(Sim)){UE_LOG(LogTemp,Error,TEXT("Replay write failed"));}
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
    }
    Rate=elapsed<0?1:RouteRate;
    if(leg>=1 && !StormLeg){
        StormLeg=true;
        Sim.stormNow();
        Sim.end=Sim.time+FMath::Max(240,Rate*36);
    }
    Inspect=int(leg)==3;
    Page=7;
    double t=leg-int(leg);
    Angle=leg*30;
    Tilt=55;
    Focus=int(leg)==0?Clearing::Point{-78+t*55,53-30*t}:Clearing::Point{-13+26*t,0};
    Zoom=Desired=int(leg)==4?3.:int(leg)==2?11.:int(leg)==3?18.:7.;
}
