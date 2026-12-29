#include "Animation/MorphTarget.h"

namespace LakeArt {
template<typename T> T* StageAsset(const FString& name){
    return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/Art/Stages/%s.%s"),*name,*name));
}

// Poseable bodies have no animation blueprint. Set the weights on each
// skinned component, including the cord that shares only the bone pose.
void FitKeys(UPoseableMeshComponent* part,const Motion::Appearance& look,bool cord){
    const auto& targets=part->GetSkinnedAsset()->GetMorphTargets();
    auto& weights=part->MorphTargetWeights;
    auto& active=part->ActiveMorphTargets;
    bool changed=targets.Num()!=weights.Num();
    if(changed){
        active.Reset();
        weights.SetNumZeroed(targets.Num());
    }
    bool panel=false,youth=false;
    for(int j=0;j<targets.Num();++j){
        auto* key=targets[j].Get();
        const bool fit=key->GetFName()==TEXT("Panel");
        const bool age=key->GetFName()==TEXT("Youth");
        panel|=fit;
        youth|=age;
        const float amount=fit?look.fit:age?look.youth:0.;
        if(weights[j]==amount && (!amount || active.Contains(key))) continue;
        weights[j]=amount;
        if(amount) active.Add(key,j);
        else active.Remove(key);
        changed=true;
    }
    if(!ensure((!look.fit || panel) && (cord || youth))) return;
    if(!changed) return;
    part->MarkRenderDynamicDataDirty();
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("MotionAudit"))){
        for(const auto& item:active)
            ensure(targets.IsValidIndex(item.Value) && targets[item.Value]==item.Key && weights[item.Value]>0);
        UE_LOG(LogTemp,Display,TEXT("Family skin %s bones=%d leader=%d active=%d panel=%.5f youth=%.5f"),
            *part->GetSkinnedAsset()->GetName(),part->GetNumBones(),part->LeaderPoseComponent.IsValid(),
            active.Num(),look.fit,cord?0.:look.youth);
    }
#endif
}

FTransform Forearm(V elbow,V wrist,double radius){
    return FTransform(FRotationMatrix::MakeFromZ(wrist-elbow).ToQuat(),
        FMath::Lerp(elbow,wrist,.48),V(radius,radius,(wrist-elbow).Size()/24));
}
}
