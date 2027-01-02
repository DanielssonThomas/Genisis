namespace LakeArt {
FName Activity(Motion::Action action,int load){
    using Motion::Action;
    switch(action){
    case Action::Lift:return TEXT("LiftStock");
    case Action::Haul:return load==1?TEXT("Cradle"):TEXT("Burden");
    case Action::Chop:return TEXT("Fell");
    case Action::Mine:return TEXT("Quarry");
    case Action::Hammer:return TEXT("Drive");
    case Action::Craft:return TEXT("Make");
    case Action::Tend:return TEXT("Tend");
    case Action::Sip:return TEXT("Sip");
    case Action::Bite:return TEXT("Bite");
    case Action::Rest:return TEXT("Resting");
    case Action::Guard:return TEXT("Shield");
    case Action::Teach:return TEXT("Offer");
    case Action::Release:return TEXT("SetDown");
    default:return TEXT("Idle");
    }
}
}
bool AGrove::LakePerson(int i,const Storm& s,bool walking){
    using namespace LakeArt;
    using Motion::Action;
    auto* actor=Actors[i];
    if(!actor) return false;
    const auto& p=s.people[i];
    const auto& look=Family[i];
    const bool swapped=WinterMesh[i]!=(p.outfit==Outfit::Winter) || GrowthMesh[i]!=look.variant();
    LakeOutfit(i,p);
    const bool use=Wardrobe[i]!=Outfit::Unclothed;
    const bool visible=use && (IsolatedSubject<0 || IsolatedSubject==i);
    actor->SetVisibility(visible);
    const double range=(PreviousEye-Last[i]).Size();
    if(Cords[i]) Cords[i]->SetVisibility(visible && Detail>0 && range<1800);
    for(const TCHAR* part:{TEXT("Body"),TEXT("Arms"),TEXT("Forearm"),TEXT("Legs"),TEXT("Foot"),TEXT("Shin")})
        if(auto* batch=Batches.FindRef(*FString::Printf(TEXT("%s%d"),part,i))) batch->SetVisibility(!use);
    if(!use || !visible) return use;

    auto& m=Movement[i];
    m.observe(p,Clock,PlaybackRate);
    auto action=Motion::work(s,i,&look);
    bool conversation=s.hold && s.participant(i) && !s.transcript.empty() &&
        (s.transcript.back().actor==i || (s.transcript.back().audience.contains(i))) &&
        action!=Action::Guard && action!=Action::Sleep;
    bool speaker=conversation && s.transcript.back().actor==i;
    bool opening=Shoreline && s.talking() && s.session==1;
    double yaw=opening?(i?136:224):Heading[i];
    const double scale=(p.female?.968:1.035)*look.scale;
    bool moving=walking || (!PlaybackRate && m.speed>0);
    if(moving && action!=Action::Haul && action!=Action::Guard) action=Action::Idle;
    // At delivery the simulation is already at the pile while the visible
    // carrier finishes the last interpolated step. Blend SetDown on the
    // upper body over that stride. All other interrupts still cancel it.
    if(action==Action::Guard || action==Action::Sleep || conversation ||
       (moving && m.event!=Action::Release)){
        m.event=Action::Idle;
        m.pickedStone=false;
    }
    if(m.event!=Action::Idle) action=m.event;
    if(conversation && (action==Action::Teach || (speaker && Motion::stroke(action)))) action=Action::Idle;
    if(m.pickedStone && !conversation && action==Action::Idle) action=Action::Haul;
    if(action==Action::Sleep && !p.collapse){
        const int room=s.place(i);
        if(s.threshold(i)>=0 || (s.usesDoor(i,room) && !FHomeRoom::sleeping(s,i))) action=Action::Idle;
    }
    const bool sleeping=action==Action::Sleep;
    int course=p.project.claimed() && (p.task==Build || p.job.type>=100)?
        (p.job.type>=100?p.job.type:int(Construction::stage(p.work))):-1;
    const bool changed=m.performing!=action || m.course!=course;
    m.course=course;
    if(changed){
        m.performing=action;
        m.began=Clock;
    }
    if(changed || action!=Action::Lift) m.gripped=action==Action::Haul;
    auto transform=At(Last[i],yaw,scale);
    if(m.sampled<0 && p.collapse) m.recline=1;
    m.recline=FMath::FInterpConstantTo(m.recline,sleeping?1.:0.,MotionDelta,1.35);
    if(m.recline>0){
        double w=FMath::SmoothStep(0.,1.,m.recline);
        transform.SetRotation(FRotator(86*w,yaw,0).Quaternion());
        transform.AddToTranslation(FRotator(0,yaw,0).RotateVector(V(81,0,24)*(scale*w)));
    }
    if(look.curl && !sleeping)
        transform.AddToTranslation(V(0,0,-52*(1-cos(.5*PI*look.curl))*scale));
    actor->SetWorldTransform(transform);
    if(!swapped && !PlaybackRate && !MotionDelta && !m.clip.IsNone() && m.sampled==Clock && !m.stepOver) return true;
    const double sinceSample=FMath::Max(0.,Clock-m.sampled);
    if(!Evaluate(m,Last[i],{Picking::Subject::Resident,i},swapped || changed || speaker ||
        (conversation && range<2600) || (!sleeping && action!=Action::Idle && range<5000))) return true;
    if(changed && FParse::Param(FCommandLine::Get(),TEXT("MotionAudit")))
        UE_LOG(LogTemp,Display,TEXT("Resident %d task=%d action=%d load=%d time=%d"),i,int(p.task),int(action),p.load,s.time);

    const auto* args=FCommandLine::Get();
    const double time=Clock*(.95+.016*(p.id%7))*(1+.21*look.youth)+p.id*1.713;
    double phase=fmod(time/3.,1.);
    FName base=TEXT("Idle");
    const bool detailed=range<2600 || Priority==Picking::Target{Picking::Subject::Resident,i};
    auto accent=conversation?Respond(s,i,m,Clock,PlaybackRate,yaw,detailed):Accent{};
    if(conversation && !speaker && detailed && action==Action::Idle){
        const auto& from=s.people[s.transcript.back().actor].pos;
        const double bearing=atan2(from.x-p.pos.x,p.pos.y-from.y)*180/PI;
        accent.shake+=FMath::Clamp(FMath::FindDeltaAngleDegrees(yaw,bearing),-25.,25.);
    }
    if(action!=Action::Idle){
        accent.hands=NAME_None;
        accent.lean=0;
        if(action!=Action::Haul){accent.shake*=.35;accent.nod*=.4;accent.tilt*=.4;}
    }
    if(moving){
        base=look.hurt?TEXT("Limp"):m.speed>142?TEXT("Dash"):m.speed<78?TEXT("Creep"):TEXT("Pace");
        phase=fmod(m.gait.cycles,1.);
    }else if(!conversation && action==Action::Idle && range<2600){
        double moment=fmod(time,17.);
        if(moment<2.8){
            accent.hands=p.tired>.67?TEXT("Cuff"):(int(time/17)+i)%2?TEXT("Stretch"):TEXT("Cuff");
            accent.phase=moment/2.8;accent.weight=.7*sin(PI*accent.phase);
        }
    }
    if(action!=Action::Idle && !sleeping){
        auto hand=Activity(action,p.load);
        const double elapsed=Clock-m.began;
        const double progress=FMath::Clamp(1.-(m.until-Clock)/m.feedback,0.,1.);
        double beat=m.event==action?progress:fmod(time/1.53,1.);
        if(action==Action::Lift){
            // Hold at the bottom until the simulation grants inventory. If it arrived
            // in one tick, play the complete reach once, without restarting a bend.
            if(m.event==Action::Lift){
                beat=FMath::Min(1.,elapsed/m.feedback);
                beat=FMath::Min(beat,.48+.52*progress);
            }else beat=FMath::Min(.46,elapsed/1.45);
            m.gripped=beat>=.45 && (p.load || m.pickedStone);
        }
        if(Motion::stroke(action) && m.event!=action){
            // Stagger the return without changing the impact keys.
            const double cycle=action==Action::Hammer?1.06:action==Action::Mine?1.67:1.41;
            const double rest=.09*(p.id%4)+.24*p.tired;
            beat=FMath::Min(1.,fmod(elapsed,cycle+rest)/cycle);
        }
        // Stay lowered through care instead of returning to standing between
        // every two motions. Transition owns entering and leaving the crouch.
        if(action==Action::Tend && look.patient>=0) beat=.5+.09*sin(elapsed*4);
        if(action==Action::Guard) beat=.48+.04*sin(time*3);
        m.phase=beat;
        if(moving || action==Action::Haul){
            accent.hands=hand;accent.weight=1;accent.phase=beat;
        }else {base=hand;phase=beat;}
    }
    if(look.mourning && !moving && !conversation && (action==Action::Rest || action==Action::Idle)){
        base=TEXT("Mourn");phase=fmod(time/4.,1.);accent={};
    }
    if((base==TEXT("Limp") || base==TEXT("Mourn")) && !Clips.Contains(base))
        Clips.Add(base,StageAsset<UAnimSequence>(base.ToString()));
    if(FParse::Param(args,TEXT("LakePilot"))){base=TEXT("Pace");phase=fmod(Clock,1.);accent={};}
    if(FParse::Param(args,TEXT("LakeFit"))){base=TEXT("Stretch");phase=fmod(Clock/4.,1.);accent={};}
    if(JumpPhase>=0 || (m.stepOver && action==Action::Idle)){base=TEXT("Vault");phase=JumpPhase>=0?JumpPhase:Blend;accent={};}
    PoseBuffer pose;
    Sample(actor,Clips.FindRef(base),phase,pose);
    if(m.hands!=accent.hands){
        // A paused rebuild (or a stepped visit reset) has no outgoing
        // pose to fade from. Capturing it would freeze the old reach.
        if(!PlaybackRate && m.clip.IsNone()) m.lastHands.Reset();
        else m.lastHands=actor->BoneSpaceTransforms;
        m.hands=accent.hands;
        m.handChange=Clock;
    }
    if(!accent.hands.IsNone() && accent.weight>0 && !sleeping){
        PoseBuffer layer;
        Sample(actor,Clips.FindRef(accent.hands),accent.phase,layer);
        for(auto* name:{TEXT("ArmR"),TEXT("ElbowR"),TEXT("HandR"),TEXT("ArmL"),TEXT("ElbowL"),TEXT("HandL")}){
            int index=actor->GetBoneIndex(name);
            pose[index].BlendWith(layer[index],FMath::Min(1.,accent.weight));
        }
    }
    if(Clock-m.handChange<.16 && m.lastHands.Num()==pose.Num()){
        for(auto* name:{TEXT("ArmR"),TEXT("ElbowR"),TEXT("HandR"),TEXT("ArmL"),TEXT("ElbowL"),TEXT("HandL")}){
            int index=actor->GetBoneIndex(name);
            pose[index].BlendWith(m.lastHands[index],1.-FMath::SmoothStep(0.,.16,Clock-m.handChange));
        }
    }
    if(!sleeping && base!=TEXT("Vault")){
        double alert=conversation || Motion::stroke(action) || action==Action::Lift?0.:1.;
        double glance=sin(time*1.6)*FMath::SmoothStep(.3,.9,sin(time*.59));
        double turn=FMath::Clamp(m.turn*.038,-18.,18.);
        // Ease interrupted lines back to neutral even when the base clip stays Idle.
        const double ease=1-exp(-16*sinceSample);
        auto follow=[&](double& value,double goal){value+=(goal-value)*ease;};
        follow(m.shake,accent.shake);
        follow(m.nod,accent.nod);
        follow(m.tilt,accent.tilt);
        follow(m.lean,accent.lean);
        double head=FMath::Clamp(turn+m.shake+alert*glance*17,-39.,39.);
        double lean=m.lean+6*p.tired+4*(p.injury>0)-2*p.social;
        if(action==Action::Idle || action==Action::Rest || action==Action::Haul){
            lean+=9*look.fatigue-10*look.fit+3*look.youth;
            if(look.recovering) lean+=8*look.fit*(1-look.fit);
            if(moving) lean+=4*look.mourning;
        }
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("Head")),FRotator(-m.nod-9*p.tired-5*alert*glance-10*look.fatigue-5*look.fit,head,m.tilt).Quaternion());
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("Chest")),FRotator(-lean,m.shake*.22+turn*.35,alert*sin(time*1.15)*1.6).Quaternion());
        if(!moving && !conversation && action==Action::Idle) pose[actor->GetBoneIndex(TEXT("Hips"))].AddToTranslation(V(0,1.22*sin(time*1.21),0));
        if((moving || action==Action::Idle) && (range<2000 || Priority==Picking::Target{Picking::Subject::Resident,i})){
            const int entrance=s.threshold(i);
            for(auto boot:{TEXT("BootR"),TEXT("BootL")}){
                const int joint=actor->GetBoneIndex(boot);
                // A flat board supports the authored clip at the deck datum.
                // Do not bend the knees towards the ground beneath a platform.
                if(entrance>=0){
                    const auto foot=actor->GetComponentTransform().TransformPosition(Chain(actor,pose,joint).GetLocation());
                    const double surface=EntryHeight(s,entrance,foot);
                    if(FMath::Abs(surface-Last[i].Z)<.1 || surface>Height(foot.Y*.01,-foot.X*.01)+.1) continue;
                }
                Plant(*this,actor,pose,joint);
            }
        }
    }
    if(action==Action::Tend && look.patient>=0){
        const double reach=sin((Clock-m.began)*4);
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("ArmR")),FRotator(26+6*reach,0,0).Quaternion());
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("ArmL")),FRotator(26-6*reach,0,0).Quaternion());
    }
    // Ease from a seated scoot into the ordinary stride. Keep the same
    // armature and clothing. The push follows distance, even at fast rates.
    if(look.curl && !sleeping){
        const double w=look.curl;
        const double push=moving?sin(m.gait.cycles*2*PI):.26*sin(time*3);
        const auto& rest=actor->GetSkinnedAsset()->GetRefSkeleton().GetRefBonePose();
        auto bend=[&](FName joint,double pitch,double roll=0.){
            int index=actor->GetBoneIndex(joint);
            pose[index].BlendWith(rest[index],w);
            Rotate(actor,pose,index,FRotator(w*pitch,0,w*roll).Quaternion());
        };
        for(int side:{-1,1}){
            const double rock=side*push;
            bend(side<0?TEXT("ThighR"):TEXT("ThighL"),103+5*rock,side*10.);
            bend(side<0?TEXT("ShinR"):TEXT("ShinL"),-40-7*rock);
            bend(side<0?TEXT("BootR"):TEXT("BootL"),-18);
            bend(side<0?TEXT("ArmR"):TEXT("ArmL"),moving?-8+19*rock:14+8*rock,side*11.);
            bend(side<0?TEXT("ElbowR"):TEXT("ElbowL"),moving?16:56+10*rock);
        }
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("Chest")),FRotator((-10+4*push)*w,0,5*w*push).Quaternion());
    }
    Transition(actor,m,pose,base,Clock,PlaybackRate>1?.09:.21);
    actor->RefreshBoneTransforms();
    return true;
}

