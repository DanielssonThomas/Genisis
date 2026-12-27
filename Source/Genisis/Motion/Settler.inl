namespace LakeArt {
FName Activity(Motion::Action action,int load){
    using Motion::Action;
    switch(action){
    case Action::Lift:return TEXT("Scoop");
    case Action::Haul:return load==1?TEXT("Cradle"):TEXT("Burden");
    case Action::Chop:return TEXT("Hew");
    case Action::Mine:return TEXT("Break");
    case Action::Hammer:return TEXT("Strike");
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
    const bool swapped=WinterMesh[i]!=(p.outfit==Outfit::Winter);
    LakeOutfit(i,p);
    const bool use=p.outfit!=Outfit::Unclothed;
    const bool visible=use && (IsolatedSubject<0 || IsolatedSubject==i);
    actor->SetVisibility(visible);
    const double range=(PreviousEye-Last[i]).Size();
    if(Cords[i]) Cords[i]->SetVisibility(visible && Detail>0 && range<1800);
    for(const TCHAR* part:{TEXT("Body"),TEXT("Arms"),TEXT("Forearm"),TEXT("Legs"),TEXT("Foot"),TEXT("Shin")})
        if(auto* batch=Batches.FindRef(*FString::Printf(TEXT("%s%d"),part,i))) batch->SetVisibility(!use);
    if(!use || !visible) return use;

    auto& m=Movement[i];
    m.observe(p,Clock,PlaybackRate);
    auto action=Motion::work(s,i);
    bool conversation=s.hold && s.participant(i) && !s.transcript.empty() &&
        (s.transcript.back().actor==i || (s.transcript.back().audience&(1u<<i))) &&
        action!=Action::Guard && action!=Action::Sleep;
    bool speaker=conversation && s.transcript.back().actor==i;
    bool opening=Shoreline && s.talking() && s.session==1;
    double yaw=opening?(i?136:224):Heading[i];
    const double scale=p.female?.968:1.035;
    bool moving=walking || (!PlaybackRate && m.speed>0);
    if(moving && action!=Action::Haul && action!=Action::Guard) action=Action::Idle;
    if(m.event!=Action::Idle && action!=Action::Guard && !conversation) action=m.event;
    if(conversation && action==Action::Teach) action=Action::Idle;
    if(m.pickedStone && !conversation && action==Action::Idle) action=Action::Haul;
    const bool sleeping=action==Action::Sleep;
    auto transform=At(Last[i],yaw,scale);
    m.recline=FMath::FInterpConstantTo(m.recline,sleeping?1.:0.,MotionDelta,1.35);
    if(m.recline>0){
        double w=FMath::SmoothStep(0.,1.,m.recline);
        transform.SetRotation(FRotator(86*w,yaw,0).Quaternion());
        transform.AddToTranslation(FRotator(0,yaw,0).RotateVector(V(81,0,24)*(scale*w)));
    }
    actor->SetWorldTransform(transform);
    if(!swapped && !PlaybackRate && !MotionDelta && !m.clip.IsNone() && m.sampled==Clock && !m.stepOver) return true;
    const double sinceSample=FMath::Max(0.,Clock-m.sampled);
    if(!Evaluate(m,Last[i],{Picking::Subject::Resident,i},speaker || action!=Action::Idle)) return true;

    const auto* args=FCommandLine::Get();
    const double time=Clock*(.95+.016*(p.id%7))+p.id*1.713;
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
        base=m.speed>142?TEXT("Dash"):m.speed<78?TEXT("Creep"):TEXT("Pace");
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
        double beat=m.event==action?FMath::Clamp(1.-(m.until-Clock)/.94,0.,1.):fmod(time/1.53,1.);
        if(action==Action::Guard) beat=.48+.04*sin(time*3);
        if(moving || action==Action::Haul){
            accent.hands=hand;accent.weight=1;accent.phase=beat;
        }else {base=hand;phase=beat;}
    }
    if(FParse::Param(args,TEXT("LakePilot"))){base=TEXT("Pace");phase=fmod(Clock,1.);accent={};}
    if(FParse::Param(args,TEXT("LakeFit"))){base=TEXT("Stretch");phase=fmod(Clock/4.,1.);accent={};}
    if(JumpPhase>=0 || m.stepOver){base=TEXT("Vault");phase=JumpPhase>=0?JumpPhase:Blend;accent={};}
    PoseBuffer pose;
    Sample(actor,Clips.FindRef(base),phase,pose);
    if(m.hands!=accent.hands){
        m.lastHands=actor->BoneSpaceTransforms;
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
        double alert=conversation?0.:1.;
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
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("Head")),FRotator(-m.nod-9*p.tired-5*alert*glance,head,m.tilt).Quaternion());
        Rotate(actor,pose,actor->GetBoneIndex(TEXT("Chest")),FRotator(-lean,m.shake*.22+turn*.35,alert*sin(time*1.15)*1.6).Quaternion());
        if(!moving && !conversation && action==Action::Idle) pose[actor->GetBoneIndex(TEXT("Hips"))].AddToTranslation(V(0,1.22*sin(time*1.21),0));
        if((moving || action==Action::Idle) && (range<2000 || Priority==Picking::Target{Picking::Subject::Resident,i})){
            Plant(*this,actor,pose,actor->GetBoneIndex(TEXT("BootR")));
            Plant(*this,actor,pose,actor->GetBoneIndex(TEXT("BootL")));
        }
    }
    Transition(actor,m,pose,base,Clock,PlaybackRate>1?.09:.21);
    actor->RefreshBoneTransforms();
    return true;
}

void AGrove::Props(int i,const Person& p,HandProps& held){
    auto* actor=Actors[i];
    if(!actor->IsVisible()) return;
    auto palm=[&](const TCHAR* hand,const TCHAR* elbow){
        auto wrist=actor->GetSocketLocation(hand);
        return wrist+(wrist-actor->GetSocketLocation(elbow)).GetSafeNormal()*7;
    };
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
    else if(m.pickedStone && m.hands==TEXT("Burden"))
        attach(TEXT("HandStone"),held.stone,(right+palm(TEXT("HandL"),TEXT("ElbowL")))*.5,.75);
    if(p.load && Movement[i].event!=Motion::Action::Chop){
        V left=palm(TEXT("HandL"),TEXT("ElbowL"));
        held.timber.Add(FTransform(FRotationMatrix::MakeFromY(right-left).ToQuat(),(left+right)*.5+V(0,0,5),V(p.load==3?1.:.56)));
        Targets.poles.Add({Picking::Subject::Resident,i});
    }else if((p.tool || p.skills[StoneAxe]) && (Movement[i].clip==TEXT("Hew") || Movement[i].hands==TEXT("Hew") || Movement[i].hands==TEXT("Break") ||
              Movement[i].clip==TEXT("Break") || Movement[i].clip==TEXT("Strike"))){
        auto tool=At(right,Heading[i]);
        V arm=right-actor->GetSocketLocation(TEXT("ElbowR"));
        tool.SetRotation(FRotator(arm.Rotation().Pitch-64,Heading[i],0).Quaternion());
        held.axes.Add(tool);
        Targets.tools.Add(i);
    }
}
