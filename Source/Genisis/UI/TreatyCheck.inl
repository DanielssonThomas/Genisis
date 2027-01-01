if(frame==0){
    state.Voices=false;
    state.Rate=0;
    state.Setup=false;
    if(!IFileManager::Get().MakeDirectory(*folder,true)){finish(false,TEXT("treaty capture directory"));return;}
    if(!Civilization::offlineShift(world)){
        finish(false,TEXT("offline silver shift"));return;
    }
    Selected=2;
    VillageFiles::identify(world);
    const FString profile=UTF8_TO_TCHAR(world.profileId.c_str());
    auto restored=MakeUnique<Storm>();
    if(VillageFiles::save(world)!=TEXT("Camp saved") ||
       VillageFiles::load(*restored,false,profile)!=TEXT("Camp restored") ||
       restored->snapshot()!=world.snapshot()){
        finish(false,TEXT("silver shift disk restore"));return;
    }
    for(int tick=0;tick<3;++tick){
        world.step();
        restored->step();
    }
    if(world.people[0].silver!=1 || world.people[2].silver!=1 || world.silverLeft!=Storm::SilverReserve-2 ||
       world.modelDecisions || state.Minds.Calls || world.snapshot()!=restored->snapshot()){
        finish(false,TEXT("silver shift continuation"));return;
    }
    UE_LOG(LogTemp,Display,TEXT("Treaty shift disk=PASS holder=%d miner=%d left=%d calls=%d"),
        world.people[0].silver,world.people[2].silver,world.silverLeft,world.modelDecisions);
    world=MoveTemp(*restored);
    createGrove();
    Following=ManualCamera=true;
    Focus=world.people[Selected].pos;
    const FVector target=Grove->Ground(Focus);
    const FRotator view(-40,0,0);
    Eye->SetActorLocationAndRotation(target-view.Vector()*1400,view);
    Grove->ClearSight(Eye->GetActorLocation(),target,true);
    Grove->Sync(world,UIDelta,target,0);
}
Chronicle=false;
LogSlide=0;
Inspect=true;
Inspected=Subject::Resident;
InspectorSlide=BodySlide=1;
Page=4;
LastPerson=-1;
Interface();
if(!Inspect || Inspected!=Subject::Resident || LastPerson!=Selected || LastPage!=4 ||
   world.silverShiftsPaid(Selected)!=1){
    finish(false,TEXT("silver shift resident receipt"));return;
}
if(frame==3) capture(TEXT("SilverShift"));
if(frame==5) finish(captured(TEXT("SilverShift")),TEXT("offline silver shift and reload"));