namespace LakeArt {
V Palm(UPoseableMeshComponent* actor,const TCHAR* hand,const TCHAR* elbow){
    auto wrist=actor->GetSocketLocation(hand);
    return wrist+(wrist-actor->GetSocketLocation(elbow)).GetSafeNormal()*7;
}
}
#if WITH_EDITOR
FVector AGrove::ReviewHand(int i,bool right) const {
    return Actors[i]->GetSocketTransform(right?TEXT("HandR"):TEXT("HandL"),RTS_Component).GetLocation();
}
#endif
void AGrove::Props(int i,const Person& p,HandProps& held,const Construction::Anchor& work){
    auto* actor=Actors[i];
    if(!actor->IsVisible()) return;
    auto palm=[&](const TCHAR* hand,const TCHAR* elbow){
        return LakeArt::Palm(actor,hand,elbow);
    };
    const auto& look=Family[i];
    if(look.wounded){
        auto& wraps=look.bandaged?held.wraps:held.marks;
        const double radius=(Wardrobe[i]==Outfit::Winter?10.6:p.female?7.4:9.)*actor->GetComponentScale().Z;
        wraps.Add(LakeArt::Forearm(actor->GetSocketLocation(TEXT("ElbowR")),actor->GetSocketLocation(TEXT("HandR")),radius));
    }
    V right=palm(TEXT("HandR"),TEXT("ElbowR"));
    auto& m=Movement[i];
    auto attach=[&](FName batch,TArray<FTransform>& slots,V at,double size){
        auto index=slots.Add(At(at,Heading[i],size));
        Targets.handheld.Emplace(i,Picking::Piece{Batches[batch],index});
    };
    if(m.clip==TEXT("Bite") || m.hands==TEXT("Bite"))
        attach(TEXT("Serving"),held.food,right+V(0,0,4),1.);
    else if(m.clip==TEXT("Sip") || m.hands==TEXT("Sip"))
        attach(TEXT("Cup"),held.drink,right+V(0,0,4),1.);
    else if(m.pickedStone && m.gripped)
        attach(TEXT("HandStone"),held.stone,(right+palm(TEXT("HandL"),TEXT("ElbowL")))*.5,.75);
    if(p.load && m.gripped){
        V left=palm(TEXT("HandL"),TEXT("ElbowL"));
        const double size=p.load==3?1.:p.load==2?.75:.56;
        held.timber.Add(FTransform(FRotationMatrix::MakeFromY(right-left).ToQuat(),(left+right)*.5+V(0,0,4),V(size)));
        Targets.poles.Add({Picking::Subject::Resident,i});
    }else if((p.tool || p.skills[StoneAxe]) && Motion::stroke(m.performing)){
        auto tool=At(right,Heading[i]);
        double pitch=Motion::toolPitch(m.performing,m.phase);
        tool.SetRotation(FRotator(pitch,Heading[i],0).Quaternion());
        if(FParse::Param(FCommandLine::Get(),TEXT("MotionAudit")) && m.phase>=.49 && m.phase<=.55){
            const auto body=actor->GetComponentTransform();
            const V tip=body.InverseTransformPositionNoScale(tool.TransformPosition(V(13,0,26)));
            UE_LOG(LogTemp,Display,TEXT("Tool sample %s phase=%.3f tip=%s"),*m.clip.ToString(),m.phase,*tip.ToString());
            if(work.active && m.performing==Motion::Action::Hammer){
                const V target=Ground(work.contact);
                const V worldTip=tool.TransformPosition(V(13,0,26));
                const double height=worldTip.Z-Ground(p.site).Z;
                UE_LOG(LogTemp,Display,TEXT("Joint design=%d female=%d phase=%d beat=%.3f xy=%.2f height=%.2f delta=%.2f grip=%.2f"),
                    p.project.design,int(p.female),work.phase,m.phase,FVector::Dist2D(worldTip,target),height,
                    height-100*work.height,FVector::Dist(right,tool.GetLocation()));
            }
        }
        held.axes.Add(tool);
        Targets.tools.Add(i);
    }
}
