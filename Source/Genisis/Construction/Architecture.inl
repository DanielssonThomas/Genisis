// The capture checks actual mesh slots, independently of construction bookkeeping.
void AGrove::SurveyLot(Point site,int sample) const {
    V center=Ground(site);
    int plants=0,supplies=0;
    uint32 signature=0;
    for(auto& source:Targets.sources) for(auto& piece:source){
        FTransform pose;
        if(!piece.batch->GetInstanceTransform(piece.slot,pose)){
            UE_LOG(LogTemp,Error,TEXT("Missing supply slot"));
            continue;
        }
        ++supplies;
        signature=HashCombine(signature,GetTypeHash(pose.GetLocation()));
    }
    TSet<UInstancedStaticMeshComponent*> batches;
    for(const auto& colony:Colonies) batches.Add(colony.Plants);
    for(auto name:{TEXT("Bush"),TEXT("Bracken"),TEXT("Flowers"),TEXT("Fern"),TEXT("Cream"),
        TEXT("Pink"),TEXT("Gold"),TEXT("Blade"),TEXT("Cluster"),TEXT("Grass"),TEXT("Shore"),TEXT("Reeds")}){
        if(auto* batch=Batches.FindRef(name)) batches.Add(batch);
    }
    for(auto* mesh:batches){
        for(int i=0;i<mesh->GetInstanceCount();i++){
            FTransform pose;
            if(!mesh->GetInstanceTransform(i,pose)) continue;
            auto d=pose.GetLocation()-center;
            if(d.SizeSquared2D()>=260.*260 || FMath::Abs(d.Z)>300.) continue;
            bool resource=false;
            for(auto& source:Targets.sources) for(auto& piece:source)
                if(piece.batch==mesh && piece.slot==i) resource=true;
            if(!resource) ++plants;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Lot survey %d plants=%d supplies=%d positions=%08X"),sample,plants,supplies,signature);
}

// Only static, non-interactive scatter enters this index. Supplies can share a
// mesh with decoration. Never clear a component or infer its role by name.
static FIntPoint ScatterCell(Point p){
    return {int(FMath::FloorToInt(p.x/6.)),int(FMath::FloorToInt(p.y/6.))};
}

void AGrove::IndexScatter(UInstancedStaticMeshComponent* mesh,int slot,const FTransform& pose,int shrub){
    const V v=pose.GetLocation();
    ScatterCells.FindOrAdd(ScatterCell({v.Y*.01,-v.X*.01})).Add({mesh,slot,shrub,float(v.Z)});
}

void AGrove::ClearLots(const Storm& s,const TSet<FIntPoint>& cells){
    TSet<UInstancedStaticMeshComponent*> changed;
    for(auto cell:cells){
        auto* slots=ScatterCells.Find(cell);
        if(!slots) continue;
        for(auto& item:*slots){
            FTransform pose;
            if(!item.Mesh->GetInstanceTransform(item.Slot,pose)) continue;
            auto v=pose.GetLocation();
            bool remove=false;
            for(int i=0;i<s.size();++i){
                Point at{v.Y*.01,-v.X*.01};
                const auto& project=s.people[i].project;
                auto covers=[&](Point site,bool bay){
                    if(!(bay?project.extension.spacious:project.spacious)) return site.distance(at)<2.6;
                    Clearing::Construction::Footprint lot{site,project,bay};
                    return lot.contains(at,.25) || lot.onLanding(at,.1);
                };
                if((Prepared[i] && covers(LotOrigin[i],false)) ||
                   (BayPrepared[i] && covers(BayOrigin[i],true))){remove=true;break;}
            }
            if(remove==item.Cleared) continue;
            item.Cleared=remove;
            if(item.Shrub!=INDEX_NONE){
                auto& shrub=Trees[item.Shrub];
                shrub.Cleared=remove;
                if(shrub.Hidden){--Concealed;shrub.Hidden=false;}
            }
            v.Z=item.Height-(remove?3000.:0.);
            pose.SetLocation(v);
            item.Mesh->UpdateInstanceTransform(item.Slot,pose,false,false);
            changed.Add(item.Mesh);
        }
    }
    for(auto* mesh:changed) mesh->MarkRenderStateDirty();
}

// Shared batches, updated only at visible state changes. Instance slots belong
// to the same selection target as the lot, even when the owner leaves.
void AGrove::Architecture(const Storm& s){
    using namespace Clearing::Construction;
    // Each room owns four bits. Keep the two damage thresholds separate
    // from installed fittings and temporary props, even at the same condition.
    auto roomState=[](const RoomStructure& room){
        double condition=room.weakest();
        int damage=int(condition<Project::braceAt)+int(condition<Project::evacuation);
        return damage+4*(room.braces>0)+8*room.shored;
    };
    bool changed=OpenRoom!=PreviousRoom;
    TSet<FIntPoint> affected;
    auto touch=[&](Point site){
        auto center=ScatterCell(site);
        for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++) affected.Add(center+FIntPoint(x,y));
    };
    for(int i=0;i<s.size();++i){
        auto& p=s.people[i];
        auto& a=p.project;
        int key=a.claimed()?1+int(stage(p.work))+16*(a.design+4*a.orientation)+256*p.wood+
            2048*s.materials(i).loose+16384*(roomState(a)+64*a.masonry+16*a.reinforced+32*(a.fitted>0)):0;
        auto& bay=a.extension;
        const int item=p.furniture[PivotDoor]?PivotDoor:p.furniture[WovenFlap]?WovenFlap:-1;
        const bool platform=item==PivotDoor && s.doorPlatform(i);
        if(item!=Entrances[i].Item || platform!=Entrances[i].Platform){
            Entrances[i]={};
            Entrances[i].Item=item;
            Entrances[i].Platform=platform;
            changed=true;
        }
        bool cleared=bay.side && stage(bay.work)>=Drain;
        Point origin=a.bay(p.site);
        if(BayPrepared[i]!=cleared || BayOrigin[i].distance(origin)>.01){
            if(BayPrepared[i]) touch(BayOrigin[i]);
            if(cleared) touch(origin);
            BayPrepared[i]=cleared;
            BayOrigin[i]=origin;
            changed=true;
        }
        if(bay.side) key+=2097152*(1+int(stage(bay.work))+16*(bay.side>0)+32*roomState(bay));
        // The two high bits distinguish independently versioned main and bay
        // geometry. A restored lot can change kits without moving its centre.
        const uint32 flags=(uint32(a.spacious)<<30)|(uint32(bay.spacious)<<31);
        key=int(uint32(key)|flags);
        // Design and orientation (bits 4..7) also change the area cleared
        // for stairs, even if an occupied Lodge is raised in place.
        const bool changedKit=((uint32(key)^uint32(LotState[i]))&0xc00000f0u)!=0;
        if(changedKit && cleared) touch(origin);
        bool moved=LotOrigin[i].distance(p.site)>.01;
        bool prepared=a.claimed() && stage(p.work)>=Drain;
        if(moved || changedKit || prepared!=Prepared[i]){
            if(Prepared[i]) touch(LotOrigin[i]);
            if(prepared) touch(p.site);
            Prepared[i]=prepared;
        }
        if(LotState[i]!=key || moved) changed=true;
        LotState[i]=key;
        LotOrigin[i]=p.site;
    }
    if(!changed){AnimateEntrances(s,false);return;}
    if(!affected.IsEmpty()) ClearLots(s,affected);
    for(auto& batch:Parts) batch.Value->ClearInstances();
    // Isolate submission and shading in the frozen, offline camera study.
    if(FParse::Param(FCommandLine::Get(),TEXT("ConstructionBench")) &&
       FParse::Param(FCommandLine::Get(),TEXT("ConstructionFreeze")) &&
       FParse::Param(FCommandLine::Get(),TEXT("ConstructionBare"))){
        for(auto& pieces:Modules) pieces.Reset();
        return;
    }
    for(int i=0;i<s.size();++i){
        Modules[i].Reset();
        auto& p=s.people[i];
        auto& a=p.project;
        if(!a.claimed()) continue;
        double yaw=90.*a.orientation;
        auto add=[&](FString name,V position){
            FName id(*name);
            auto* mesh=Parts.FindRef(id);
            if(!mesh){
                auto path=FString::Printf(TEXT("/Game/Art/Architecture/%s.%s"),*name,*name);
                auto* asset=LoadObject<UStaticMesh>(nullptr,*path);
                if(!asset){UE_LOG(LogTemp,Error,TEXT("Missing module %s"),*name);return;}
                mesh=NewObject<UInstancedStaticMeshComponent>(this);
                mesh->SetupAttachment(GetRootComponent());
                mesh->SetStaticMesh(asset);
                mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                mesh->RegisterComponent();
                Parts.Add(id,mesh);
                UE_LOG(LogTemp,Display,TEXT("Construction module loaded %s"),*name);
            }
            int slot=mesh->AddInstance(At(position,yaw));
            Modules[i].Add({mesh,slot});
        };
        auto assemble=[&](Point site,int work,const RoomStructure& room,bool extension){
            int damage=roomState(room)&3;
            V base=Ground(site);
            auto k=stage(work);
            const bool spacious=extension?a.extension.spacious:a.spacious;
            const Clearing::Interiors::Layout layout{extension};
            const FString prefix=spacious?(extension?TEXT("RoomBay"):TEXT("Room")):TEXT("");
            FString family=prefix+UTF8_TO_TCHAR(a.plan().module);
            bool raised=a.design==Stilt;
            V floor=base+V(0,0,raised?layout.raised:0);
            if(k<Frame) add(prefix+TEXT("Survey"),base);
            if(k>=Drain) add(prefix+TEXT("Bed"),base);
            if(k>=Deck) add(prefix+(raised?TEXT("Piles"):TEXT("Sill")),base);
            if(k>=Frame) add(prefix+TEXT("Boards"),floor);
            const int postX=spacious?layout.postX():98;
            const int postY=spacious?layout.postY():128;
            if(k>=Deck && a.reinforced && !raised) for(int x:{-1,1}) for(int y:{-1,1})
                add(TEXT("Rock"),base+FRotator(0,yaw,0).RotateVector(V(postX*x,postY*y,4)));
            const bool revealed=OpenRoom==FHomeRoom{i,extension};
            if(k>=Walls && !revealed) add(family+TEXT("Frame"),floor);
            if(k>=Roof && !revealed) add(family+TEXT("Wall"),floor);
            if(k>=Inspect && !revealed && damage<2) add(family+TEXT("Roof"),floor);
            if(damage) add(prefix+TEXT("Damage"),floor);
            if(!extension && a.masonry) for(int side:{-1,1}) for(int j:{-1,0,1}){
                // Support the side sills instead of blocking the threshold.
                auto rock=spacious?V(j*(postX-52),side*postY,4):V(116*side,84*j,10);
                add(TEXT("Rock"),floor+FRotator(0,yaw,0).RotateVector(rock));
            }
            if(room.braces) add(prefix+(revealed?TEXT("BraceCut"):TEXT("Brace")),floor);
        };
        assemble(p.site,p.work,a,false);
        if(a.extension.side) assemble(a.bay(p.site),a.extension.work,a.extension,true);
        auto k=stage(p.work);
        V pile=Ground(a.pile(p.site));
        for(int j=0;j<s.materials(i).loose;++j)
            add(TEXT("Stock"),pile+FRotator(0,yaw,0).RotateVector(V(26*(j%3-1),0,12+24*(j/3))));
        if(k<Deck) for(int j=0;j<a.stone;++j) add(TEXT("Rock"),pile+FRotator(0,yaw,0).RotateVector(V(-60,0,11+21*j)));
        if(k<Frame) for(int j=0;j<a.fitted;++j) add(TEXT("Plank"),pile+FRotator(0,yaw,0).RotateVector(V(60,0,7+12*j)));
        auto& entrance=Entrances[i];
        entrance.First=Modules[i].Num();
        if(entrance.Item==PivotDoor){
            for(auto name:{TEXT("EntryPivot"),TEXT("EntryLeaf"),TEXT("EntryLatch")}) add(name,pile);
            add(entrance.Platform?TEXT("EntryLanding"):TEXT("EntryLine"),pile);
        }else if(entrance.Item==WovenFlap){
            for(auto name:{TEXT("EntryWeave"),TEXT("EntryRoll"),TEXT("EntryPull")}) add(name,pile);
        }
    }
    AnimateEntrances(s,true);
}
