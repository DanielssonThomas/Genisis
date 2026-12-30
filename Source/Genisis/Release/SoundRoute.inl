// The original camera arm requires NoSound. The opt-in observer has its own allowlist.
static bool SoundRouteRequested(){
    return RendererRequested() || FParse::Param(FCommandLine::Get(),TEXT("SoundRouteCheck"));
}

static bool SoundRouteAllowed(UWorld* world){
    if(RendererRequested()) return RendererLaunch(world);
    const TCHAR* args=FCommandLine::Get();
    if(!world || world->WorldType!=EWorldType::Game || !GEngine || GEngine->UseSound() ||
       !FApp::IsUnattended() || !FApp::CanEverRender()) return false;
    for(auto flag:Clearing::SoundRoute::requiredSwitches)
        if(!FParse::Param(args,UTF8_TO_TCHAR(flag.data()))) return false;
    // FParse also recognizes slash-prefixed params. Reject positional
    // arguments and other modes, even when the ordinary switch parser skips them.
    FString token;
    bool profile=false,log=false;
    while(FParse::Token(args,token,false)){
        if(!token.RemoveFromStart(TEXT("-")) || token.Contains(TEXT(" -")) ||
           token.Contains(TEXT(" /")) || token.Contains(TEXT("\t"))) return false;
        if(token.StartsWith(TEXT("UserDir=")) && token.Len()>8 && !profile){
            profile=true;
            continue;
        }
        if(token.StartsWith(TEXT("abslog=")) && token.Len()>7 && !log){
            log=true;
            continue;
        }
        if(!Clearing::SoundRoute::allowedSwitch(TCHAR_TO_UTF8(*token))) return false;
    }
    return profile && log;
}

static void StopSoundRoute(AStormMode& owner,const TCHAR* reason){
    StopRenderer(owner);
    owner.Finished=true;
    owner.SetActorTickEnabled(false);
    UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck STOP %s time=%d steps=%d calls=%d validated=%d"),
        reason,owner.Sim.time,owner.CompletedSteps,owner.Minds.Calls,owner.Sim.modelDecisions);
    FPlatformMisc::RequestExit(false,TEXT("Genisis.SoundRouteCheck"));
}

