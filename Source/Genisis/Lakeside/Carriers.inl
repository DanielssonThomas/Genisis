namespace CarryingArt {
using Gear=Life::Gear;

// Mouth offset in centimetres and corresponding authored pair.
struct Fit {
    const TCHAR* folder;
    int depth;
    FName basket;
    FName pack;
};
const Fit fits[]={
    {TEXT("Mara"),0,TEXT("MaraBasket"),TEXT("MaraPack")},
    {TEXT("MaraWinter"),1,TEXT("MaraWinterBasket"),TEXT("MaraWinterPack")},
    {TEXT("Medium"),2,TEXT("MediumBasket"),TEXT("MediumPack")},
    {TEXT("Finn"),4,TEXT("FinnBasket"),TEXT("FinnPack")},
    {TEXT("FinnWinter"),5,TEXT("FinnWinterBasket"),TEXT("FinnWinterPack")}
};
constexpr int fitCount=UE_ARRAY_COUNT(fits);

int profile(const Person& p,bool alternate){
    if(p.outfit==Outfit::Winter) return p.female?1:4;
    if(alternate) return 2;
    return p.female?0:3;
}

int fallback(Outfit outfit){
    return outfit==Outfit::Winter?4:outfit==Outfit::Unclothed?2:3;
}

struct Frame {
    TArray<FTransform> baskets[fitCount],packs[fitCount],bundles;

    void wear(const Person& p,const FTransform& torso,int fit){
        if(p.gear()==Gear::Pockets) return;
        const FTransform mouth=FTransform(FVector(-30-fits[fit].depth,0,116))*torso;
        (p.gear()==Gear::Basket?baskets[fit]:packs[fit]).Add(mouth);
        const auto litres=p.volume();
        if(litres>0){
            const double rise=p.overloaded()?1.:litres>=p.capacityLitres()-1.e-9?-3.:-7.;
            bundles.Add(FTransform(FVector(0,0,rise))*mouth);
        }
    }

    // Classic figures have circular chest sections and a padded winter hood.
    // Fit the assembly together so the insert remains centred inside the rim.
    void generated(const Person& p,const FTransform& torso,Outfit outfit,int detail){
        const bool bare=outfit==Outfit::Unclothed;
        const bool winter=outfit==Outfit::Winter;
        const bool sculpt=detail==3;
        const FVector scale=bare?FVector(1.15,1.04,1):
            winter?(sculpt?FVector(1.31,1.11,1):FVector(1.42,1.27,1)):
            sculpt?FVector(1.12,1.01,1):FVector(1.2,1.13,1);
        const FVector offset=bare?FVector(0,0,-4):
            winter?(sculpt?FVector(-3.85,0,-1.8):FVector(-2.25,0,3.8)):
            sculpt?FVector(-1,0,-4):FVector(-1.6,0,-3);
        wear(p,FTransform(FQuat::Identity,offset,scale)*torso,fallback(outfit));
    }

    void animated(const Person& p,UPoseableMeshComponent* actor,bool alternate){
        if(p.gear()==Gear::Pockets || !actor->IsVisible()) return;
        const auto& skeleton=actor->GetSkinnedAsset()->GetRefSkeleton();
        int bone=actor->GetBoneIndex(TEXT("Chest"));
        if(bone==INDEX_NONE) return;
        const auto& rest=skeleton.GetRefBonePose();
        FTransform reference=rest[bone];
        while((bone=skeleton.GetParentIndex(bone))!=INDEX_NONE) reference*=rest[bone];
        auto motion=reference.Inverse()*actor->GetSocketTransform(TEXT("Chest"));
        wear(p,motion,profile(p,alternate));
    }
};
}
#if WITH_EDITOR
bool AGrove::ReviewCarrier(const Person& who) const {
    // The review isolates one subject. Inspect submitted instances after Sync.
    auto matches=[&](FName id,FName meshName,int count){
        auto* batch=Batches.FindRef(id);
        return batch && batch->GetStaticMesh() && batch->GetStaticMesh()->GetFName()==meshName &&
               batch->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
               batch->GetInstanceCount()==count;
    };
    const int i=who.id-1;
    const int worn=Actors[i] && Actors[i]->IsVisible()?CarryingArt::profile(who,Alternate[i]):
        CarryingArt::fallback(Wardrobe[i]);
    for(int j=0;j<CarryingArt::fitCount;++j){
        const auto& fit=CarryingArt::fits[j];
        if(!matches(fit.basket,TEXT("Basket"),j==worn && who.basket) ||
           !matches(fit.pack,TEXT("Pack"),j==worn && who.pack)) return false;
    }
    const auto& fit=CarryingArt::fits[worn];
    if(!who.basket && !who.pack) return matches(TEXT("Load"),TEXT("Load"),0);
    FTransform shell,insert;
    auto* batch=Batches.FindRef(who.pack?fit.pack:fit.basket);
    if(!batch->GetInstanceTransform(0,shell,true) || !shell.IsValid() ||
       FVector::Dist(shell.GetLocation(),Character(i))>105) return false;
    if(!who.volume()) return matches(TEXT("Load"),TEXT("Load"),0);
    if(!matches(TEXT("Load"),TEXT("Load"),1) || !Batches.FindRef(TEXT("Load"))->GetInstanceTransform(0,insert,true)) return false;
    const auto offset=insert.GetRelativeTransform(shell);
    const double height=who.overloaded()?1.:FMath::IsNearlyEqual(who.volume(),who.capacityLitres(),1.e-9)?-3.:-7.;
    return offset.Equals(FTransform(FVector(0,0,height)),.01);
}
#endif
