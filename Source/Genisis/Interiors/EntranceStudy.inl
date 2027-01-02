// Editor-only observation. Use the same paid fitting and offline route as the
// portable regression. Record the displayed positions before each next step.
bool entranceStudy(UWorld& world,AStormMode& mode,APlayerController& player){
    auto& s=mode.Sim;
    if(!frame){
        const bool roomy=!FParse::Param(FCommandLine::Get(),TEXT("LegacyEntrance"));
        if(!mode.Minds.ForcedOffline || !DoorTrial::opening(s,design?WovenFlap:PivotDoor,roomy,true)) return false;
        mode.Setup=false;
        mode.Rate=0;
        mode.Seconds=0;
        mode.Voices=false;
        lastOperator=0;
        s.explored.set();
        ++mode.Restores;
        path=directory/(design?TEXT("Flap"):TEXT("Pivot"));
        IFileManager::Get().MakeDirectory(*path,true);
        ++frame;
        return write(path/TEXT("motion.csv"),TEXT("frame,time,phase,level,step,leaving,root_x,root_y,root_z,opening,contact_cm,actor\n"));
    }
    mode.Seconds=0;
    // Keep the full wall in the outside view. Follow and overhead expose
    // the same moving parts with the actual resident cutaway.
    if(!reverse && (frame==12 || frame==13)){
        auto* viewport=world.GetGameViewport()->Viewport;
        player.InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::F,
            frame==12?IE_Pressed:IE_Released,frame==12?1.f:0.f,false,FPlatformTime::Cycles64()));
    }
    if(frame>=16){
        TActorIterator<AGrove> it(&world);
        if(!it || !it->FitsRoster(s)) return false;
        Site site(**it,s,false);
        if(frame==18 && (overhead || reverse)){
            const FVector aim=site.deck.TransformPosition(FVector(-180,0,95));
            const FVector eye=site.deck.TransformPosition(overhead?FVector(-295,0,620):FVector(-570,165,155));
            auto* camera=world.SpawnActor<ACameraActor>(eye,(aim-eye).Rotation());
            if(!camera) return false;
            camera->GetCameraComponent()->SetFieldOfView(58.f);
            normalView=player.GetViewTarget();
            exterior=camera;
            player.SetViewTarget(camera);
        }
        if(frame>20 && (overhead || reverse) && player.GetViewTarget()!=exterior.Get()) return false;
        const auto& d=s.doorway(0);
        // A pending sleep request is not a sleeping pose. The adult waiting
        // on the apron must remain upright while the host passes outward.
        if(frame==330 || frame==390){
            auto* guest=it->ReviewBody(1);
            if(!guest || !guest->IsVisible()) return false;
            const double height=guest->GetSocketLocation(TEXT("Head")).Z-it->Character(1).Z+85;
            UE_LOG(LogTemp,Display,TEXT("Waiting guest head above root %.2f cm"),height);
            if(height<100.) return false;
        }
        if(s.doorPlatform(0) && d.actor>=0 && !s.insideDoor(d.actor) &&
           (frame==60 || frame==98 || frame==420 || frame==540)){
            auto* body=it->ReviewBody(d.actor);
            if(!body || !body->IsVisible()) return false;
            auto* data=body->GetSkeletalMeshRenderData();
            auto* weights=body->GetSkinWeightBuffer(0);
            if(!data || !data->LODRenderData.Num() || !weights) return false;
            TArray<FMatrix44f> matrices;
            TArray<FVector3f> vertices;
            body->GetCurrentRefToLocalMatrices(matrices,0);
            USkinnedMeshComponent::ComputeSkinnedPositions(body,vertices,matrices,data->LODRenderData[0],*weights);
            FBox feet(ForceInit);
            for(const auto& vertex:vertices){
                const auto point=site.local(body->GetComponentTransform().TransformPosition(FVector(vertex)));
                if(point.Z<10) feet+=point;
            }
            if(!feet.IsValid || !write(path/TEXT("feet.csv"),FString::Printf(TEXT("%d,%d,%s,%s\n"),
                    frame,d.actor,*coordinates(feet.Min),*coordinates(feet.Max)),true)) return false;
        }
        const TCHAR* phase=d.phase==Storm::Doorway::Opening?TEXT("opening"):
            d.phase==Storm::Doorway::Crossing?TEXT("crossing"):
            d.phase==Storm::Doorway::Closing?TEXT("closing"):TEXT("idle");
        if(d.actor>=0) lastOperator=d.actor;
        const auto root=site.local(it->Character(lastOperator)-FVector(0,0,85));
        if(!write(path/TEXT("motion.csv"),FString::Printf(TEXT("%d,%d,%s,%d,%d,%d,%s,%.5f,%.4f,%d\n"),
            frame,s.time,phase,int(d.level),int(d.step),int(d.leaving),*coordinates(root),
            it->ReviewOpening(0),it->ReviewContact(0),d.actor),true)) return false;
    }
    // Stop at the half-open endpoint, restore in place and single-step to clear.
    if(frame==28 || frame==120) mode.Rate=1;
    if(frame==90) mode.Rate=0;
    if(frame==100){
        const auto saved=s.snapshot();
        if(saved.empty() || !s.restore(saved) || s.snapshot()!=saved) return false;
        s.controlled.fill(true);
    }
    if(frame==270){
        auto& resident=s.people[0];
        resident.task=Walk;
        s.destination[0]=resident.project.local(resident.site,6.,-1.);
        auto& guest=s.people[1];
        resident.guest=1;
        guest.bed=0;
        guest.pos=resident.project.local(resident.site,3.8,1.);
        guest.task=Sleep;
        guest.tired=.7;
        guest.thirst=guest.hunger=0;
    }
    if(frame==30 || frame==60 || frame==112 ||
       (frame>=150 && frame<=810 && frame%30==0)) s.step();
    for(const auto& shot:TMap<int,FString>{{60,TEXT("open")},{97,TEXT("pause")},{108,TEXT("reload")},
            {177,TEXT("cross")},{237,TEXT("close")},{267,TEXT("sleep")},{300,TEXT("leave")},
            {386,TEXT("exit")},{446,TEXT("return")},{531,TEXT("yield")},{650,TEXT("guest")}}){
        if(frame==shot.Key) FScreenshotRequest::RequestScreenshot(path/(shot.Value+TEXT(".png")),false,false);
    }
    if(++frame==841){
        if(mode.Minds.Calls || !s.insideDoor(1) || s.insideDoor(0)) return false;
        if(exterior.IsValid()){
            player.SetViewTarget(normalView.Get());
            exterior->Destroy();
        }
        if(++design==2){
            design=Construction::Designs;
            UE_LOG(LogTemp,Display,TEXT("Dwelling survey complete: offline captures only"));
            FPlatformMisc::RequestExit(false);
        }else frame=0;
    }
    return true;
}
