// Optional addition to TargetReview, in the generation-two offline field.
// Freeze the rules and advance just the test geometry between camera cuts.
if(FParse::Param(FCommandLine::Get(),TEXT("SettlementTargets"))){
    const int n=frame/60,t=frame%60;
    if(n>=6){UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);return;}
    auto& ownerSite=s.people[0];
    int fox=-1;
    for(int k=0;k<int(s.beasts.size());++k) if(s.beasts[k].kind==Storm::Fox){fox=k;break;}
    if(!s.ecology() || fox<0){
        UE_LOG(LogTemp,Error,TEXT("Settlement tour requires the ecology field and a fox"));
        UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);return;
    }
    if(!frame){
        ownerSite.project.design=Construction::Byre;
        ownerSite.site={5.5,6.8};
        ownerSite.work=ownerSite.wood=0;
        s.beasts[fox].pos={-4.,-5.};
        s.explored.set();
        ++s.stockRevision;
    }
    const TCHAR* labels[]={TEXT("Claim"),TEXT("Frame"),TEXT("Finished"),TEXT("Soil"),TEXT("Herbs"),TEXT("Fox")};
    const auto* label=labels[n];
    const bool soil=n==3,patch=n==4,animal=n==5;
    const auto key=animal?Picking::Target{Subject::Wildlife,fox}:
        patch?Picking::Target{Subject::Patch,Herbs}:Picking::Target{Subject::Site,0};
    Focus=animal?s.beasts[fox].pos:patch?s.productSite(Herbs):ownerSite.site;
    Tilt=animal?41:69;Angle=animal?15:24;Zoom=animal||patch?59:25;
    if(!t && (n==1 || n==2)){
        ownerSite.wood=6;ownerSite.work=n==1?115:180;
        ++s.stockRevision;
    }
    if(t==14){
        const double z=animal?33:patch?13:soil?0:n==0?30:132;
        auto at=Grove->Ground(Focus)+FVector(0,0,z);
        if(n==0) at+=FVector(-117,150,0); // survey stake
        if(n==1) at+=FVector(-99,54,0);   // upright
        move(at);
    }
    if(t==22 && !soil) result(UnderCursor==key,TEXT("settlement hover"));
    if(soil && (t==22 || t==31)) press(EKeys::LeftShift,t==22);
    if(t==25 || t==26) press(EKeys::LeftMouseButton,t==25);
    if(t==35){
        result(Inspect && (soil?(Inspected==Subject::Ground && ObjectSpot.distance(Focus)<.25):
              (Current()==key && UnderCursor==key)),label);
        picture(label);
        ReviewPixel={4,4};
    }
    if(t==42) result(Inspect && (soil?Inspected==Subject::Ground:Current()==key) && !UnderCursor,
        TEXT("persistent selection"));
    if(patch && t==44){s.harvest[Herbs].units=0;++s.stockRevision;}
    if(patch && t==55) result(!Inspect,TEXT("empty patch"));
    if(animal && (t==45 || t==46)) press(EKeys::F,t==45);
    if(animal && t==55) result(Following && Current()==key,TEXT("fox follow"));
    return;
}
