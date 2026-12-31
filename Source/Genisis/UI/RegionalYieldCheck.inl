// Shares CampPartitionCheck's offline guard, isolated profile and capture gate.
constexpr int speciesCount=int(std::size(Storm::orchard));
const int stage=frame/8,subframe=frame%8;
if(!frame){
    if(!IFileManager::Get().MakeDirectory(*folder,true)){finish(false,TEXT("yield folder"));return;}
    auto opening=MakeUnique<Storm>(731,false,roster,Forest,false,Storm::ContinentalTerrain);
    world=MoveTemp(*opening);
    world.settle();
    if(!world.regionalYields || !world.validYields()){finish(false,TEXT("regional sites"));return;}
    state.Rate=0;
    state.Setup=state.Voices=false;
    world.turns=0;
    createGrove();
    Selected=0;
    ManualCamera=true;
    Following=Chronicle=HiddenUI=false;
    InspectorSlide=BodySlide=1;
}
if(stage>speciesCount){
    finish(captured(TEXT("Felled")),TEXT("regional harvest, picking, felling, disk reload"));
    return;
}
const auto& site=Storm::orchard[stage%speciesCount];
const bool stump=stage==speciesCount;
const FString label=stump?FString(TEXT("Felled")):FString(UTF8_TO_TCHAR(plantSpec(site.fruit).name));
if(!subframe){
    auto& stand=world.trees[site.stand];
    auto& gatherer=world.people[0];
    // Keep silhouettes and the harvest panel comparable in daylight.
    world.time+=(1080-world.time%720)%720;
    while(!growsIn(plantSpec(site.fruit).seasonMask,world.time,Storm::yearSeconds))
        world.time+=Storm::yearSeconds/4;
    ++world.stockRevision;
    world.growPlants();
    gatherer.pos=stand.pos;
    world.explore(stand.pos);
    world.observe(gatherer);
    if(!stump){
        if(!stand.ripe(world.time,Storm::yearSeconds)){finish(false,TEXT("ripening calendar"));return;}
    }else{
        const int before=stand.crop.units,wood=stand.stock;
        world.gatherNearby(0);
        if(stand.stock!=wood || stand.crop.units>=before || gatherer.lots.empty() ||
           gatherer.lots.front().plant!=stand.fruit){finish(false,TEXT("distinct fruit lot"));return;}
        world.extract(stand,stand.stock,gatherer);
        VillageFiles::identify(world);
        const FString profile=UTF8_TO_TCHAR(world.profileId.c_str());
        auto restored=MakeUnique<Storm>();
        if(VillageFiles::save(world)!=TEXT("Camp saved") ||
           VillageFiles::load(*restored,false,profile)!=TEXT("Camp restored") ||
           restored->snapshot()!=world.snapshot()){
            finish(false,TEXT("orchard disk restore"));return;
        }
        world=MoveTemp(*restored);
        world.time+=Storm::yearSeconds;
        world.growPlants();
        if(world.trees[site.stand].crop.units || world.trees[site.stand].stock){
            finish(false,TEXT("felled stand renewed"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("RegionalYield offline calls=%d harvest=%d wood=%d disk=PASS felled=PASS"),
            state.Minds.Calls,before,wood);
    }
    ObjectSpot=Focus=world.trees[site.stand].pos;
    world.people[0].pos.x+=2;
}
const FVector base=Grove->Ground(Focus);
const bool palm=site.fruit==PlantSpecies::Coconut;
const bool herb=site.fruit==PlantSpecies::Banana;
const FVector aim=base+FVector(0,0,stump?22:palm?385:herb?230:site.fruit==PlantSpecies::Mango?270:235);
const FRotator view(-22,palm?-18:12,0);
Eye->SetActorLocationAndRotation(aim-view.Vector()*(stump?610:palm?3050:herb?1910:site.fruit==PlantSpecies::Mango?2250:1980),view);
Grove->Sync(world,UIDelta,aim,0);
if(subframe==4){
    const Picking::Target key{Subject::Timber,site.stand};
    auto hits=Grove->Query(world,Eye->GetActorLocation(),view.Vector(),900.,4.);
    if(!hits.ContainsByPredicate([&](const auto& hit){return hit.target==key;})){
        finish(false,TEXT("fruit stand query"));return;
    }
    if(!Grove->Locate(world,key,ObjectSpot)){finish(false,TEXT("lost harvest target"));return;}
    Inspect=true;
    InspectorSlide=BodySlide=1;
    Inspected=key.kind;
    ObjectIndex=key.index;
    ObjectPart=key.part;
    DetailOffset=0;
}
Interface();
if(subframe==6){
    if(!Inspect || Current()!=Picking::Target{Subject::Timber,site.stand}){
        finish(false,TEXT("harvest inspector"));return;
    }
    capture(*label);
}
if(subframe==7 && !captured(*label)){finish(false,TEXT("missing silhouette"));return;}
