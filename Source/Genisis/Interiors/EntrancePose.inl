// Use the step run for the long pull, including on a raised platform.
double AGrove::EntryHeight(const Storm& world,int owner,V at) const {
    const auto& home=world.people[owner];
    const FHomeRoom room{owner,false};
    const V deck=Ground(home.site)+V(0,0,room.deck(home));
    const V local=FRotator(0,room.yaw(home),0).UnrotateVector(at-deck);
    const double soil=Height(at.Y*.01,-at.X*.01);
    if(!home.project.spacious) return FMath::Lerp(soil,deck.Z,FMath::Clamp((local.X+186.)/66.,0.,1.));
    using Board=Construction::DoorDeck;
    if(Entrances[owner].Platform && FMath::Abs(local.X+Board::forward*100)<=Board::depth*50 &&
       FMath::Abs(local.Y-Board::right*100)<=Board::width*50)
        return deck.Z;
    const auto plan=room.layout();
    const double edge=-plan.outerDepth()*.5-plan.landing;
    const double run=plan.stairRun(home.project.design==Construction::Stilt);
    if(FMath::Abs(local.Y)>64 && local.X< -plan.outerDepth()*.5) return soil;
    return FMath::Lerp(soil,deck.Z,FMath::Clamp(1.+(local.X-edge)/(run+26.),0.,1.));
}

// Sample the same two simulation levels as the operator's stride. Only
// moving fittings touch GPU transforms between architecture rebuilds.
void AGrove::AnimateEntrances(const Storm& world,bool rebuilt){
    for(int owner=0;owner<world.size();++owner){
        auto& view=Entrances[owner];
        view.Contact=-1.;
        if(view.Item<0 || !Modules[owner].IsValidIndex(view.First+2)) continue;
        const auto door=world.doorway(owner);
        const double target=double(door.level)/Storm::Doorway::turn;
        if(target!=view.Target){
            view.Start=view.Opening;
            view.Target=target;
            if(!target && door.actor<0){
                view.Released=view.Operator;
                view.ReturnTime=world.time;
            }
        }
        view.Operator=door.actor;
        const double duration=view.ReturnTime==world.time?.45:1.;
        const double progress=FMath::Lerp(view.Start,target,FMath::SmoothStep(0.,duration,Blend));
        if(Blend>=1.) view.Start=target;
        if(!rebuilt && progress==view.Opening && door.actor<0) continue;
        view.Opening=progress;

        const auto& host=world.people[owner];
        const FHomeRoom room{owner,false};
        const FTransform deck(FRotator(0,room.yaw(host),0),Ground(host.site)+V(0,0,room.deck(host)));
        const bool roomy=host.project.spacious;
        const double k=roomy?1.:2./3.,front=roomy?-185.:-120.;
        const V scale(k,k,roomy?1.:.88);
        auto submit=[&](int part,const FTransform& local){
            auto& handle=Modules[owner][view.First+part];
            handle.batch->UpdateInstanceTransform(handle.slot,local*deck,false,true);
        };
        const bool inside=door.actor>=0 && world.insideDoor(door.actor);
        if(door.item==PivotDoor){
            if(!Modules[owner].IsValidIndex(view.First+3)) continue;
            const V hinge(front,-72*k,0);
            const FRotator turn(0,90*progress,0);
            if(rebuilt) submit(0,FTransform(FQuat::Identity,hinge,scale));
            submit(1,FTransform(turn,hinge,scale));
            const V spindle=hinge+turn.RotateVector(V(0,124*k,105*scale.Z));
            // Lift the outer end clear of the receiving peg before the swing.
            const FQuat catchRotation=turn.Quaternion()*FRotator(0,0,-38*FMath::SmoothStep(0.,.07,progress)).Quaternion();
            submit(2,FTransform(catchRotation,spindle,scale));
            view.Grip=deck.TransformPosition(spindle+catchRotation.RotateVector(V((inside?9.:-9.)*k,(inside?0.:16.)*k,0)));
            if(view.Platform){
                using Board=Construction::DoorDeck;
                if(rebuilt) submit(3,FTransform(V(-Board::forward*100,Board::right*100,0)));
            }else{
                // A short tail hangs from the outer catch when the cord is
                // released. Draw it taut only during the outside pull.
                const V knot=spindle+catchRotation.RotateVector(V(-9*k,16*k,0));
                const V apron=Ground(world.doorStance(owner));
                const V stop=deck.InverseTransformPosition(V(apron.X,apron.Y,EntryHeight(world,owner,apron)));
                const V grip=stop+V(40,20,110);
                const double pull=!inside && door.phase==Storm::Doorway::Opening?
                    1.-FMath::SmoothStep(.08,.70,progress):0.;
                if(pull>0) view.Grip=deck.TransformPosition(grip);
                const V delta=FMath::Lerp(V(0,0,-38),grip-knot,pull);
                submit(3,FTransform(delta.Rotation(),knot,V(delta.Size(),1,1)));
            }
        }else{
            const V header(front,0,216*scale.Z);
            const double length=FMath::Max(.002,1.-progress);
            submit(0,FTransform(FQuat::Identity,header,V(k,k,scale.Z*length)));
            submit(1,FTransform(FRotator(0,0,progress*360),header-V(0,0,(206*length-1)*scale.Z),scale));
            // The low legacy lintel needs a shorter stroke. Keep the end of
            // the pull within reach without moving the jamb or the resident.
            const V cord(front,66*k,(110-(roomy?13.:6.)*sin(PI*progress))*scale.Z);
            submit(2,FTransform(FQuat::Identity,cord,V(k,k,(header.Z-cord.Z)/106.)));
            view.Grip=deck.TransformPosition(cord+V((inside?7.:-7.)*k,0,0));
        }
    }
}

