// Visible animals must have a skin on the first frame. Their normal player
// owns those references. Prefetch the remaining cast during world creation,
// holding one streamable handle so GC cannot evict them before discovery.
void AGrove::PrepareWildlife(const Storm& s){
    TSet<int> accounted;
    for(const auto& beast:s.beasts)
        if(s.revealed(beast.pos) && s.time>=beast.awayUntil) accounted.Add(beast.kind);

    TArray<FSoftObjectPath> paths;
    for(const auto& beast:s.beasts){
        if(accounted.Contains(beast.kind)) continue;
        accounted.Add(beast.kind);
        if(beast.kind==Storm::Hare){
            paths.Emplace(TEXT("/Game/Art/Lakeside/Hare.Hare"));
            continue;
        }
        const FString species(UTF8_TO_TCHAR(beast.species()));
        const FString base=TEXT("/Game/Art/Wildlife/")+species+TEXT("/");
        for(const TCHAR* id:{TEXT(""),TEXT("Idle"),TEXT("Scent"),TEXT("Alert"),TEXT("Walk"),TEXT("Stalk"),
                TEXT("Run"),TEXT("Escape"),TEXT("Rush"),TEXT("Eat"),TEXT("Drink"),TEXT("Rest"),TEXT("Rise"),
                TEXT("Turn"),TEXT("Leap"),TEXT("Start"),TEXT("Stop"),TEXT("Threat"),TEXT("Defend")}){
            const FString name=species+id;
            if(name!=TEXT("DeerRush")) paths.Emplace(base+name+TEXT(".")+name);
        }
    }
    if(!paths.IsEmpty()) WildlifeLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(paths);
}
