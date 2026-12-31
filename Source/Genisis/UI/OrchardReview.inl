// Paused scenery comparison only. Move the specimens in this disposable
// opening, leaving the ordinary generator, materials and camera lens in use.
constexpr int pairs=int(std::size(Storm::orchard)),views=9,hold=100;
constexpr Wood reference[pairs]={Oak,Birch,Willow,Birch,Oak};
const bool control=FParse::Param(args,TEXT("OrchardControl"));
const int pair=frame/(views*hold),shot=(frame/hold)%views,tick=frame%hold;
if(!frame){
    if(!IFileManager::Get().MakeDirectory(*folder,true)){finish(false,TEXT("review directory"));return;}
    UE_LOG(LogTemp,Display,TEXT("Orchard preset=%s geometry=%d foliage=%d textures=%d effects=%d range=%d control=%d"),
        Meadow::Levels[Fidelity].Name,Graphics.Geometry,Graphics.Foliage,Graphics.Textures,
        EnvironmentEffects,DrawMetres[RenderPreset],int(control));
    if(Fidelity!=3 || Graphics.Geometry!=3 || Graphics.Foliage!=3 || Graphics.Textures!=3 ||
       EnvironmentEffects!=Meadow::AllEffects || CustomGraphics){
        finish(false,TEXT("requires Ultra (-Fidelity=3)"));return;
    }
    auto opening=MakeUnique<Storm>(731,false,8,Forest,false,Storm::ContinentalTerrain);
    world=MoveTemp(*opening);
    world.settle();
    if(!world.regionalYields){finish(false,TEXT("missing orchard"));return;}
    state.Rate=0;
    state.Setup=state.Voices=false;
    world.time=360;
    world.start=600;
    world.end=711;
    world.explored.set();
    // Both rows use the ordinary stand renderer. At this distance from
    // camp, the established trees use Copse, SilverBirch and RiverWillow.
    for(int k=0;k<pairs;k++){
        auto& specimen=world.trees[Storm::orchard[k].stand];
        auto& original=world.trees[20+2*k];
        Point center{(k-2)*180.,k==3?-460.:-360.};
        for(int n=0;n<40;++n){
            Point left{center.x-4.5,center.y},right{center.x+4.5,center.y};
            if(world.dryTreeSite(left) && world.dryTreeSite(right) &&
               fabs(world.relief(left.x,left.y)-world.relief(right.x,right.y))<40){
                original={left,timber(reference[k]).yield,-1,reference[k]};
                if(control) specimen=original;
                specimen.pos=right;
                break;
            }
            if(n==39){finish(false,TEXT("matched sites"));return;}
            center.y-=8;
        }
    }
    world.rebuildIndices();
    createGrove();
    JourneyFrames=TEXT("pair,view,sample,frame_ms,gpu_ms,primitives\n");
}
if(pair==pairs){
    const bool saved=FFileHelper::SaveStringToFile(JourneyFrames,*(folder/TEXT("Orchard.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    finish(saved,TEXT("Ultra orchard pairs"));return;
}
const auto& entry=Storm::orchard[pair];
const auto& specimen=world.trees[entry.stand];
const auto& original=world.trees[20+2*pair];
const FString name=UTF8_TO_TCHAR(plantSpec(entry.fruit).name);
const FString label=FString::Printf(TEXT("%s-%d"),*name,shot);
if(!shot && !tick){
    world.time=360;
    while(!growsIn(plantSpec(entry.fruit).seasonMask,world.time,Storm::yearSeconds))
        world.time+=Storm::yearSeconds/4;
    ++world.stockRevision;
    world.growPlants();
}
// Bracket both authored LOD thresholds using the instanced mesh bounds
// and the local player's view distance scale. Then hold the lens fixed
// and request each authored body level on the comparison specimen alone.
const FVector aim=(Grove->Ground(original.pos)+Grove->Ground(specimen.pos))*.5+FVector(0,0,350);
double distance=shot>=6?4600.:shot?6500.:3400.;
if(shot>=2 && shot<6 && !tick){
    auto* mesh=LoadObject<UStaticMesh>(nullptr,*Orchard::path(entry.fruit,TEXT("")));
    const auto* data=mesh?mesh->GetRenderData():nullptr;
    if(!data || data->LODResources.Num()<3){finish(false,TEXT("missing orchard detail levels"));return;}
    const int lod=shot/2;
    const double threshold=data->ScreenSize[lod].GetValue();
    const double fov=Eye->GetCameraComponent()->FieldOfView;
    const double projection=double(Canvas->SizeX)/Canvas->SizeY/FMath::Tan(FMath::DegreesToRadians(fov*.5));
    const auto* scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.StaticMeshLODDistanceScale"));
    const double factor=controller->LocalPlayerCachedLODDistanceFactor*(scale?scale->GetFloat():1.f);
    if(threshold<=0 || factor<=0){finish(false,TEXT("invalid orchard LOD"));return;}
    distance=projection*mesh->GetBounds().BoxExtent.Size()/(threshold*factor)*(shot%2?1.09:.91);
    UE_LOG(LogTemp,Display,TEXT("Orchard %s lod=%d threshold=%.4f factor=%.4f triangles=%d"),
        *name,lod,threshold,factor,mesh->GetNumTriangles(lod));
}
const bool restoreDetail=shot==views-1 && tick==hold-1;
if(((shot>=6 && !tick) || restoreDetail) && !control){
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
    int found=0;
    for(auto* batch:batches){
        const UStaticMesh* mesh=batch->GetStaticMesh();
        if(!mesh || mesh->GetPathName()!=Orchard::path(entry.fruit,TEXT(""))) continue;
        batch->SetForcedLodModel(restoreDetail?0:shot-5);
        ++found;
    }
    if(found!=1){finish(false,TEXT("fruit body batch"));return;}
}
const FRotator view(-22,0,0);
if(!tick) Eye->SetActorLocationAndRotation(aim-view.Vector()*distance,view);
Grove->Sync(world,UIDelta,aim,0);
const double now=FPlatformTime::Seconds();
if(tick>=30 && tick<90) JourneyFrames.Appendf(TEXT("%d,%d,%d,%.5f,%.5f,%d\n"),
    pair,shot,tick,(now-LastFrame)*1000,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),GNumPrimitivesDrawnRHI[0]);
LastFrame=now;
if(tick==94){
    UE_LOG(LogTemp,Display,TEXT("Orchard pair=%s view=%d distance_m=%.2f"),*name,shot,(aim-Eye->GetActorLocation()).Size()*.01);
    capture(*label);
}
if(tick==hold-1 && !captured(*label)){finish(false,TEXT("missing orchard pair"));return;}