void AStormView::DrawSoundRoute(double stamp){
    using Clearing::SoundView;
    auto& owner=Camp();
    auto& world=owner.Sim;
    auto& policy=owner.Minds;
    auto stop=[&](const TCHAR* reason){StopSoundRoute(owner,reason);};
    auto* player=GetOwningPlayerController();
    if(!Canvas || Canvas->SizeX!=1920 || Canvas->SizeY!=1080 || !Eye || !player ||
       player->GetViewTarget()!=Eye.Get() || !policy.ForcedOffline || !policy.Locked || policy.Calls ||
       policy.Completed || policy.Arrivals || policy.Failed || policy.Blocked || world.modelDecisions ||
       owner.Voices || owner.Rate!=1) return stop(TEXT("invalid viewport or offline policy"));

    // The setup draw can precede the first hardware update by a long stall.
    // Anchor both diagnostic arms on the next draw, before that update.
    if(LastFrame>0){
        if(!RouteStart) RouteStart=stamp;

        while(stamp<RouteStart){
            FPlatformProcess::SleepNoStats(float(RouteStart-stamp));
            stamp=FPlatformTime::Seconds();
        }
        // Keep missed deadlines on the original timeline so late draws catch up.
        RouteStart+=1./30.;
    }
    if(LastFrame>0 && stamp-LastFrame>=45.) return stop(TEXT("draw gap"));
    if(!SoundPath.IsSet()){
        PrepareRoute();
        if(!owner.Message.IsEmpty()) return stop(TEXT("definitions failed"));
        auto* scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
        if(!scale || scale->GetFloat()!=100) return stop(TEXT("invalid resolution scale"));
        UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck start seed=731 pre=%d rate=%d medium=%d width=%d height=%d scale=%.2f"),
            world.time,owner.Rate,Fidelity,Canvas->SizeX,Canvas->SizeY,
            double(scale->GetFloat()));
        SoundActor=Clearing::SoundRoute::movingResident(world);
        if(SoundActor<0) return stop(TEXT("invalid pre-roll or no moving resident"));
        const auto site=Clearing::SoundRoute::townSite(world);
        if(!site) return stop(TEXT("missing reference town site"));
        SoundPath.Emplace(SoundActor,*site);
        Grove=GetWorld()->SpawnActor<AGrove>();
        if(!Grove) return stop(TEXT("scene unavailable"));
        Grove->Create(world,Graphics,EnvironmentEffects);
        Grove->SetRange(DrawMetres[RenderPreset]);
        stamp=FPlatformTime::Seconds();
    }
    const int actor=world.workerIndex(SoundActor);
    if(actor<0 || !Grove || !Grove->FitsRoster(world)) return stop(TEXT("resident lost"));
    Clearing::Point spot;
    if(!Grove->Locate(world,{Subject::Resident,actor},spot)) return stop(TEXT("locate failed"));
    const FVector before=Grove->Character(actor);
    const Clearing::Point shown{before.Y*.01,-before.X*.01};
    const int64 ns=int64(stamp*1.e9);
    const auto frame=SoundPath->draw(ns,world,shown);
    if(!frame.valid || before.ContainsNaN()) return stop(TEXT("invalid draw"));
    const auto leg=frame.next;
    const bool crossing=frame.closed!=leg;
    if(crossing || frame.storm || !LastFrame){
        const auto state=world.snapshot();
        if(state.empty()) return stop(TEXT("missing state"));
        UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck boundary ns=%lld closed=%d next=%d time=%d steps=%d progress=%d crc=%08x storm=%d"),
            ns,int(frame.closed),int(leg),world.time,owner.CompletedSteps,owner.WorldProgress,
            FCrc::MemCrc32(state.data(),int32(state.size())),int(frame.storm));
    }
    UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck draw ns=%lld engine=%llu closed=%d next=%d wall=%.9f dt=%.9f time=%d steps=%d phase=%d backlog=%.9f sim_ms=%.6f adults=%d decisions=%d arrivals=%d calls=%d completed=%d validated=%d blocked=%d failed=%d rain=%d start=%d end=%d roofs=%d"),
        ns,GFrameCounter,int(frame.closed),int(leg),LastFrame?stamp-LastFrame:0.,double(GetWorld()->GetDeltaSeconds()),world.time,owner.CompletedSteps,
        world.phaseIndex,owner.Seconds,owner.SimMs,world.population(),world.decisions,policy.Arrivals,policy.Calls,
        policy.Completed,world.modelDecisions,policy.Blocked,policy.Failed,int(world.rain()),world.start,world.end,world.roofs());
    if(RendererRequested() && !ObserveRenderer(owner,leg,ns))
        return stop(TEXT("invalid renderer witness"));
    if(frame.closed==SoundView::Follow && crossing && !SoundMoved)
        return stop(TEXT("stationary follow"));
    if(leg==SoundView::Done){
        stop(SoundTown?TEXT("camera complete"):TEXT("insufficient town coverage"));
        return;
    }
    if(frame.storm){
        world.stormNow();
        world.end=world.time+240;
        UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck storm ns=%lld step=%d time=%d start=%d end=%d"),
            ns,owner.CompletedSteps,world.time,world.start,world.end);
    }
    Zoom=Desired=frame.zoom;
    Tilt=frame.tilt;
    Angle=frame.angle;
    ManualCamera=true;
    if(crossing){
        Following=frame.following;
        Inspect=frame.inspect;
        if(Following){
            Inspected=Subject::Resident;
            Selected=frame.selected;
            SoundEntry=before;
        }
    }
    if(frame.focus) Focus=*frame.focus;
    const double dt=GetWorld()->GetDeltaSeconds();
    if(!FMath::IsFinite(dt) || dt<0.) return stop(TEXT("invalid world delta"));
    if(Following!=frame.following || Inspect!=frame.inspect ||
       (Following && (Selected!=actor || !Grove->Locate(world,Current(),spot))))
        return stop(TEXT("lost follow"));
    const Clearing::Point prior=Focus;
    FollowSubject(dt);
    if(Following){
        const double alpha=FMath::Clamp(dt*9.,0.,1.);
        const Clearing::Point expected{prior.x+(shown.x-prior.x)*alpha,prior.y+(shown.y-prior.y)*alpha};
        if(Focus.distance(expected)>1.e-5) return stop(TEXT("follow drift"));
        if((SoundEntry-before).Size2D()>1.) SoundMoved=true;
    }

    Grove->Compose(Eye->GetCameraComponent()->PostProcessSettings,Zoom);
    FVector aim=Grove->Ground(Focus);
    aim.Z+=140*FMath::SmoothStep(24.,58.,Zoom);
    FRotator view(-Tilt,Angle,0);
    PlaceEye(dt,aim,view);
    const auto eye=Eye->GetActorLocation();
    const auto rotation=Eye->GetActorRotation();
    if(CameraRoom || aim.ContainsNaN() || eye.ContainsNaN() || rotation.ContainsNaN() || !rotation.Equals(view,.001) ||
       !eye.Equals(aim-view.Vector()*(60000/Zoom),.01)) return stop(TEXT("unexpected eye transform"));
    Grove->ClearSight(eye,aim,CameraRoom || (Following && Inspect));
    Grove->Prioritize(Current());
    Grove->Sync(world,dt,aim,owner.Rate);
    Grove->Highlight({},Current());
    const FVector after=Grove->Character(actor);
    if(after.ContainsNaN()) return stop(TEXT("invalid displayed pose"));
    int visible=0;
    if(leg==SoundView::Town || leg==SoundView::Overview){
        for(const auto& person:world.people){
            if(person.departed || person.work!=180) continue;
            const FVector ground=Grove->Ground(person.site);
            FVector2D pixel=FVector2D::ZeroVector;
            const bool projected=player->ProjectWorldLocationToScreen(ground,pixel);
            const bool inside=projected && pixel.X>=0 && pixel.X<Canvas->SizeX && pixel.Y>=0 && pixel.Y<Canvas->SizeY;
            if(inside) ++visible;
            if(crossing || SoundProjectionTime!=world.time || (inside && leg==SoundView::Town && !SoundTown))
                UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck site ns=%lld time=%d view=%d owner=%d xy=%.6f,%.6f ground=%s projected=%d pixel=%.3f,%.3f inside=%d"),
                    ns,world.time,int(leg),person.id,person.site.x,person.site.y,*ground.ToString(),int(projected),pixel.X,pixel.Y,int(inside));
        }
        SoundProjectionTime=world.time;
        if(leg==SoundView::Town && !crossing && visible>0) SoundTown=true;
    }
    UE_LOG(LogTemp,Display,TEXT("SoundRouteCheck pose ns=%lld resident=%d slot=%d selected=%d follow=%d inspect=%d room=%d zoom=%.4f tilt=%.4f angle=%.6f focus=%.6f,%.6f before=%s after=%s aim=%s eye=%s rotation=%s projected=%d range=%.6f fov=%.4f"),
        ns,SoundActor,Selected,world.people[Selected].id,int(Following),int(Inspect),CameraRoom?1:0,
        Zoom,Tilt,Angle,Focus.x,Focus.y,*before.ToString(),*after.ToString(),*aim.ToString(),*eye.ToString(),*rotation.ToString(),visible,(eye-aim).Size(),double(Eye->GetCameraComponent()->FieldOfView));
    LastFrame=stamp;
}
