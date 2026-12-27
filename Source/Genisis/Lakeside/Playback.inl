#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/SkeletalMesh.h"

namespace LakeArt {
template<typename T> T* Asset(const TCHAR* id){
    return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Art/Lakeside/%s.%s"),id,id));
}
USkeletalMeshComponent* Skin(AGrove* owner,const TCHAR* id,USkeletalMeshComponent* leader=nullptr){
    auto* mesh=Asset<USkeletalMesh>(id);
    if(!mesh) return nullptr;
    auto* part=NewObject<USkeletalMeshComponent>(owner);
    part->SetupAttachment(leader?leader:owner->GetRootComponent());
    part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    part->SetSkeletalMesh(mesh);
    part->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    part->RegisterComponent();
    if(leader) part->SetLeaderPoseComponent(leader);
    return part;
}
void Pose(USkeletalMeshComponent* mesh,UAnimSequence* clip,double phase){
    if(!clip) return;
    if(!mesh->GetSingleNodeInstance() || mesh->GetSingleNodeInstance()->GetCurrentAsset()!=clip){
        mesh->SetAnimation(clip);
        mesh->Stop();
    }
    mesh->SetPosition(clip->GetPlayLength()*FMath::Clamp(phase,0.,1.),false);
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
    if(WinterMesh[i]==winter) return;
    WinterMesh[i]=winter;
    const TCHAR* body=p.female?(winter?TEXT("MaraWinter"):Alternate[i]?TEXT("Linn"):TEXT("Mara")):
        (winter?TEXT("FinnWinter"):Alternate[i]?TEXT("Birch"):TEXT("Finn"));
    Actors[i]->SetSkeletalMesh(Asset<USkeletalMesh>(body));
    if(Cords[i]){
        Cords[i]->SetSkeletalMesh(Asset<USkeletalMesh>(winter?TEXT("MaraWinterCord"):Alternate[i]?TEXT("LinnCord"):TEXT("MaraCord")));
        Cords[i]->SetLeaderPoseComponent(Actors[i],true);
    }
    if(!Shoreline){
        using namespace SettlerPalette;
        // The three painted regions retain the tonal relief baked into each mesh.
        Actors[i]->SetMaterial(0,Asset<UMaterialInterface>(TEXT("M_Paint")));
        auto* mat=Actors[i]->CreateDynamicMaterialInstance(0);
        auto dye=[&](const TCHAR* key,int from,int to){
            auto pigment=[](int value){return FLinearColor::FromSRGBColor(FColor(value>>16,(value>>8)&255,value&255));};
            mat->SetVectorParameterValue(key,pigment(to)/pigment(from));
        };
        dye(TEXT("ClothDye"),p.female?(winter?0x24616A:0x125F61):(winter?0xB26428:0xD68A20),cloth[p.style]);
        dye(TEXT("SkinDye"),p.female?0x985431:0xDA8E51,skin[p.style%4]);
        dye(TEXT("HairDye"),p.female?0x3F292B:0xAE672B,hair[(p.style*3+p.style/4)%4]);
    }
}

bool AGrove::LakePerson(int i,const Storm& s,bool walking){
    auto* actor=Actors[i];
    if(!actor) return false;
    const auto& p=s.people[i];
    LakeOutfit(i,p);
    bool use=p.outfit!=Outfit::Unclothed && !p.load && p.task!=Carry && p.task!=Build && p.task!=Sleep && (p.job.type<0 || walking) && !s.tactical();
    const bool visible=use && (IsolatedSubject<0 || IsolatedSubject==i);
    actor->SetVisibility(visible);
    if(Cords[i]) Cords[i]->SetVisibility(visible && Detail>0 && (PreviousEye-Last[i]).Size()<1800);
    for(const TCHAR* part:{TEXT("Body"),TEXT("Arms"),TEXT("Forearm"),TEXT("Legs"),TEXT("Foot"),TEXT("Shin")})
        if(auto* batch=Batches.FindRef(*FString::Printf(TEXT("%s%d"),part,i))) batch->SetVisibility(!use);
    if(!use) return false;
    const auto* args=FCommandLine::Get();
    bool opening=Shoreline && s.talking() && s.session==1;
    double yaw=opening?(i?136:224):Heading[i];
    actor->SetWorldTransform(At(Last[i],yaw,p.female?.968:1.035));
    FName clip=TEXT("Idle");
    double phase=fmod(Clock/3.,1.);
    if(FParse::Param(args,TEXT("LakePilot"))){clip=TEXT("Walk");phase=fmod(Clock,1.);}
    else if(FParse::Param(args,TEXT("LakeFit"))){clip=TEXT("Reach");phase=fmod(Clock/4.,1.);}
    else if(opening && s.turn==1){
        clip=i?TEXT("Hesitate"):TEXT("Indicate");
        phase=Clock==0 && FCString::Strifind(args,TEXT("-LakeOutput=")) &&
            !FParse::Param(args,TEXT("LakeFilm")) && !FParse::Param(args,TEXT("LakeLive"))?.42:FMath::Min(1.,Clock/4.);
    } else if(opening && s.turn==2 && i){
        clip=TEXT("Answer"); phase=FMath::Clamp((Clock-5)/3.,0.,1.);
    } else if(!Shoreline && !walking && s.hold && s.transcript.back().actor==i){
        bool offer=(i+s.turn)%2==0;
        clip=offer?TEXT("Indicate"):TEXT("Answer");
        phase=fmod(Clock/(offer?4.:3.),1.);
    } else if(walking){
        clip=TEXT("Walk");phase=fmod(Stride[i]/(2*PI),1.);
    }
    LakeArt::Pose(actor,Clips.FindRef(clip),phase);
    return true;
}

void AGrove::Bound(const Storm& s,int index,AnimalPose& pose,bool moving){
    auto* buck=Hares[index];
    const auto& hare=s.beasts[index];
    bool closeBy=Shoreline && (s.people[0].pos.distance(hare.pos)<6 || s.people[1].pos.distance(hare.pos)<6);
    if(s.session==1 && closeBy && !moving && Clock<9.){
        // Watch the speakers first, then turn away ahead of the escape.
        pose.Yaw=-122-91*FMath::SmoothStep(7.6,8.95,Clock);
    }
    FName clip=TEXT("Listen");
    double phase=fmod(Clock/2.8,1.);
    if(moving){clip=TEXT("Bound");phase=fmod(Blend*2,1.);}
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
    LakeArt::Pose(buck,Clips.FindRef(clip),phase);
}
