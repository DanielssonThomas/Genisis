if(frame==0){
    state.Voices=false;
    state.Rate=0;
    state.Setup=false;
    if(!IFileManager::Get().MakeDirectory(*folder,true) || !Civilization::threeTowns(world) ||
       !Civilization::townVote(world)){
        finish(false,TEXT("three town vote"));return;
    }
    Selected=2;
    VillageFiles::identify(world);
    const FString profile=UTF8_TO_TCHAR(world.profileId.c_str());
    auto restored=MakeUnique<Storm>();
    if(VillageFiles::save(world)!=TEXT("Camp saved") ||
       VillageFiles::load(*restored,false,profile)!=TEXT("Camp restored") ||
       restored->snapshot()!=world.snapshot()){
        finish(false,TEXT("association disk restore"));return;
    }
    for(Storm* current:{&world,restored.Get()}){
        if(!current->convene(2,Charter::JointSurvey,0,0) || !current->council(0).groupPlan.civic ||
           !current->council(1).groupPlan.civic || current->council(2).groupPlan.civic){
            finish(false,TEXT("delegated survey"));return;
        }
        for(int tick=0;tick<6;++tick) current->step();
    }
    if(world.snapshot()!=restored->snapshot() || world.modelDecisions || state.Minds.Calls ||
       world.siteRights(0,2) || !world.hallRecognized(world.associations.front())){
        finish(false,TEXT("association continuation"));return;
    }
    world=MoveTemp(*restored);
    UE_LOG(LogTemp,Display,TEXT("Association disk=PASS towns=3 joined=2 declined=1 surveys=2 calls=%d"),world.modelDecisions);
}
if(!inspectMemory() || !world.associations.front().citizen(Selected)){
    finish(false,TEXT("association memory"));return;
}
if(frame==3) capture(TEXT("SharedHall"));
if(frame==5) finish(captured(TEXT("SharedHall")),TEXT("voluntary federation and reload"));
