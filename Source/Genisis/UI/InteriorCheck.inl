#include "Components/PointLightComponent.h"

// Observe the submitted instances, including the neighbouring room, independently
// of the HUD's camera state. The control world never reaches the renderer.
void AStormView::InteriorCheck(){
    using namespace Clearing;
    auto& owner=Camp();
    auto& s=owner.Sim;
    auto* player=GetOwningPlayerController();
    const int frame=++CheckFrame;
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("Rack219")) && FParse::Param(FCommandLine::Get(),TEXT("OfflineLock"))){
        #include "RackCheck.inl"
    }
#endif
    if(frame==1){
        owner.Setup=false;
        owner.Rate=0;
        s=Storm(731,false,2);
        s.settle();
        s.turns=s.hold=0;
        s.explored.set();
        auto& host=s.people[0];
        host.site={0,-4};
        host.work=180;
        host.wood=6;
        host.house=Hut;
        host.project.design=Construction::Lodge;
        host.project.extension.side=1;
        host.project.extension.work=180;
        host.project.extension.wood=6;
        host.furniture[Roll]=host.furniture[Hearth]=true;
        host.furniture[Rack]=true;
        host.pos={-4,2};
        s.people[1].pos={-3,2};
        Recreate();
        Focus=host.site;
        Zoom=Desired=26;
        Inspect=true;
        Inspected=Subject::Site;
        ObjectIndex=0;
        ObjectSpot=host.site;
        InteriorControl=MakeShared<Storm>(s);
    }
    if(!Grove || frame<10) return;
    auto expect=[&](bool ok,const TCHAR* reason){
        if(!ok){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Interior frame %d failed %s"),frame,reason);
        }
    };
    const auto tape=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Validation/InteriorReplay.txt"));
    if(frame==60){
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(tape),true);
        owner.Minds.Tape.begin(*tape,s);
        expect(owner.Minds.Tape.out.is_open(),TEXT("recording"));
    }
    if(frame==68){
        auto saved=s.snapshot();
        expect(s.restore(saved) && saved==s.snapshot(),TEXT("reload while inside"));
    }
    auto& p=s.people[0];
    const auto bay=p.project.bay(p.site);
    auto press=[&](int at,FKey key){
        if(frame!=at && frame!=at+1) return;
        auto* viewport=player->GetWorld()->GetGameViewport()->Viewport;
        bool down=frame==at;
        player->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),key,
            down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    press(22,EKeys::Enter);
    press(86,EKeys::Enter);
    auto camera=Eye->GetActorLocation();
    if(frame>20 && frame<429) expect((camera-PreviousPosition).Size()<430,TEXT("camera jumped"));
    PreviousPosition=camera;
    auto survey=[&](bool main,bool extension,const TCHAR* shot){
        int roofs=0,bays=0,interiors=0,draws=0,ticks=0,lights=0;
        TInlineComponentArray<UPointLightComponent*> fills(Grove);
        for(auto* light:fills){
            if(!light->IsRegistered() || !light->ComponentHasTag(TEXT("RoomInterior"))) continue;
            ++lights;
            if(light->IsComponentTickEnabled()) ++ticks;
        }
        TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
        for(auto* mesh:batches){
            if(!mesh->IsRegistered()) continue;
            if(mesh->ComponentHasTag(TEXT("RoomInterior"))){
                ++interiors;
                if(mesh->IsVisible()) draws+=mesh->GetInstanceCount();
                if(mesh->IsComponentTickEnabled()) ++ticks;
            }
            if(!mesh->GetStaticMesh() || mesh->GetStaticMesh()->GetName()!=TEXT("LodgeRoof")) continue;
            for(int j=0;j<mesh->GetInstanceCount();++j){
                FTransform pose;
                if(!mesh->GetInstanceTransform(j,pose)) continue;
                if(pose.GetLocation().Equals(Grove->Ground(p.site),1.)) ++roofs;
                if(pose.GetLocation().Equals(Grove->Ground(bay),1.)) ++bays;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Interior %s roofs=%d bay=%d components=%d instances=%d lights=%d ticks=%d"),
            shot,roofs,bays,interiors,draws,lights,ticks);
        expect(roofs==int(!main) && bays==int(!extension),TEXT("room-specific roof"));
        expect(interiors==int(main || extension) && draws==interiors && lights==interiors && !ticks,TEXT("only the revealed room submits work"));
        if(main || extension) expect((camera-Grove->Ground(extension?bay:p.site)).Size()<1500,TEXT("camera reached room"));
        FScreenshotRequest::RequestScreenshot(FString(shot)+TEXT(".png"),false,false);
    };
    if(frame==16 || frame==116 || frame==248) survey(false,false,
        frame==16?TEXT("InteriorEntry"):frame==116?TEXT("InteriorExit"):TEXT("InteriorReturn"));
    if(frame==34){
        expect((camera-Grove->Ground(p.site)).Size()>1500 && (camera-Grove->Ground(p.site)).Size()<2300,TEXT("between viewpoints"));
        FScreenshotRequest::RequestScreenshot(TEXT("InteriorMid.png"),false,false);
    }
    if(frame==64) survey(true,false,TEXT("InteriorReveal"));
    if(frame==72 || frame==114){
        for(int i=0;i<3;i++){
            owner.Minds.Tape.step(s);
            s.step();
            InteriorControl->step();
        }
    }
    const auto visible=s.snapshot();
    expect(!visible.empty() && visible==InteriorControl->snapshot(),TEXT("visible and hidden offline snapshots"));
    if(frame==118){
        expect(owner.Minds.Tape.finish(s),TEXT("closing tape"));
        std::ifstream input(*tape,std::ios::binary);
        auto replay=MakeUnique<Storm>();
        expect(Replay::play(input,*replay) && replay->snapshot()==visible,TEXT("offline replay"));
    }
    // Animate the scripted fixtures at 1x. Only the paired steps above advance time.
    if(frame==120 || frame==249) owner.Rate=1;
    if(frame==389) owner.Rate=0;
    if(owner.Rate) owner.Seconds=0;
    if(frame==120){
        // Put both awake residents outside the collision circle, in the
        // assigned home's shelter band. Let the previous rest pose finish.
        for(auto* world:{&s,InteriorControl.Get()}) for(int i:{0,1}){
            auto& resident=world->people[i];
            resident.task=Clearing::Think;
            resident.consent=true;
            resident.job={};
            resident.partner=-1;
            world->cooldown[i]=0;
            resident.pos=p.project.local(p.site,2.4,i?.45:-.45);
            expect(resident.pos.distance(p.site)>Storm::houseRadius,TEXT("standing outside the collision circle"));
        }
    }
    // Start a fresh interpolation at 1x, then pause before the camera opens.
    if(frame==160){
        for(auto* world:{&s,InteriorControl.Get()}) ++world->stockRevision;
    }
    if(frame==164){
        owner.Rate=0;
        for(auto* world:{&s,InteriorControl.Get()}){
            world->people[0].guest=1;
            world->people[1].bed=0;
        }
        expect(s.covered(0) && s.covered(1),TEXT("two speakers share the main shelter"));
        expect(!s.talking() && s.canChat(0,1),TEXT("housemates can talk at the entrance"));
        for(auto* world:{&s,InteriorControl.Get()}) world->openExchange(0,{"query-wood",2});
        expect(s.talking(),TEXT("live household exchange"));
        auto visitor=MakeUnique<Storm>(s);
        visitor->people[0].guest=visitor->people[1].bed=-1;
        expect(!FHomeRoom::dialogue(*visitor),TEXT("outside visitor without a bed"));
    }
    if(frame==210 || frame==248)
        expect(!owner.Rate && Grove->StepBlend()>0 && Grove->StepBlend()<1,TEXT("paused mid-step"));
    if(frame==210){
        survey(true,false,TEXT("InteriorDialogue"));
        FHomeRoom main{0};
        for(int i:{0,1}){
            auto feet=Grove->Character(i)-FVector(0,0,85);
            const auto delta=feet-Grove->Ground(p.site);
            expect(FMath::Abs(delta.Z-main.deck(p))<1 && delta.X>50,TEXT("speaker stands on boards beside the bed"));
        }
    }
    if(frame==216) for(auto* world:{&s,InteriorControl.Get()}){
        world->closeChat("Discussion ended");
        world->hold=0;
    }
    if(frame==248) for(int i:{0,1}){
        auto feet=Grove->Character(i)-FVector(0,0,85);
        expect(feet.Equals(Grove->Ground(s.people[i].pos),1.),TEXT("speaker returned to the entrance"));
    }
    if(frame==249){
        Inspect=true;
        Inspected=Subject::Resident;
        Selected=0;
        for(auto* world:{&s,InteriorControl.Get()}){
            world->people[0].task=Clearing::Sleep;
            world->people[0].pos=p.project.entry(p.site);
            world->people[0].guest=-1;
            world->people[0].project.extension.guest=1;
            world->people[1].bed=0;
            world->people[1].task=Clearing::Sleep;
            world->people[1].pos=p.project.entry(bay);
            ++world->stockRevision; // New fixture with both residents asleep.
        }
        expect(s.covered(0) && s.covered(1),TEXT("sleeping residents have beds"));
    }
    press(256,EKeys::F);
    if(frame==294){
        survey(true,false,TEXT("InteriorFollow"));
        FHomeRoom main{0},extra{0,true};
        for(int i:{0,1}){
            auto assigned=i?extra:main;
            auto feet=Grove->Character(i)-FVector(0,0,85);
            const auto delta=feet-Grove->Ground(assigned.center(s));
            UE_LOG(LogTemp,Display,TEXT("Interior bed %d local=(%.1f,%.1f,%.1f)"),i,delta.X,delta.Y,delta.Z);
            expect(FMath::Abs(delta.Y-assigned.bedSide(s,0))<1 && FMath::Abs(delta.Z-assigned.deck(p)-20)<1,
                TEXT("resident placed on assigned bed"));
        }
    }
    if(frame==297) FScreenshotRequest::RequestScreenshot(TEXT("InteriorHost.png"),false,false);
    press(298,EKeys::Escape);
    if(frame==334) survey(false,false,TEXT("InteriorAway"));
    if(frame==340){
        Inspect=true;
        Inspected=Subject::Resident;
        Selected=1;
    }
    press(342,EKeys::F);
    if(frame==384) survey(false,true,TEXT("InteriorGuest"));
    press(388,EKeys::Escape);
    if(frame==424) survey(false,false,TEXT("InteriorClosed"));
    // Exercise room-local collapse with both floors closed, after the
    // camera and tape checks. Both worlds pay exactly the same two bills.
    if(frame==430) for(auto* world:{&s,InteriorControl.Get()}){
        auto& host=world->people[0];
        auto& a=host.project;
        a.extension.supports.condition=.2;
        host.pos=a.entry(bay);
        host.sticks=2*a.plan().patch;
        host.packWood={};
        host.packWood.add(Oak,host.sticks);
        host.task=Clearing::Build;
        expect(world->place(1)<0 && world->place(0)==0,TEXT("bay-only evacuation"));
    }
    auto checkSupport=[&](int roof,int damage,int brace){
        int foundRoof=0,foundDamage=0,foundBrace=0,mainRoof=0,mainMarkers=0;
        TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
        for(auto* mesh:batches){
            if(!mesh->IsRegistered() || !mesh->GetStaticMesh()) continue;
            const auto part=mesh->GetStaticMesh()->GetName();
            if(part!=TEXT("LodgeRoof") && part!=TEXT("Damage") && part!=TEXT("Brace")) continue;
            for(int j=0;j<mesh->GetInstanceCount();++j){
                FTransform pose;
                if(!mesh->GetInstanceTransform(j,pose)) continue;
                if(pose.GetLocation().Equals(Grove->Ground(p.site),1.)){
                    if(part==TEXT("LodgeRoof")) ++mainRoof;
                    else ++mainMarkers;
                }
                if(!pose.GetLocation().Equals(Grove->Ground(bay),1.)) continue;
                if(part==TEXT("LodgeRoof")) ++foundRoof;
                if(part==TEXT("Damage")) ++foundDamage;
                if(part==TEXT("Brace")) ++foundBrace;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Restoration frame %d main roofs=%d markers=%d bay roof=%d damage=%d brace=%d"),
            frame,mainRoof,mainMarkers,foundRoof,foundDamage,foundBrace);
        expect(mainRoof==1 && mainMarkers==0 && foundRoof==roof && foundBrace==brace && foundDamage==damage,
            TEXT("roof, damage and brace confined to the affected room"));
    };
    if(frame==435) checkSupport(0,1,0);
    if(frame==436 || frame==444) for(auto* world:{&s,InteriorControl.Get()}){
        auto& host=world->people[0];
        host.task=Clearing::Build;
        const int work=host.project.effort();
        for(int tick=0;tick<work;++tick) world->advanceBuild(0);
    }
    if(frame==442){
        checkSupport(1,1,1);
        expect(p.project.extension.shored && s.place(1)<0,TEXT("temporary bay cover without a bed"));
    }
    if(frame==450){
        checkSupport(1,0,1);
        expect(!p.project.extension.shored && s.place(1)==0 && !p.sticks,TEXT("restored guest bed after paid labour"));
    }
    if(frame==451) for(auto* world:{&s,InteriorControl.Get()}){
        auto& host=world->people[0];
        world->start=world->time+180;
        host.project.walls.condition=.55;
        host.project.walls.moisture=0;
        host.rack.sticks=1;
        host.rack.packWood.add(Oak,1);
        host.pos=host.site;
        host.sticks=1;
        host.packWood.add(Oak,1);
        host.skills.set(Fire);
        host.skills.set(Bucket);
        host.receiveStock(Inventory::drink(Inventory::WaterSource::Contaminated));
        expect(world->treatWater(0) && host.project.fire.active(),TEXT("paid treatment ignited the rack"));
    }
    if(frame==452){
        int instances=0;
        TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
        for(auto* mesh:batches)
            if(mesh->IsRegistered() && mesh->ComponentHasTag(TEXT("HouseFire")) && mesh->IsVisible())
                instances+=mesh->GetInstanceCount();
        expect(instances==1,TEXT("visible rack fire"));
        UE_LOG(LogTemp,Display,TEXT("Rack fire instances=%d"),instances);
        FScreenshotRequest::RequestScreenshot(TEXT("RackFire.png"),false,false);
    }
    if(frame==456){
        expect(!owner.Minds.Calls && s.time==6,TEXT("offline progression"));
        UE_LOG(LogTemp,Display,TEXT("Interior gate: %s seconds=%d calls=%d snapshot=%08x"),
            DesktopPassed?TEXT("PASS"):TEXT("FAIL"),s.time,owner.Minds.Calls,FCrc::MemCrc32(visible.data(),int32(visible.size())));
        UKismetSystemLibrary::QuitGame(this,player,EQuitPreference::Quit,false);
    }
}
