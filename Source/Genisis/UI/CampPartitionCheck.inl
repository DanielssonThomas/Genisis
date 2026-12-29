#include "CampCouncilCheck.inl"

// Opt-in offscreen check. Drive the same setup controls as DesktopCheck using
// in-process key events only. Stop the realtime clock while cycling disk saves.
void AStormView::CampPartitionCheck(){
    using namespace Clearing;
    auto& state=Camp();
    auto& world=state.Sim;
    auto* controller=GetOwningPlayerController();
    const auto* args=FCommandLine::Get();
    auto finish=[&](bool passed,const TCHAR* reason){
        UE_LOG(LogTemp,Display,TEXT("CampPartition gate: %s frame=%d %s"),
            passed?TEXT("PASS"):TEXT("FAIL"),CheckFrame,reason);
        UKismetSystemLibrary::QuitGame(this,controller,EQuitPreference::Quit,false);
    };
    if(!FParse::Param(args,TEXT("RenderOffscreen")) || !FParse::Param(args,TEXT("OfflineLock")) ||
       !FParse::Param(args,TEXT("unattended")) || !FParse::Param(args,TEXT("NoSound")) ||
       !state.Minds.ForcedOffline || state.Minds.Calls){
        finish(false,TEXT("requires offline, silent, unattended, offscreen mode"));
        return;
    }
    const bool councils=FParse::Param(args,TEXT("CampCouncilCheck"));
    const int run=councils?5:CheckFrame/20; // Only the 30-person, three-camp setup.
    const int frame=councils?CheckFrame:CheckFrame%20;
    const int camps=1+run%3,roster=run<3?8:30;
    ++CheckFrame;
    const FString folder=FPaths::ConvertRelativePathToFull(FPaths::GetPath(VillageFiles::worldPath(TEXT("capture"))));
    auto imagePath=[&](const TCHAR* stage){
        return folder/FString::Printf(TEXT("Roster%d-Camps%d-%s.png"),roster,camps,stage);
    };
    auto capture=[&](const TCHAR* stage){
        FScreenshotRequest::RequestScreenshot(imagePath(stage),false,false);
    };
    auto captured=[&](const TCHAR* stage){
        const FString path=imagePath(stage);
        if(FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*path)<=0){
            UE_LOG(LogTemp,Error,TEXT("CampPartition missing capture %s"),*path);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("CampPartition capture %s"),*path);
        return true;
    };
    auto createGrove=[&](){
        Grove=GetWorld()->SpawnActor<AGrove>();
        Grove->Create(world,Graphics,EnvironmentEffects);
        Grove->SetRange(DrawMetres[RenderPreset]);
    };
    auto showCircle=[&](int camp){
        Focus=world.meetingCenter(camp);
        const FVector target=Grove->Ground(Focus);
        const FRotator view(-40,0,0);
        Eye->SetActorLocationAndRotation(target-view.Vector()*2100,view);
        Grove->ClearSight(Eye->GetActorLocation(),target,true);
        Grove->Sync(world,UIDelta,target,0);
    };
    if(frame==0){
        if(!IFileManager::Get().MakeDirectory(*folder,true)){finish(false,TEXT("capture directory"));return;}
        if(OpeningCamps!=1){finish(false,TEXT("default camp count"));return;}
        state.Voices=false;
        state.Rate=0;
        state.Setup=true;
        Recreate();
    }
    auto press=[&](int at,FKey key){
        if(frame!=at && frame!=at+1) return;
        auto* viewport=controller->GetWorld()->GetGameViewport()->Viewport;
        bool down=frame==at;
        controller->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),
            key,down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    press(2,roster==8?EKeys::Three:EKeys::Two);
    if(camps>=2) press(4,EKeys::K);
    if(camps==3) press(6,EKeys::K);
    press(8,roster==8?EKeys::Two:EKeys::Three);
    press(13,EKeys::Enter);
    if(state.Setup){
        const auto preview=PreviewWorld;
        Observer(Canvas->SizeX,Canvas->SizeY,false);
        if(!state.Setup && (!preview || preview->homeCamp!=world.homeCamp)){
            finish(false,TEXT("seeded preview membership changed at launch"));
            return;
        }
    }
    state.Rate=0;
    if(frame==12 && (!state.Setup || OpeningCamps!=camps || world.size()!=roster ||
        !PreviewWorld || PreviewWorld->size()!=roster || PreviewWorld->campCount()!=camps)){
        UE_LOG(LogTemp,Error,TEXT("CampPartition preview mismatch roster=%d camps=%d"),roster,camps);
        DesktopPassed=false;
    }
    if(frame==12) capture(TEXT("Setup"));
    if(frame==14 && !captured(TEXT("Setup"))){finish(false,TEXT("setup capture"));return;}
    if(councils && frame>=14){
        if(frame==14){
            if(state.Setup || OpeningCamps!=1 || !DesktopPassed || world.speaker()<0){
                finish(false,TEXT("council setup"));
                return;
            }
            if(const TCHAR* failure=CheckCampCouncils(world)){
                finish(false,failure);
                return;
            }
            createGrove();
        }
        // Move the camera a render frame before recording each inspector.
        const int camp=frame<16?0:1;
        if(frame==16 && !captured(TEXT("Camp1Leader"))){finish(false,TEXT("first leader capture"));return;}
        if(frame==14 || frame==16){
            showCircle(camp);
            return;
        }
        if(frame==19){
            if(!captured(TEXT("Camp2Pack"))){finish(false,TEXT("stock capture"));return;}
            if(world.modelDecisions){finish(false,TEXT("online council decision"));return;}
            finish(DesktopPassed,TEXT("two councils, isolated stock and disk restore"));
            return;
        }
        if(frame==18 && !captured(TEXT("Camp2Leader"))){finish(false,TEXT("second leader capture"));return;}
        Selected=world.council(camp).leader;
        if(Selected<0 || Selected>=roster || world.campOf(Selected)!=camp ||
           world.people[Selected].pos.distance(Focus)>3 || (camp && Focus.distance({})<5)){
            finish(false,TEXT("leader outside own meeting circle"));
            return;
        }
        Chronicle=false;
        LogSlide=0;
        Inspect=true;
        Inspected=Subject::Resident;
        InspectorSlide=1;
        const int requestedPage=frame==18?2:0;
        Page=requestedPage;
        LastPerson=-1;
        Interface();
        if(!Inspect || LastPerson!=Selected || LastPage!=requestedPage || Inspected!=Subject::Resident){
            finish(false,TEXT("council inspector"));
            return;
        }
        const TCHAR* leader=camp?TEXT("Camp2Leader"):TEXT("Camp1Leader");
        capture(frame==18?TEXT("Camp2Pack"):leader);
        return;
    }
    if(frame>=14 && frame<=16){
        if(state.Setup || world.size()!=roster || world.campCount()!=camps || world.speaker()<0 ||
           world.meetingCamp!=0 || world.listener>=0){
            finish(false,TEXT("opening meeting unavailable"));
            return;
        }
        if(frame==14){
            createGrove();
            showCircle(0);
            return;
        }
        if(frame==15){
            // Draw the first offline contribution, then let its speech hold expire
            // so the checkpoint still starts with an eligible speaker.
            const int first=world.speaker();
            const auto before=world.transcript.size();
            world.step();
            if(world.transcript.size()!=before+1 || world.transcript.back().actor!=first ||
               world.transcript.back().other>=0 || world.transcript.back().words.empty()){
                finish(false,TEXT("missing opening speech"));
                return;
            }
            const int speechTicks=world.hold;
            for(int tick=0;tick<speechTicks;++tick) world.step();
            Chronicle=true;
            ChatTab=1;
            LogSlide=1;
            Interface();
            capture(TEXT("Meeting"));
            return;
        }
        if(!captured(TEXT("Meeting"))){finish(false,TEXT("meeting capture"));return;}
        // The check returns before normal Tab handling. Open the first speaker's
        // plan directly, as in DesktopCheck, and require Details to draw it.
        Selected=world.transcript.back().actor;
        Inspect=true;
        Inspected=Subject::Resident;
        Page=0;
        LastPerson=-1;
        InspectorSlide=1;
        Interface();
        if(!Inspect || Inspected!=Subject::Resident || Page!=0 || LastPerson!=Selected ||
           Selected<0 || Selected>=roster || world.campOf(Selected)<0 || world.campOf(Selected)>=camps){
            UE_LOG(LogTemp,Error,TEXT("CampPartition inspect=%d subject=%d page=%d last=%d selected=%d roster=%d camps=%d slide=%.3f"),
                int(Inspect),int(Inspected),Page,LastPerson,Selected,roster,camps,InspectorSlide);
            finish(false,TEXT("resident plan inspector"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("CampPartition roster=%d camps=%d selected=%d camp=%d"),
            roster,camps,Selected+1,world.campOf(Selected)+1);
        capture(TEXT("Selected"));
        return;
    }
    if(frame!=17) return;
    if(!captured(TEXT("Selected"))){finish(false,TEXT("resident capture"));return;}
    if(Grove){Grove->Destroy();Grove=nullptr;}
    if(state.Setup || world.size()!=roster || world.campCount()!=camps || OpeningCamps!=1){
        finish(false,TEXT("setup launch or picker reset"));
        return;
    }

    for(int c=0;c<camps;++c){
        int speaker=world.speaker();
        if(speaker<0 || world.listener>=0 || world.meetingCamp!=c || world.campOf(speaker)!=c ||
           world.campSize(c)<roster/camps || world.campSize(c)>(roster+camps-1)/camps){
            finish(false,TEXT("opening group"));
            return;
        }
        world.people[speaker].remember("Private survey "+std::to_string(c));
        auto loaded=MakeUnique<Storm>();
        VillageFiles::identify(world);
        FString key=UTF8_TO_TCHAR(world.profileId.c_str());
        // Load into a fresh object so the in-memory meeting cannot mask a stale slot.
        if(VillageFiles::save(world)!=TEXT("Camp saved") ||
           VillageFiles::load(*loaded,false,key)!=TEXT("Camp restored") ||
           loaded->profileId!=world.profileId || loaded->snapshot()!=world.snapshot()){
            finish(false,TEXT("disk round trip"));
            return;
        }
        if(loaded->homeCamp!=world.homeCamp || loaded->speaker()!=speaker || loaded->meetingCamp!=c){
            finish(false,TEXT("meeting membership after reload"));
            return;
        }
        for(int i=0;i<roster;++i){
            if(loaded->people[i].story!=world.people[i].story ||
               loaded->participant(i)!=world.sameCamp(speaker,i)){
                finish(false,TEXT("private memories or participants after reload"));
                return;
            }
        }
        world=MoveTemp(*loaded);
        UE_LOG(LogTemp,Display,TEXT("CampPartition roster=%d camps=%d meeting=%d speaker=%d size=%d x=%.2f y=%.2f disk=PASS"),
            roster,camps,c+1,speaker+1,world.campSize(c),world.people[speaker].pos.x,world.people[speaker].pos.y);
        for(int tick=0;tick<400 && world.talking() && world.meetingCamp==c;++tick){
            if(world.listener>=0){finish(false,TEXT("forced contact"));return;}
            world.step();
        }
        for(const auto& line:world.transcript) for(int j=0;j<roster;++j){
            if(line.audience.contains(j) && !world.sameCamp(line.actor,j)){
                finish(false,TEXT("foreign meeting audience"));
                return;
            }
        }
    }
    if(world.talking() || world.modelDecisions || state.Minds.Calls){
        finish(false,TEXT("opening incomplete or online"));
        return;
    }
    if(run==5) finish(DesktopPassed,DesktopPassed?TEXT("six starts, twelve disk restores"):TEXT("preview mismatch"));
}
