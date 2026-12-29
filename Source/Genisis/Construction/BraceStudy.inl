// Editor-only, offline Lodge comparison. Use the existing Lakeside capture
// camera and the same room transition as Enter, in fixed ordinary daylight.
if(FParse::Param(args,TEXT("BraceStudy"))){
    using namespace Clearing;
    const Point site{5.5,6.8};
    if(f==1){
        FPaths::NormalizeDirectoryName(path);
        FGuid run;
        const auto root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/Validation/Brace218"));
        if(!FGuid::ParseExact(FPaths::GetCleanFilename(FPaths::GetPath(path)),EGuidFormats::Digits,run) ||
           !path.Equals(root/run.ToString(EGuidFormats::Digits)/TEXT("Observations"),ESearchCase::IgnoreCase) ||
           !FParse::Param(args,TEXT("OfflineLock")) || s.size()!=1 || owner.Rate){
            UE_LOG(LogTemp,Error,TEXT("Expected isolated offline Brace study with one paused resident"));
            quit();return;
        }
        s.explored.set();
        s.beasts.clear();
        s.time=360;s.start=900;s.end=1200;
        auto& host=s.people[0];
        host.site=site;
        host.work=180;host.wood=6;host.house=Hut;
        host.project.design=Construction::Lodge;
        host.sticks=2*host.project.plan().patch;
        host.packWood={};
        host.packWood.add(Oak,host.sticks);
        host.task=Think;
    }
    const int elapsed=f-100;
    constexpr int interval=44; // Allow the 0.9 s room transition to settle at 30 fps.
    const int panel=FMath::Max(0,elapsed)/interval;
    // Keep the Lodge receipts and pictures separate from the raised-room measurements.
    constexpr int lodgePanels=16;
    if(panel>lodgePanels){
        const int sample=panel-lodgePanels-1;
        auto& resident=s.people[0];
        auto& stilt=resident.project;
        const FHomeRoom reveal=sample==1 || sample==3?FHomeRoom{0,sample==3}:FHomeRoom{};
        Focus=site;EnteredRoom=reveal;
        if(elapsed%interval==0 && sample==0){
            // Same completed extension as InteriorCheck. Pay an ordinary repair
            // at each doorway so both fittings belong to the simulation.
            resident.site=site;
            resident.work=stilt.extension.work=180;
            resident.wood=stilt.extension.wood=6;
            resident.house=Cabin;
            resident.furniture[Roll]=true;
            stilt.design=Construction::Stilt;
            stilt.extension.side=1;
            resident.sticks=2*stilt.plan().patch;
            resident.packWood={};
            resident.packWood.add(Oak,resident.sticks);
            for(bool bay:{false,true}){
                (bay?stilt.extension.supports:stilt.supports).condition=.55;
                resident.pos=stilt.entry(resident.workSite());
                resident.task=Build;
                const int ticks=stilt.effort();
                for(int tick=0;tick<ticks;++tick) s.advanceBuild(0);
            }
            resident.pos={3.5,9.5};
        }
        if(elapsed%interval==0 && sample==4) s.retireSite(0,false);
        if(elapsed%interval!=interval-5) return;

        const bool retired=sample==4;
        bool valid=s.time==360 && !owner.Minds.Calls && CameraRoom==reveal;
        if(retired) valid &= !stilt.claimed() && !resident.work && !resident.wood;
        else valid &= stilt.design==Construction::Stilt && stilt.braces==1 &&
            stilt.extension.braces==1 && !resident.sticks && stilt.validRepair(resident.work);
        TInlineComponentArray<UInstancedStaticMeshComponent*> raised(Grove);
        int submitted=0;
        for(auto* mesh:raised){
            if(!mesh->IsRegistered() || !mesh->GetStaticMesh()) continue;
            const auto part=mesh->GetStaticMesh()->GetName();
            if(part==TEXT("Boards") || part==TEXT("Brace") || part==TEXT("BraceCut"))
                submitted+=mesh->GetInstanceCount();
        }
        valid &= submitted==(retired?0:4);
        if(!retired) for(bool bay:{false,true}){
            const FHomeRoom room{0,bay};
            const FVector ground=Grove->Ground(room.center(s));
            const FVector pivot=ground+FVector(0,0,46);
            int boards=0,full=0,cut=0;
            double lift=0,top=0;
            for(auto* mesh:raised){
                if(!mesh->IsRegistered() || !mesh->GetStaticMesh()) continue;
                const auto part=mesh->GetStaticMesh()->GetName();
                if(part!=TEXT("Boards") && part!=TEXT("Brace") && part!=TEXT("BraceCut")) continue;
                for(int j=0;j<mesh->GetInstanceCount();++j){
                    FTransform pose;
                    if(!mesh->GetInstanceTransform(j,pose) || !pose.GetLocation().Equals(pivot,.01)) continue;
                    valid &= mesh->IsVisible();
                    if(part==TEXT("Boards")){++boards;continue;}
                    if(part==TEXT("Brace")) ++full;
                    else ++cut;
                    lift=pose.GetLocation().Z-ground.Z;
                    top=mesh->GetStaticMesh()->GetBoundingBox().TransformBy(pose).Max.Z-ground.Z;
                }
            }
            const bool open=room==reveal;
            valid &= boards==1 && full==int(!open) && cut==int(open) &&
                FMath::IsNearlyEqual(top,open?room.deck(resident)+97.:46.+217.806,.01);
            UE_LOG(LogTemp,Display,TEXT("Stilt sample=%d bay=%d boards=%d full=%d cut=%d liftCm=%.3f topCm=%.3f"),
                sample,int(bay),boards,full,cut,lift,top);
        }
        if(!valid){
            UE_LOG(LogTemp,Error,TEXT("Stilt support mismatch sample=%d submitted=%d"),sample,submitted);
            quit();return;
        }
        if(retired){
            UE_LOG(LogTemp,Display,TEXT("Stilt retirement PASS submitted=%d"),submitted);
            UE_LOG(LogTemp,Display,TEXT("Brace study PASS tier=%d panels=%d calls=0"),Fidelity,lodgePanels);
            quit();
        }
        return;
    }
    const int phase=panel/4;
    const bool cutaway=panel%4>=2;
    if(elapsed>=0 && elapsed%(4*interval)==0){
        auto& host=s.people[0];
        if(phase==1) host.project.supports.condition=.2;
        if(phase==2 || phase==3){
            host.pos=host.project.entry(site);
            host.task=Build;
            const int work=host.project.effort();
            for(int tick=0;tick<work;++tick) s.advanceBuild(0);
        }else if(phase==4) s.retireSite(0,false);
        host.pos={3.5,9.5};
    }
    // Sample one exterior before reload and the other plus both cutaways after.
    if((phase==2 || phase==3) && elapsed%(4*interval)==interval){
        const Slots slots{path/TEXT("Checkpoints")};
        const int index=phase-2;
        const auto saved=s.snapshot();
        std::string loaded;
        if(IFileManager::Get().DirectoryExists(*slots.path(index)) ||
           !slots.publish(index,saved) || slots.newest()!=index || !slots.unpack(index,loaded) ||
           loaded!=saved || !s.restore(loaded) || saved!=s.snapshot()){
            UE_LOG(LogTemp,Error,TEXT("Brace reload failed phase=%d"),phase);
            quit();return;
        }
        Recreate(); // Rebuild the scene from the restored world, without cached instances.
        HiddenUI=true;
        UE_LOG(LogTemp,Display,TEXT("Brace reload PASS phase=%d slot=%d crc=%08x"),
            phase,index,FCrc::MemCrc32(loaded.data(),int(loaded.size())));
    }
    Focus=site;Zoom=43;Tilt=28;Angle=panel%2?26:-26;
    EnteredRoom=cutaway?FHomeRoom{0,false}:FHomeRoom{};
    if(elapsed<0 || elapsed%interval!=interval-5) return;
    const auto& host=s.people[0];
    const auto& project=host.project;
    int braces=0,walls=0,roofs=0,damage=0;
    int fullBraces=0,cutBraces=0;
    double braceTop=0;
    bool seated=true;
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
    for(auto* mesh:batches){
        if(!mesh->IsRegistered() || !mesh->GetStaticMesh()) continue;
        const auto part=mesh->GetStaticMesh()->GetName();
        int count=mesh->GetInstanceCount();
        if(part==TEXT("LodgeWall")) walls+=count;
        if(part==TEXT("LodgeRoof")) roofs+=count;
        if(part==TEXT("Damage")) damage+=count;
        if(part==TEXT("Brace")) fullBraces+=count;
        else if(part==TEXT("BraceCut")) cutBraces+=count;
        else continue;
        if(count && !mesh->IsVisible()) seated=false;
        braces+=count;
        for(int j=0;j<count;++j){
            FTransform pose;
            if(!mesh->GetInstanceTransform(j,pose)){
                seated=false;
                continue;
            }
            seated &= pose.GetLocation().Equals(Grove->Ground(site),1.);
            const auto box=mesh->GetStaticMesh()->GetBoundingBox().TransformBy(pose);
            braceTop=FMath::Max(braceTop,box.Max.Z-Grove->Ground(site).Z);
        }
    }
    // A restoration retains both paid fittings in one visual kit. Only
    // retiring the site removes the support from this sequence.
    const int fitted=phase==2?1:phase==3?2:0;
    const bool exterior=phase<4 && !cutaway;
    UE_LOG(LogTemp,Display,TEXT("Brace panel=%d paid=%d shored=%d instances=%d walls=%d roofs=%d damage=%d"),
        panel,project.braces,int(project.shored),braces,walls,roofs,damage);
    if(project.braces!=fitted || project.shored!=(phase==2) || braces!=int(fitted>0) || !seated ||
       walls!=int(exterior) || roofs!=int(exterior && phase!=1) || damage!=int(phase==1 || phase==2) ||
       (phase<4 && host.sticks!=(2-fitted)*project.plan().patch) ||
       (phase==4 && (project.claimed() || host.work || host.wood)) || owner.Minds.Calls){
        UE_LOG(LogTemp,Error,TEXT("Brace state mismatch panel=%d"),panel);
        quit();return;
    }
    // Floor.inl ends the revealed posts 97 cm above the Lodge deck. The
    // exterior upper wraps reach 217.806 cm in the reopened LOD0 asset.
    const double postTop=FHomeRoom{0,false}.deck(host)+97.;
    const bool abovePosts=cutaway && braceTop>postTop+.01;
    UE_LOG(LogTemp,Display,TEXT("Brace fit panel=%d full=%d cut=%d topCm=%.3f postCm=%.3f"),
        panel,fullBraces,cutBraces,braceTop,postTop);
    const double expectedTop=cutaway?postTop:217.806;
    if(s.time!=360 || fullBraces!=int(fitted && !cutaway) || cutBraces!=int(fitted && cutaway) ||
       (fitted && !FMath::IsNearlyEqual(braceTop,expectedTop,.01))){
        UE_LOG(LogTemp,Error,TEXT("Brace fit failed panel=%d abovePosts=%d full=%d cut=%d topCm=%.3f postCm=%.3f"),
            panel,int(abovePosts),fullBraces,cutBraces,braceTop,postTop);
        quit();return;
    }
    if(phase==4){
        UE_LOG(LogTemp,Display,TEXT("Brace retirement PASS"));
        return;
    }
    const TCHAR* states[]={TEXT("Intact"),TEXT("Damaged"),TEXT("Shored"),TEXT("Restored")};
    shot(FString::Printf(TEXT("%s_%s_%s"),states[phase],cutaway?TEXT("Cut"):TEXT("Exterior"),
        panel%2?TEXT("Right"):TEXT("Left")));
    return;
}
