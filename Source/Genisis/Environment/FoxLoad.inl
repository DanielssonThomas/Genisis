// Prefetch the additional species before first discovery. Retain the handle
// through Grove's lifetime so the accepted wildlife player resolves loaded objects.
void AGrove::PrepareFox(){
    TArray<FSoftObjectPath> paths;
    for(auto id:{TEXT(""),TEXT("Idle"),TEXT("Scent"),TEXT("Alert"),TEXT("Walk"),TEXT("Stalk"),TEXT("Run"),
            TEXT("Escape"),TEXT("Rush"),TEXT("Eat"),TEXT("Drink"),TEXT("Rest"),TEXT("Rise"),TEXT("Turn"),
            TEXT("Leap"),TEXT("Start"),TEXT("Stop"),TEXT("Threat"),TEXT("Defend")}){
        paths.Emplace(FString::Printf(TEXT("/Game/Art/Wildlife/Fox/Fox%s.Fox%s"),id,id));
    }
    FoxLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(paths);
}