// Solve the two rigid arm segments in component space. Extend the lower
// segment by the palm offset used by the carried tools. No bone scaling.
static double CatchReach(UPoseableMeshComponent* actor,V target,double weight){
    using namespace LakeArt;
    auto& pose=actor->BoneSpaceTransforms;
    const auto frame=actor->GetComponentTransform();
    const V goal=frame.InverseTransformPosition(target);
    int arm=actor->GetBoneIndex(TEXT("ArmR")),elbow=actor->GetBoneIndex(TEXT("ElbowR"));
    int hand=actor->GetBoneIndex(TEXT("HandR"));
    if(arm<0 || elbow<0 || hand<0) return -1;
    auto at=[&](int joint){return Chain(actor,pose,joint).GetLocation();};
    const V shoulder=at(arm),elbowPoint=at(elbow);
    const double upper=(elbowPoint-shoulder).Size(),lower=(at(hand)-elbowPoint).Size()+7./frame.GetScale3D().X;
    const double reach=upper+lower-.01;
    // A stride can leave the shoulder just behind the pull. Turn the chest
    // enough to bring the grip into reach before solving the elbow.
    const int chest=actor->GetBoneIndex(TEXT("Chest"));
    if(chest>=0 && (goal-shoulder).Size()>reach){
        const V pivot=at(chest),offset=shoulder-pivot,pull=goal-pivot;
        const double span=offset.Size()*pull.Size();
        const V turn=(offset^pull).GetSafeNormal();
        if(span>UE_SMALL_NUMBER && !turn.IsZero()){
            const double angle=acos(FMath::Clamp((offset|pull)/span,-1.,1.));
            const double limit=acos(FMath::Clamp((offset.SizeSquared()+pull.SizeSquared()-reach*reach)/(2*span),-1.,1.));
            Rotate(actor,pose,chest,FQuat(turn,weight*FMath::Clamp(angle-limit,0.,FMath::DegreesToRadians(12.))));
        }
    }
    const V a=at(arm),b=at(elbow);
    const V axis=(goal-a).GetSafeNormal();
    const double distance=FMath::Clamp((goal-a).Size(),FMath::Abs(upper-lower)+.01,reach);
    const double along=(upper*upper+distance*distance-lower*lower)/(2*distance);
    const V pole=V::VectorPlaneProject(frame.InverseTransformVectorNoScale(V(0,0,-1)),axis).GetSafeNormal();
    const V bend=a+axis*along+pole*sqrt(FMath::Max(0.,upper*upper-along*along));
    const auto shoulderRest=pose[arm],elbowRest=pose[elbow];
    Rotate(actor,pose,arm,FQuat::FindBetweenVectors(b-a,bend-a));
    Rotate(actor,pose,elbow,FQuat::FindBetweenVectors(at(hand)-at(elbow),a+axis*distance-bend));
    pose[arm].BlendWith(shoulderRest,1.-weight);
    pose[elbow].BlendWith(elbowRest,1.-weight);
    actor->RefreshBoneTransforms();
    return weight>=.999?(Palm(actor,TEXT("HandR"),TEXT("ElbowR"))-target).Size():-1.;
}
