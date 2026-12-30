namespace CarryingArt {
using Gear=Life::Gear;

struct Frame {
    TArray<FTransform> baskets,packs,bundles;

    void wear(const Person& p,const FTransform& torso,double depth){
        if(p.gear()==Gear::Pockets) return;
        const FTransform mouth=FTransform(FVector(-30-depth,0,116))*torso;
        (p.gear()==Gear::Basket?baskets:packs).Add(mouth);
        const auto litres=p.volume();
        if(litres>0){
            const double rise=p.overloaded()?1.:litres>=p.capacityLitres()-1.e-9?-3.:-7.;
            bundles.Add(FTransform(FVector(0,0,rise))*mouth);
        }
    }

    void animated(const Person& p,UPoseableMeshComponent* actor){
        if(p.gear()==Gear::Pockets || !actor->IsVisible()) return;
        const auto& skeleton=actor->GetSkinnedAsset()->GetRefSkeleton();
        int bone=actor->GetBoneIndex(TEXT("Chest"));
        if(bone==INDEX_NONE) return;
        const auto& rest=skeleton.GetRefBonePose();
        FTransform reference=rest[bone];
        while((bone=skeleton.GetParentIndex(bone))!=INDEX_NONE) reference*=rest[bone];
        auto motion=reference.Inverse()*actor->GetSocketTransform(TEXT("Chest"));
        wear(p,motion,(p.female?0.:4.)+(p.outfit==Outfit::Winter?1.:0.));
    }
};
}
#if WITH_EDITOR
bool AGrove::ReviewCarrier(const Person& who) const {
    // The review isolates one subject. Inspect submitted instances after Sync.
    auto matches=[&](FName id,int count){
        auto* batch=Batches.FindRef(id);
        return batch && batch->GetStaticMesh() && batch->GetStaticMesh()->GetFName()==id &&
               batch->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
               batch->GetInstanceCount()==count;
    };
    if(!matches(TEXT("Basket"),who.basket) || !matches(TEXT("Pack"),who.pack)) return false;
    if(!who.basket && !who.pack) return matches(TEXT("Load"),0);
    FTransform shell,insert;
    auto* batch=Batches.FindRef(who.pack?TEXT("Pack"):TEXT("Basket"));
    if(!batch->GetInstanceTransform(0,shell,true) || !shell.IsValid() ||
       FVector::Dist(shell.GetLocation(),Character(who.id-1))>105) return false;
    if(!who.volume()) return matches(TEXT("Load"),0);
    if(!matches(TEXT("Load"),1) || !Batches.FindRef(TEXT("Load"))->GetInstanceTransform(0,insert,true)) return false;
    const auto offset=insert.GetRelativeTransform(shell);
    const double height=who.overloaded()?1.:FMath::IsNearlyEqual(who.volume(),who.capacityLitres(),1.e-9)?-3.:-7.;
    return offset.Equals(FTransform(FVector(0,0,height)),.01);
}

#endif
