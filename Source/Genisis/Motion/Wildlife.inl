// Skinning is presentation-only. The simulation owns every position and outcome.
void AGrove::Wildlife(const Storm::Beast& beast,int index,AnimalPose& pose){
    const bool bear=beast.kind==Storm::Bear,doe=beast.kind==Storm::Deer;
    const FString species(UTF8_TO_TCHAR(beast.species()));
    auto*& skin=WildSkins[index];
    if(!skin){
        const FString base=TEXT("/Game/Art/Wildlife/")+species+TEXT("/")+species;
        skin=LakeArt::AttachSkin(this,LoadObject<USkeletalMesh>(nullptr,*(base+TEXT(".")+species)));
        if(!ensure(skin)) return;
        for(auto id:{TEXT("Idle"),TEXT("Scent"),TEXT("Alert"),TEXT("Walk"),TEXT("Stalk"),TEXT("Run"),
                     TEXT("Escape"),TEXT("Rush"),TEXT("Eat"),TEXT("Drink"),TEXT("Rest"),TEXT("Rise"),
                     TEXT("Turn"),TEXT("Leap"),TEXT("Start"),TEXT("Stop"),TEXT("Threat"),TEXT("Defend")}){
            FName key(*(species+id));
            if((doe && key==TEXT("DeerRush")) || Clips.Contains(key)) continue;
            Clips.Add(key,LoadObject<UAnimSequence>(nullptr,*(base+id+TEXT(".")+species+id)));
        }
    }
    auto& motion=pose.MotionState;
    auto& p=pose.Position;
    p.Z=Height(p.Y*.01,-p.X*.01);
    skin->SetVisibility(IsolatedSubject<0 || IsolatedSubject==2);
    skin->SetWorldTransform(At(p,StudyAction.IsNone()?pose.Yaw:StudyYaw,1.));
    const bool rush=beast.activity=="Charging",flight=beast.activity=="Fleeing";
    const bool fast=rush || flight || StudyAction==TEXT("Run") || StudyAction==TEXT("Escape");
    const double length=bear?(fast?162.:90.):doe?(fast?186.:88.):(fast?126.:54.);
    motion.gait.advance(pose.Distance,length,MotionDelta,PlaybackRate);
    if(!skin->IsVisible() || !Evaluate(motion,p,{Picking::Subject::Wildlife,index},beast.opponent>=0)) return;
    if(MotionDelta==0 && !motion.clip.IsNone()) return;
    const bool moving=pose.Distance>.001;
    const double now=Clock+index*1.713;
    FName action=TEXT("Idle");
    if(!StudyAction.IsNone()) action=StudyAction;
    else if(beast.opponent>=0) action=beast.activity=="Attacking"?TEXT("Defend"):TEXT("Threat");
    else if(moving) action=rush?TEXT("Rush"):flight?TEXT("Escape"):
        beast.activity=="Foraging"?TEXT("Stalk"):TEXT("Walk");
    else if(beast.activity=="Drinking") action=TEXT("Drink");
    else if(beast.activity=="Grazing" || beast.activity=="Eating berries") action=TEXT("Eat");
    else if(beast.activity=="Resting") action=TEXT("Rest");
    else if(fast) action=TEXT("Alert");
    else if(fmod(now,10.)<2.7) action=TEXT("Scent");

    const FName key(*(species+action.ToString()));
    auto* take=Clips.FindRef(key).Get();
    if(!ensure(take)) return;
    double phase=fmod(now/take->GetPlayLength(),1.);
    if(!StudyAction.IsNone() && (action==TEXT("Start") || action==TEXT("Stop") || action==TEXT("Rise") ||
        action==TEXT("Leap") || action==TEXT("Defend"))) phase=StudyPhase;
    else if(moving && beast.opponent<0) phase=fmod(motion.gait.cycles,1.);
    LakeArt::PoseBuffer result;
    LakeArt::Sample(skin,take,phase,result);
    if((PreviousEye-p).SizeSquared()<FMath::Square(2100.)){
        for(auto joint:{TEXT("FootFrontL"),TEXT("FootFrontR"),TEXT("FootBackL"),TEXT("FootBackR")})
            LakeArt::Plant(*this,skin,result,skin->GetBoneIndex(joint));
    }
    LakeArt::Transition(skin,motion,result,key,Clock,moving?.12:action==TEXT("Rest")?.55:.24);
    skin->RefreshBoneTransforms();
}
