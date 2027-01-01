// Observe ordinary offline play from the opening through the first private
// account. Compare the next 90 steps with a fresh disk restore.
if(frame==0){
    state.Voices=false;
    state.Rate=0;
    state.Setup=false;
    if(!IFileManager::Get().MakeDirectory(*folder,true)){finish(false,TEXT("contact capture directory"));return;}
    world=Storm(731,false,8,Forest,false,Storm::CampTerrain);
    world.settle(2);
    if(!world.introductions.empty()){finish(false,TEXT("premature contact"));return;}
    for(int tick=0;tick<600 && world.introductions.empty();++tick) world.step();
    if(world.introductions.empty()){finish(false,TEXT("no contact"));return;}
    auto& row=world.introductions.front();
    Selected=row.observer;
    if(world.sameCamp(row.observer,row.visitor) || row.source>=0 ||
       world.options(Selected).find(world.accountText(row))==std::string::npos){
        finish(false,TEXT("missing private account"));return;
    }
    VillageFiles::identify(world);
    const FString profile=UTF8_TO_TCHAR(world.profileId.c_str());
    auto restored=MakeUnique<Storm>();
    if(VillageFiles::save(world)!=TEXT("Camp saved") ||
       VillageFiles::load(*restored,false,profile)!=TEXT("Camp restored") ||
       restored->snapshot()!=world.snapshot()){
        finish(false,TEXT("first meeting disk restore"));return;
    }
    UE_LOG(LogTemp,Display,TEXT("First contact observer=%d t=%d disk=PASS %s"),Selected+1,world.time,
        UTF8_TO_TCHAR(world.accountText(row).c_str()));
    for(int tick=0;tick<90;++tick){
        world.step();
        restored->step();
    }
    if(world.modelDecisions || state.Minds.Calls || world.snapshot()!=restored->snapshot()){
        finish(false,TEXT("contact continuation"));return;
    }
    world=MoveTemp(*restored);
}
if(!inspectMemory() || world.introductions.empty() || !world.account(Selected,world.introductions.front().visitor)){
    finish(false,TEXT("visitor memory inspector"));return;
}
if(frame==3) capture(TEXT("VisitorMemory"));
if(frame==5) finish(captured(TEXT("VisitorMemory")),TEXT("offline first contact and reload"));
