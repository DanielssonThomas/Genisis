// Included inside InteriorCheck only for the explicit offline rack comparison.
FString output;
auto stopRack=[&](const TCHAR* reason){
    if(reason){UE_LOG(LogTemp,Error,TEXT("Rack219 failed: %s"),reason);}
    UKismetSystemLibrary::QuitGame(this,player,EQuitPreference::Quit,false);
};
if(!FParse::Value(FCommandLine::Get(),TEXT("RackOutput="),output) || FPaths::IsRelative(output)){
    stopRack(TEXT("expected an absolute diagnostic output directory"));
    return;
}
FPaths::NormalizeDirectoryName(output);
const FString runDirectory=FPaths::GetPath(output);
FGuid runId;
const FString validation=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/Validation/Rack219"));
if(!FGuid::ParseExact(FPaths::GetCleanFilename(runDirectory),EGuidFormats::Digits,runId) ||
   !output.Equals(validation/runId.ToString(EGuidFormats::Digits)/TEXT("Observations"),ESearchCase::IgnoreCase) ||
   !IFileManager::Get().DirectoryExists(*runDirectory)){
    stopRack(TEXT("expected a dedicated project validation run"));
    return;
}
if(frame==1){
    owner.Setup=false;
    owner.Rate=0;
    TArray<uint8> payload;
    const auto path=FPaths::ProjectDir()/TEXT("Intermediate/Rack219.camp");
    if(!FFileHelper::LoadFileToArray(payload,*path) || !payload.Num() ||
       !s.restore(std::string(reinterpret_cast<const char*>(payload.GetData()),payload.Num())) ||
       s.size()!=1 || !s.people[0].pack || !s.people[0].furniture[Rack]){
        stopRack(TEXT("expected the portable one-resident full camp"));
        return;
    }
    if(IFileManager::Get().DirectoryExists(*output) || !IFileManager::Get().MakeDirectory(*output,false)){
        stopRack(TEXT("expected a fresh observation directory"));
        return;
    }
    Recreate();
}
auto& resident=s.people[0];
// Look inward from the exposed face. The legacy owner's site rotates seven degrees.
Focus={resident.site.x+.19,resident.site.y-1.54};
ManualCamera=true;
Following=false;
Angle=-173;
Tilt=27;
Zoom=Desired=110;
if(frame==100){
    for(auto kind:{Inventory::Good::Stone,Inventory::Good::Fibre,Inventory::Good::Stick}){
        for(int unit=0;unit<2;++unit){
            if(!resident.canCarry(kind,1) || !s.moveStock(0,kind,false)){
                stopRack(TEXT("withdrawal refused"));
                return;
            }
        }
    }
    if(Grove) Grove->Refresh(0);
}
if(frame==80 || frame==180){
    if(!Grove || !Eye || s.size()!=1 || owner.Rate || owner.Minds.Calls){
        stopRack(TEXT("missing offline paused scene"));
        return;
    }
    const bool full=frame==80;
    const FString stage=full?TEXT("Full"):TEXT("Empty");
    const auto site=Grove->Ground(resident.site);
    const auto boards=site+FRotator(0,7,0).RotateVector(FVector(155,0,56));
    int instances=0;
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
    for(auto* mesh:batches){
        if(!mesh->IsRegistered() || !mesh->IsVisible() || !mesh->GetStaticMesh() ||
           !mesh->Bounds.Origin.Equals(boards,12.)) continue;
        for(int index=0;index<mesh->GetInstanceCount();++index){
            FTransform pose;
            if(mesh->GetInstanceTransform(index,pose,true) && pose.GetLocation().Equals(site,1.)) ++instances;
        }
    }
    FVector2D pixel;
    int width=0,height=0;
    player->GetViewportSize(width,height);
    if(instances!=1 || !player->ProjectWorldLocationToScreen(boards,pixel) ||
       pixel.X<width*.2 || pixel.X>width*.8 || pixel.Y<height*.2 || pixel.Y>height*.8){
        stopRack(TEXT("rack instance missing or outside central view"));
        return;
    }
    auto& stock=resident.rack;
    FString row;
    if(full) row=TEXT("load,resident,population,visible,instances,stone,fibre,sticks,oak,willow,carriedStone,carriedFibre,carriedSticks,carriedOak,carriedWillow,view\n");
    row+=FString::Printf(TEXT("%s,%d,%d,1,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s|%s\n"),
        *stage,resident.id,s.size(),instances,stock.stone,stock.fibre,stock.sticks,
        stock.packWood.count[Oak],stock.packWood.count[Willow],resident.stone,resident.fibre,resident.sticks,
        resident.packWood.count[Oak],resident.packWood.count[Willow],
        *Eye->GetActorLocation().ToString(),*Eye->GetActorRotation().ToString());
    if(!FFileHelper::SaveStringToFile(row,*(output/TEXT("Loads.csv")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),full?0:FILEWRITE_Append)){
        stopRack(TEXT("cannot write observed loads"));
        return;
    }
    FScreenshotRequest::RequestScreenshot(output/(stage+TEXT(".png")),false,false);
}
if(frame>=195 && !FScreenshotRequest::IsScreenshotRequested()) stopRack(nullptr);
return;
