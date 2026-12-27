#include "Components/PoseableMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"

namespace LakeArt {
using PoseBuffer=TArray<FTransform>;
void Sample(UPoseableMeshComponent* mesh,UAnimSequence* clip,double phase,PoseBuffer& out){
    const auto& skeleton=mesh->GetSkinnedAsset()->GetRefSkeleton();
    out=skeleton.GetRefBonePose();
    if(!ensure(clip)) return;
    const auto& source=clip->GetSkeleton()->GetReferenceSkeleton();
    FAnimExtractContext at(double(clip->GetPlayLength())*FMath::Clamp(phase,0.,1.));
    for(int j=0;j<out.Num();++j){
        int index=source.FindBoneIndex(skeleton.GetBoneName(j));
        if(!ensure(index>=0)) continue;
        clip->GetBoneTransform(out[j],FSkeletonPoseBoneIndex(index),at,false);
        if(!ensure(out[j].IsValid() && out[j].GetScale3D().Equals(skeleton.GetRefBonePose()[j].GetScale3D(),.001)))
            out[j]=skeleton.GetRefBonePose()[j];
    }
}
}
