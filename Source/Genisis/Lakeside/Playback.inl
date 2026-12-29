#include "../Motion/Pose.inl"
#include "../Motion/Growth.inl"
namespace LakeArt {
template<typename T> T* Asset(const TCHAR* id){
    return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Art/Lakeside/%s.%s"),id,id));
}
UPoseableMeshComponent* AttachSkin(AGrove* owner,USkeletalMesh* mesh,UPoseableMeshComponent* leader=nullptr){
    if(!mesh) return nullptr;
    auto* part=NewObject<UPoseableMeshComponent>(owner);
    part->SetupAttachment(leader?leader:owner->GetRootComponent());
    part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    part->SetSkinnedAssetAndUpdate(mesh);
    part->SetComponentTickEnabled(false);
    part->RegisterComponent();
    if(leader) part->SetLeaderPoseComponent(leader);
    return part;
}
UPoseableMeshComponent* Skin(AGrove* owner,const TCHAR* id,UPoseableMeshComponent* leader=nullptr){
    return AttachSkin(owner,Asset<USkeletalMesh>(id),leader);
}
}

void AGrove::LakeCast(const Storm& s){
    using namespace LakeArt;
    const bool swap=Shoreline && FParse::Param(FCommandLine::Get(),TEXT("LakeSwap"));
    for(int i=0;i<s.size();++i){
        auto& person=s.people[i];
        Actors[i]=Skin(this,person.female?TEXT("Mara"):TEXT("Finn"));
        if(!Actors[i]) continue;
        Alternate[i]=Shoreline?swap:person.style>=4;
        if(person.female) Cords[i]=Skin(this,TEXT("MaraCord"),Actors[i]);
        WinterMesh[i]=person.outfit!=Outfit::Winter;
        LakeOutfit(i,person);
    }
    for(auto* name:{TEXT("Answer"),TEXT("Indicate"),TEXT("Hesitate"),TEXT("Reach"),TEXT("Idle"),TEXT("Listen"),TEXT("Crouch"),TEXT("Bound")})
        Clips.Add(name,Asset<UAnimSequence>(name));
    for(auto* name:{TEXT("Arc"),TEXT("Beat"),TEXT("Bite"),TEXT("Break"),TEXT("Burden"),TEXT("Check"),TEXT("ChopBeat"),TEXT("Cradle"),TEXT("Creep"),TEXT("Cuff"),TEXT("Dash"),TEXT("Fold"),TEXT("Hew"),TEXT("Hop"),TEXT("Make"),TEXT("Nibble"),TEXT("Offer"),TEXT("Pace"),TEXT("Point"),TEXT("Resting"),TEXT("Scoop"),TEXT("SetDown"),TEXT("Shield"),TEXT("Shrug"),TEXT("Sip"),TEXT("Spring"),TEXT("Stretch"),TEXT("Strike"),TEXT("Tend"),TEXT("Vault"),TEXT("Welcome")})
        Clips.Add(name,LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Art/Motion/%s.%s"),name,name)));
    for(auto* name:{TEXT("Refuse"),TEXT("Question"),TEXT("Reassure"),TEXT("LiftStock"),TEXT("Drive"),TEXT("Fell"),TEXT("Quarry")})
        Clips.Add(name,LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Art/Expression/%s.%s"),name,name)));
    Clips.Add(TEXT("Walk"),Asset<UAnimSequence>(TEXT("Walk")));
    if(FParse::Param(FCommandLine::Get(),TEXT("LakePilot"))){
        auto* gauge=NewObject<UStaticMeshComponent>(this);
        gauge->SetupAttachment(GetRootComponent());
        gauge->SetStaticMesh(Asset<UStaticMesh>(TEXT("Gauge")));
        gauge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        gauge->SetRelativeLocation(Ground({-10.86,3.2}));
        gauge->RegisterComponent();
        auto* mesh=Actors[0];
        auto* walk=Clips.FindRef(TEXT("Walk")).Get();
        UE_LOG(LogTemp,Display,TEXT("Pilot gauge=%.3f bones=%d head=%d grip=%d cord=%d walk=%.3f"),
            gauge->Bounds.BoxExtent.Z*2,mesh->GetNumBones(),mesh->GetBoneIndex(TEXT("Head")),
            mesh->DoesSocketExist(TEXT("HandR")),Cords[0]!=nullptr,walk?walk->GetPlayLength():0.);
    }
}

void AGrove::LakeOutfit(int i,const Person& p){
    using namespace LakeArt;
    const bool winter=p.outfit==Outfit::Winter;
    const auto& look=Family[i];
    const bool variant=look.variant();
    if(WinterMesh[i]==winter && GrowthMesh[i]==variant){
        if(variant){
            FitKeys(Actors[i],look,false);
            if(Cords[i]) FitKeys(Cords[i],look,true);
        }
        return;
    }
    WinterMesh[i]=winter;
    GrowthMesh[i]=variant;
    const TCHAR* body=p.female?(winter?TEXT("MaraWinter"):Alternate[i]?TEXT("Linn"):TEXT("Mara")):
        (winter?TEXT("FinnWinter"):Alternate[i]?TEXT("Birch"):TEXT("Finn"));
    auto skin=[&](const TCHAR* suffix){
        if(variant){
            auto* mesh=StageAsset<USkeletalMesh>(FString(body)+TEXT("Growth")+suffix);
            if(ensure(mesh && mesh->GetSkeleton()==Actors[i]->GetSkinnedAsset()->GetSkeleton())) return mesh;
        }
        return Asset<USkeletalMesh>(*(FString(body)+suffix));
    };
    // A wardrobe swap can keep the same number of targets but changes
    // their UObject identities. Never reuse the outgoing active map.
    Actors[i]->ActiveMorphTargets.Reset();
    Actors[i]->MorphTargetWeights.Reset();
    Actors[i]->SetSkinnedAssetAndUpdate(skin(TEXT("")));
    if(variant) FitKeys(Actors[i],look,false);
    if(Cords[i]){
        Cords[i]->ActiveMorphTargets.Reset();
        Cords[i]->MorphTargetWeights.Reset();
        Cords[i]->SetSkinnedAssetAndUpdate(skin(TEXT("Cord")));
        Cords[i]->SetLeaderPoseComponent(Actors[i],true);
        if(variant) FitKeys(Cords[i],look,true);
    }
}

#include "../Motion/Blend.inl"
#if WITH_EDITOR
// Paused clearing only. Use the same actor, cord leader and clip sampler as play.
void AGrove::StagePose(bool late,bool winter,FName clip,double phase){
    using namespace LakeArt;
    const TCHAR* folder=late?TEXT("Stages"):TEXT("Lakeside");
    const FString name=FString(winter?TEXT("MaraWinter"):TEXT("Mara"))+(late?TEXT("Late"):TEXT(""));
    auto load=[&](FString id){
        return LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/%s/%s.%s"),folder,*id,*id));
    };
    auto* body=load(name);
    auto* cord=load(name+TEXT("Cord"));
    auto* sequence=Clips.FindRef(clip).Get();
    if(!body || !cord || !sequence || !Actors[0] || !Cords[0] ||
       body->GetSkeleton()!=sequence->GetSkeleton() || cord->GetSkeleton()!=body->GetSkeleton()){
        UE_LOG(LogTemp,Error,TEXT("Stage binding failed %s %s"),*name,*clip.ToString());
        return;
    }
    auto* actor=Actors[0];
    actor->SetSkinnedAssetAndUpdate(body);
    Cords[0]->SetSkinnedAssetAndUpdate(cord);
    Cords[0]->SetLeaderPoseComponent(actor,true);
    Sample(actor,sequence,phase,actor->BoneSpaceTransforms);
    actor->RefreshBoneTransforms();
    UE_LOG(LogTemp,Display,TEXT("Stage %s bones=%d grip=%d leader=%d clip=%s phase=%.2f"),*name,
        actor->GetNumBones(),actor->DoesSocketExist(TEXT("HandR")),Cords[0]->LeaderPoseComponent.Get()==actor,
        *clip.ToString(),phase);
}
#endif
#include "../Motion/Conversation.inl"
#include "../Motion/Settler.inl"

void AGrove::Bound(const Storm& s,int index,AnimalPose& pose,bool moving){
    auto* buck=WildSkins[index];
    const auto& hare=s.beasts[index];
    bool closeBy=Shoreline && (s.people[0].pos.distance(hare.pos)<6 || s.people[1].pos.distance(hare.pos)<6);
    if(s.session==1 && closeBy && !moving && Clock<9.){
        // Watch the speakers first, then turn away ahead of the escape.
        pose.Yaw=-122-91*FMath::SmoothStep(7.6,8.95,Clock);
    }
    FName clip=TEXT("Listen");
    double phase=fmod(Clock/2.8,1.);
    auto& motion=pose.MotionState;
    bool flee=hare.activity=="Fleeing";
    motion.gait.advance(pose.Distance,flee?250.:65.,MotionDelta,PlaybackRate);
    if(FParse::Param(FCommandLine::Get(),TEXT("LakePilot"))){clip=TEXT("Spring");phase=fmod(Clock,1.);}
    else if(moving || (!PlaybackRate && (motion.clip==TEXT("Spring") || motion.clip==TEXT("Hop")))){
        clip=flee?TEXT("Spring"):TEXT("Hop");phase=fmod(motion.gait.cycles,1.);
    }else if(hare.activity=="Grazing" || hare.activity=="Drinking" || hare.activity=="Eating berries"){
        clip=TEXT("Nibble");phase=fmod(Clock/1.6,1.);
    }else if(hare.activity=="Resting"){clip=TEXT("Crouch");phase=.95;}
    else if(s.session==1 && closeBy && s.hold<=1 && s.turn==2 && Clock<9.25){
        clip=TEXT("Crouch");phase=FMath::Clamp((Clock-7.45)/1.1,0.,1.);
    }
    V p=pose.Position;
    p.Z=Height(p.Y*.01,-p.X*.01);
    pose.Position=p;
    if(Shoreline && MeadowFloor){
        double lift=moving?20*FMath::Max(0.,sin(phase*PI*1.45)):0.;
        MeadowFloor->SetVectorParameterValue(TEXT("HareFeet"),FLinearColor(p.X,p.Y,lift,1));
    }
    buck->SetVisibility(IsolatedSubject<0 || IsolatedSubject==2);
    buck->SetWorldTransform(At(p,pose.Yaw,1.11));
    if(!buck->IsVisible() || !Evaluate(motion,p,{Picking::Subject::Wildlife,index},false)) return;
    LakeArt::PoseBuffer result;
    LakeArt::Sample(buck,Clips.FindRef(clip),phase,result);
    LakeArt::Transition(buck,motion,result,clip,Clock,moving?.09:.18);
    buck->RefreshBoneTransforms();
}
