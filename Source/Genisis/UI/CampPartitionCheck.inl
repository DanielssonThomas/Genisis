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
    const int run=CheckFrame/20,frame=CheckFrame%20;
    const int camps=1+run%3,roster=run<3?8:30;
    ++CheckFrame;
    if(frame==0){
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
    press(14,EKeys::Enter);
    if(state.Setup) Observer(Canvas->SizeX,Canvas->SizeY,false);
    state.Rate=0;
    if(frame==12 && (!state.Setup || OpeningCamps!=camps || world.size()!=roster ||
        !PreviewWorld || PreviewWorld->size()!=roster || PreviewWorld->campCount()!=camps)){
        UE_LOG(LogTemp,Error,TEXT("CampPartition preview mismatch roster=%d camps=%d"),roster,camps);
        DesktopPassed=false;
    }
    if(frame!=17) return;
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
