// Controlled, matched camera sequence. Never capture frames in timed runs.
if(FParse::Param(args,TEXT("EcoBench")) || FParse::Param(args,TEXT("EcoViews"))){
    const bool views=FParse::Param(args,TEXT("EcoViews"));
    const double now=FPlatformTime::Seconds();
    if(f==1){
        LakeStamp=now;
        s.explored.set();
        s.start=2050;s.end=2220;
    }
    if(!views && f<=180){LakeStamp=now;return;}
    const double elapsed=now-LakeStamp;
    const int stage=views?(f-1)/90:int(elapsed/7);
    if(stage>=8){
        if(!views) FFileHelper::SaveStringToFile(LakeSamples,*(path/TEXT("samples.csv")));
        UE_LOG(LogTemp,Display,TEXT("Eco done calls=%d roofs=%d"),owner.Minds.Calls,s.roofs());
        quit();return;
    }
    const int hours[]={360,81,175,541,360,360,360,360};
    const TCHAR* labels[]={TEXT("Noon"),TEXT("Night"),TEXT("Dawn"),TEXT("Dusk"),TEXT("Wood"),TEXT("Close"),TEXT("Wild"),TEXT("Overview")};
    owner.Rate=0;
    s.time=(s.size()==30?1440:0)+hours[stage];
    Focus={}; Tilt=34;Zoom=26;Angle=-15;
    if(stage==4){Focus={-51,-61};Zoom=9;Tilt=51;}
    if(stage==5){Focus=s.people[0].pos;Zoom=68;Tilt=23;}
    if(stage==6){
        if(s.beasts.size()!=8 || s.beasts[0].pos.x!=-9){
            s.beasts.clear();
            for(int n=0;n<8;++n) s.beasts.push_back({{-9.+(n%4)*2.6,4.+(n/4)*2.5},n%2?Storm::Bear:Storm::Boar});
            ++s.stockRevision;
        }
        Focus={-6,5};Zoom=35;
    }
    if(stage==7) valley();
    if(views && f%90==80) shot(labels[stage]);
    if(!views && elapsed-7*stage>2) LakeSamples+=FString::Printf(TEXT("%s,%.6f,%.4f,%.4f,%.4f,%d,%llu\n"),
        labels[stage],elapsed,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
        FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),owner.Minds.Calls,
        (unsigned long long)FPlatformMemory::GetStats().UsedPhysical);
    return;
}
