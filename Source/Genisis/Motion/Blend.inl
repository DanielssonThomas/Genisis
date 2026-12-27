namespace LakeArt {
void Transition(UPoseableMeshComponent* actor,Motion::Performance& motion,PoseBuffer& result,
                FName clip,double now,double duration){
    auto& local=actor->BoneSpaceTransforms;
    if(motion.clip!=clip){
        if(!motion.clip.IsNone()) motion.from=local;
        motion.clip=clip;
        motion.changed=now;
    }
    const double w=FMath::SmoothStep(0.,duration,now-motion.changed);
    if(w<1 && motion.from.Num()==result.Num()){
        for(int j=0;j<local.Num();j++) local[j].Blend(motion.from[j],result[j],w);
    }else local=MoveTemp(result);
    // Inspect the final pose, including blended interruption samples, before skinning.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotionAudit"))){
        const auto& skeleton=actor->GetSkinnedAsset()->GetRefSkeleton();
        const auto& reference=skeleton.GetRefBonePose();
        for(int j=0;j<local.Num();j++){
            auto name=skeleton.GetBoneName(j);
            bool mobile=name==TEXT("Hips") || name==TEXT("Spine");
            double error=(local[j].GetTranslation()-reference[j].GetTranslation()).Size();
            if(!local[j].IsValid() || !local[j].GetScale3D().Equals(reference[j].GetScale3D(),.002) ||
               error>(mobile?48.:.2))
                UE_LOG(LogTemp,Error,TEXT("Pose validation %s %s local change %.3f"),*clip.ToString(),*name.ToString(),error);
        }
    }
}

// Add rotations expressed in component axes, independently of the FBX bone rolls.
FTransform Chain(UPoseableMeshComponent* actor,const PoseBuffer& pose,int j){
    auto& skeleton=actor->GetSkinnedAsset()->GetRefSkeleton();
    FTransform value=pose[j];
    while((j=skeleton.GetParentIndex(j))>=0) value*=pose[j];
    return value;
}
void Rotate(UPoseableMeshComponent* actor,PoseBuffer& pose,int joint,const FQuat& component){
    int parent=actor->GetSkinnedAsset()->GetRefSkeleton().GetParentIndex(joint);
    const auto basis=Chain(actor,pose,parent).GetRotation();
    pose[joint].SetRotation((basis.Inverse()*component*basis*pose[joint].GetRotation()).GetNormalized());
}
void Plant(AGrove& grove,UPoseableMeshComponent* actor,PoseBuffer& pose,int ankle){
    const auto& skeleton=actor->GetSkinnedAsset()->GetRefSkeleton();
    int knee=skeleton.GetParentIndex(ankle),hip=skeleton.GetParentIndex(knee);
    auto foot=Chain(actor,pose,ankle);
    auto world=actor->GetComponentTransform();
    auto at=world.TransformPosition(foot.GetLocation());
    double dz=grove.Height(at.Y*.01,-at.X*.01)-world.GetLocation().Z;
    if(FMath::Abs(dz)<.1) return;
    V a=Chain(actor,pose,hip).GetLocation(),b=Chain(actor,pose,knee).GetLocation(),c=foot.GetLocation();
    V goal=c+V(0,0,FMath::Clamp(dz/world.GetScale3D().Z,-5.,5.));
    V axis=(goal-a).GetSafeNormal();
    double x=(b-a).Size(),y=(c-b).Size(),d=FMath::Min((goal-a).Size(),x+y-.03);
    double along=(x*x+d*d-y*y)/(2*d);
    V bend=FVector::VectorPlaneProject(b-a,axis).GetSafeNormal();
    V joint=a+axis*along+bend*sqrt(FMath::Max(0.,x*x-along*along));
    Rotate(actor,pose,hip,FQuat::FindBetweenVectors(b-a,joint-a));
    Rotate(actor,pose,knee,FQuat::FindBetweenVectors(Chain(actor,pose,ankle).GetLocation()-joint,goal-joint));
    Rotate(actor,pose,ankle,foot.GetRotation()*Chain(actor,pose,ankle).GetRotation().Inverse());
}
}

bool AGrove::Evaluate(Motion::Performance& m,V point,Picking::Target key,bool important){
    // The global graphics cap already limits Sync. Only skip the skin evaluation here.
    V ray=point-PreviousEye;
    if(important && ray.SizeSquared()<FMath::Square(5000.) &&
       (ray.GetSafeNormal() | (PreviousAim-PreviousEye).GetSafeNormal())>=.68) NearbyAction=true;
    const bool priority=key==Priority || important || (Tracking && (point-PreviousAim).Size()<200);
    if(m.sampled>=0 && !priority && !PreviousEye.IsZero()){
        if((ray.GetSafeNormal() | (PreviousAim-PreviousEye).GetSafeNormal())<.68) return false;
        const double interval=ray.Size()>6500?.20:ray.Size()>2100?.067:0.;
        if(PlaybackRate && Clock-m.sampled<interval) return false;
    }
    m.sampled=Clock;
    return true;
}
