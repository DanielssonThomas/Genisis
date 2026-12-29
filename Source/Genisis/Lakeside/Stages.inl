// Editor-only matched comparison. Keep this usable with the pre-change Grove.
if(FParse::Param(args,TEXT("LakeFamily")) && FParse::Param(args,TEXT("OfflineLock"))){
    using namespace Clearing;
    owner.Rate=0;
    StoryRate=1;
    const bool cost=FParse::Param(args,TEXT("FamilyCost"));
    const bool generated=FParse::Param(args,TEXT("FamilyGenerated"));
#include "../Motion/FamilyReview.inl"
    if(f==1){
        if(!Households::familyOpening(s) || !s.tryFamily(0,2,true,true,0,0)){
            UE_LOG(LogTemp,Error,TEXT("Family opening failed"));
            quit();return;
        }
        // The two renderers consume the same positions and family reservation.
        s.fireside=!generated;
        s.explored.set();
        s.bankStone=0;
        s.start=605; s.end=699;
        s.people[0].style=1;
        s.people[1].female=false;
        s.people[1].style=0;
        s.people[2].style=4;
        for(int i=0;i<s.size();++i){
            auto& resident=s.people[i];
            resident.pos=s.tickStart[i]={4.+double((i+2)%4)*1.24-1.86,0.};
            resident.task=Think;
            resident.tired=.1;
            s.facing[i]=1.57;
        }
        s.people[3].bornAt=s.time-6*Storm::yearSeconds;
        s.time+=2*Storm::gestationStageSeconds+900;
        s.time+=(1080-s.time%720)%720;
        s.reviewFamilies();
        s.rebuild();
        Recreate();
        HiddenUI=true;
    }
    const double now=FPlatformTime::Seconds();
    Focus={4.,0.};
    Angle=generated?-155:11; Tilt=35; Zoom=46;
    if(f<=150){LakeStamp=now;return;}
    if(cost){
        const double elapsed=now-LakeStamp;
        if(elapsed>9){
            FFileHelper::SaveStringToFile(LakeSamples,*(path/TEXT("samples.csv")));
            UE_LOG(LogTemp,Display,TEXT("Family cost end offline=%d generated=%d"),owner.Minds.Calls,int(generated));
            quit();return;
        }
        if(elapsed>2)
            LakeSamples+=FString::Printf(TEXT("%.6f,%.4f,%.4f,%.4f,%d,%llu\n"),elapsed,
                FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
                FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),owner.Minds.Calls,
                (unsigned long long)FPlatformMemory::GetStats().UsedPhysical);
        return;
    }
    const int frame=f-151;
    if(frame==0) shot(TEXT("Group"));
    if(frame==18) shot(TEXT("Summer"));
    if(frame==24) for(auto& resident:s.people) resident.outfit=Outfit::Winter;
    if(frame==42) shot(TEXT("Winter"));
    if(frame==48) for(auto& resident:s.people) resident.outfit=Outfit::Summer;
    if(frame==66) shot(TEXT("Return"));
    if(frame==72){
        ++s.time;
        for(auto& resident:s.people){
            resident.task=Walk;
            resident.pos.y+=1.;
        }
    }
    if(frame==88) shot(TEXT("Stride"));
    if(frame==96){
        UE_LOG(LogTemp,Display,TEXT("Family views end offline=%d generated=%d"),owner.Minds.Calls,int(generated));
        quit();
    }
    return;
}
