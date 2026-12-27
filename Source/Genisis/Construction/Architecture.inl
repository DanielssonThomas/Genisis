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
    for(auto name:{TEXT("Bush"),TEXT("Bracken"),TEXT("Flowers"),TEXT("Fern"),TEXT("Cream"),
        TEXT("Pink"),TEXT("Gold"),TEXT("Blade"),TEXT("Cluster"),TEXT("Grass"),TEXT("Shore"),TEXT("Reeds")}){
        auto* mesh=Batches.FindRef(name);
        if(!mesh) continue;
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

// Shared batches, updated only at visible state changes. Instance slots belong
// to the same selection target as the lot, even when the owner leaves.
void AGrove::Architecture(const Storm& s,V focus){
    bool cutaway[30]{};
    if(Tracking) for(auto& guest:s.people){
        if(guest.task!=Sleep) continue;
        int home=s.place(guest.id-1);
        if(home<0) continue;
        auto& host=s.people[home];
        if(guest.pos.distance(host.project.entry(host.site))<.32 && (Ground(host.site)-focus).Size2D()<300)
            cutaway[home]=true;
    }
    using namespace Clearing::Construction;
    bool changed=false;
    for(int i=0;i<s.size();++i){
        auto& p=s.people[i];
        auto& a=p.project;
        int key=a.claimed()?1+int(stage(p.work))+16*(a.design+4*a.orientation)+256*p.wood+
            2048*s.materials(i).loose+16384*((a.condition<.72)+2*(!a.safe())+4*a.repaired+8*a.reinforced+16*(a.fitted>0)):0;
        if(cutaway[i]) key+=1048576;
        if(LotState[i]!=key || LotOrigin[i].distance(p.site)>.01) changed=true;
        LotState[i]=key;
        LotOrigin[i]=p.site;
    }
    if(!changed) return;
    // Clear only decorative shrubs on prepared lots. No harvest or supply IDs change.
    for(auto& shrub:Trees) if(shrub.Shrub){
        auto pos=shrub.Pose.GetLocation();
        bool remove=false;
        for(auto& owner:s.people) if(owner.project.claimed() && stage(owner.work)>=Drain &&
            owner.site.distance({pos.Y*.01,-pos.X*.01})<2.6){remove=true;break;}
        if(remove==shrub.Cleared) continue;
        shrub.Cleared=remove;
        if(shrub.Hidden){--Concealed;shrub.Hidden=false;}
        auto pose=shrub.Pose;
        if(remove) pose.AddToTranslation(V(0,0,-3000));
        shrub.Mesh->UpdateInstanceTransform(shrub.Index,pose,false,true);
    }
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
        V base=Ground(p.site);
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
        auto k=stage(p.work);
        FString family(UTF8_TO_TCHAR(a.plan().module));
        bool raised=a.design==Stilt;
        V floor=base+V(0,0,raised?46:0);
        if(k<Frame) add(TEXT("Survey"),base);
        if(k>=Drain) add(TEXT("Bed"),base);
        if(k>=Deck) add(raised?TEXT("Piles"):TEXT("Sill"),base);
        if(k>=Frame) add(TEXT("Boards"),floor);
        if(k>=Deck && a.reinforced && !raised) for(int x:{-1,1}) for(int y:{-1,1})
            add(TEXT("Rock"),base+FRotator(0,yaw,0).RotateVector(V(98*x,128*y,4)));
        if(k>=Walls) add(family+TEXT("Frame"),floor);
        if(k>=Roof) add(family+TEXT("Wall"),floor);
        if(k>=Inspect && !cutaway[i] && a.safe()) add(family+TEXT("Roof"),floor);
        if(a.condition<.72) add(TEXT("Damage"),floor);
        if(a.repaired) add(TEXT("Brace"),floor);
        V pile=Ground(a.pile(p.site));
        for(int j=0;j<s.materials(i).loose;++j)
            add(TEXT("Stock"),pile+FRotator(0,yaw,0).RotateVector(V(26*(j%3-1),0,12+24*(j/3))));
        if(k<Deck) for(int j=0;j<a.stone;++j) add(TEXT("Rock"),pile+FRotator(0,yaw,0).RotateVector(V(-60,0,11+21*j)));
        if(k<Frame) for(int j=0;j<a.fitted;++j) add(TEXT("Plank"),pile+FRotator(0,yaw,0).RotateVector(V(60,0,7+12*j)));
    }
}
