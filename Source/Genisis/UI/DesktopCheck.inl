#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"

// A paused disposable clearing keeps screen targets stable between input frames.
void AStormView::InspectionCheck(){
    using namespace Clearing;
    // Advance the HUD on the same fixed clock as DesktopCheck at uncapped frame rates.
    UIDelta=1.f/60;
    auto& owner=Camp();
    auto& s=owner.Sim;
    auto* pc=GetOwningPlayerController();
    ++CheckFrame;
    if(CheckFrame==1){
        owner.Setup=false;
        owner.Rate=0;
        s=Storm(731,false,2);
        s.people[1].pos={-9,6};
        s.fireside=true;
        s.explored.set();
        s.beasts={{Point{3,0},Storm::Boar}};
        auto& p=s.people[0];
        p.pos={-3,0};
        p.site={0,-4};
        p.work=180;
        p.wood=6;
        p.load=2;
        s.drop(p);
        p.pos={-3,3};
        p.gatherFood(s.time);
        s.resources[1]={0,4};
        Recreate();
        Zoom=Desired=26;
    }
    auto expect=[&](bool ok,const TCHAR* label){
        if(!ok){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Inspection frame %d failed %s"),CheckFrame,label);
        }
    };
    if(CheckFrame==30) s.beasts[0].pos={4,0};
    auto clickAt=[&](int frame){
        if(CheckFrame!=frame+2 && CheckFrame!=frame+3) return;
        auto* viewport=pc->GetWorld()->GetGameViewport()->Viewport;
        bool down=CheckFrame==frame+2;
        pc->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),
            EKeys::LeftMouseButton,down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto pick=[&](int frame,FVector target,Subject expected){
        if(CheckFrame==frame){
            FVector2D pixel;
            bool projected=pc->ProjectWorldLocationToScreen(target,pixel);
            expect(projected,TEXT("projection"));
            if(projected) pc->SetMouseLocation(int(pixel.X),int(pixel.Y));
        }
        clickAt(frame);
        if(CheckFrame==frame+6) expect(Inspect && Inspected==expected && InspectorHeight>90,TEXT("selection and panel"));
    };
    // WorldOverview stays paused after Recreate, so history checks must run without Grove.
    if(CheckFrame>=443){
        if(CheckFrame==443){
            Inspect=false;
            WorldOpen=true;
            WorldTab=3;
            bool rejected=currencyRefusal(s);
            expect(rejected,TEXT("offline currency refusal and continued barter"));
            Recreate();
        }
        if(CheckFrame==451){
            expect(WorldOpen && WorldTab==3 && !s.currency.adopted() && !owner.Minds.Calls,TEXT("declined charter"));
            FScreenshotRequest::RequestScreenshot(TEXT("CurrencyRejected.png"),false,false);
        }
        if(CheckFrame==457){
            bool adopted=currencyAgreement(s);
            Storm restored;
            expect(adopted && restored.restore(s.snapshot()) && restored.snapshot()==s.snapshot(),TEXT("currency reload"));
            if(restored.currency.adopted()){
                s=std::move(restored);
                Recreate();
            }
        }
        if(CheckFrame==465){
            expect(WorldOpen && WorldTab==3 && s.currency.adopted() && !owner.Minds.Calls,TEXT("adopted charter"));
            FScreenshotRequest::RequestScreenshot(TEXT("CurrencyAdopted.png"),false,false);
        }
        if(CheckFrame==471){
            expect(paymentMarket(s),TEXT("issuer and merchants meet"));
            Recreate();
        }
        auto press=[&](int frame,FVector2D target){
            if(CheckFrame==frame) pc->SetMouseLocation(FMath::RoundToInt(target.X),FMath::RoundToInt(target.Y));
            clickAt(frame);
        };
        press(474,MarketToggle);
        if(CheckFrame==480){
            expect(MarketOpen,TEXT("open payments"));
            expect(MarketBuyer==s.currency.issuer-1,TEXT("issuer selected as holder"));
        }
        // A complete lap in each direction crosses both the holder and slot zero.
        const int alternatives=s.size()-1;
        if(CheckFrame==481) MarketOrigin=MarketSeller;
        for(int k=0;k<2*alternatives;++k){
            const int tick=481+k*7;
            bool backward=k<alternatives;
            press(tick,backward?MarketPrevious:MarketNext);
            if(CheckFrame==tick+6){
                int steps=(k+1)%alternatives;
                if(backward) steps=-steps;
                int expected=MarketOrigin;
                for(int n=0;n<FMath::Abs(steps);++n){
                    expected=(expected+s.size()+(backward?-1:1))%s.size();
                    if(expected==MarketBuyer) expected=(expected+s.size()+(backward?-1:1))%s.size();
                }
                expect(MarketSeller==expected && MarketSeller!=MarketBuyer,TEXT("wrap seller without selecting holder"));
            }
        }
        const int depositFrame=481+14*alternatives;
        press(depositFrame,MarketDeposit);
        if(CheckFrame==depositFrame+6) expect(s.currency.reserve==1 && s.currency.issued==1,TEXT("one bronze deposited"));
        press(depositFrame+9,MarketSale);
        if(CheckFrame==depositFrame+16){
            Storm restored;
            expect(s.currency.sales==1 && s.balance(MarketSeller)==1 && !s.balance(MarketBuyer) &&
                !owner.Minds.Calls && restored.restore(s.snapshot()) && restored.snapshot()==s.snapshot(),
                TEXT("seller paid once after reload"));
            if(restored.currency.sales==1){
                s=std::move(restored);
                Recreate();
            }
        }
        if(CheckFrame==depositFrame+23){
            FScreenshotRequest::RequestScreenshot(TEXT("CurrencyPaid.png"),false,false);
        }
        if(CheckFrame==depositFrame+30){
            UE_LOG(LogTemp,Display,TEXT("Inspection gate: %s"),DesktopPassed?TEXT("PASS"):TEXT("FAIL"));
            UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);
        }
        return;
    }
    if(CheckFrame>=392){
        if(CheckFrame==392){
            WorldOpen=false;
            bool ready=Households::siblingOpening(s);
            expect(ready,TEXT("two siblings after offline reload"));
            if(ready){
                Recreate();
                Inspect=true;
                Inspected=Subject::Resident;
                Selected=4;
                Page=1;
                DetailOffset=0;
            }
        }
        if(CheckFrame==402 || CheckFrame==414 || CheckFrame==426){
            int slot=CheckFrame==402?4:CheckFrame==414?5:0;
            expect(Inspect && Selected==slot && Page==1 && !owner.Minds.Calls,TEXT("offline family Body after reload"));
            FScreenshotRequest::RequestScreenshot(slot==4?TEXT("OlderSibling.png"):slot==5?TEXT("YoungerSibling.png"):TEXT("RenamedParent.png"),false,false);
        }
        if(CheckFrame==404 && s.size()==6) Selected=5;
        if(CheckFrame==416) Selected=0;
        return;
    }
    if(CheckFrame>=361){
        if(CheckFrame==361){
            Inspect=false;
            s=Storm(97,false,8);
            s.settle();
            Recreate();
            WorldOpen=true;
            WorldTab=2;
        }
        if(CheckFrame==369){
            expect(WorldOpen && WorldTab==2 && !s.time && s.history.bronzeAt<0,TEXT("opening Stone Age"));
            FScreenshotRequest::RequestScreenshot(TEXT("StoneHistory.png"),false,false);
        }
        if(CheckFrame==376){
            Storm trial;
            bool passed=historyLoss(trial) && historyRecovery(trial);
            expect(passed,TEXT("controlled supplies with offline Bronze work"));
            if(passed){
                s=std::move(trial);
                Recreate();
            }
        }
        if(CheckFrame==385){
            expect(WorldOpen && WorldTab==2 && s.history.bronzeSeconds(s.time)>0 &&
                !s.history.suspended(Storm::History::Supplies) && !owner.Minds.Calls,TEXT("Bronze recovery"));
            FScreenshotRequest::RequestScreenshot(TEXT("BronzeHistory.png"),false,false);
        }
        return;
    }
    if(!Grove || CheckFrame<15) return;
    pick(20,Grove->Animal(0)+FVector(0,0,30),Subject::Wildlife);
    if(CheckFrame==36) expect(ObjectSpot.x==4,TEXT("moving wildlife"));
    pick(40,Grove->Ground(s.resources[1])+FVector(0,0,35),Subject::Supply);
    pick(58,Grove->Ground(s.people[0].site)+FVector(0,0,80),Subject::Site);
    if(CheckFrame==65){
        auto& p=s.people[0];
        p.house=Hut;
        p.project.design=Construction::Lodge;
        p.project.extension.side=1;
        p.project.extension.work=180;
        p.project.extension.wood=6;
        p.furniture[Privy]=true;
        p.fibre=2;
        // Exercise all three-digit readouts in the paused, disposable inspector.
        p.project.moisture=p.project.mold=p.project.rot=1;
        p.project.extension.moisture=p.project.extension.mold=p.project.extension.rot=1;
    }
    if(CheckFrame==73){
        expect(Inspect && Inspected==Subject::Site && InspectorSlide==1,TEXT("completed home and bay"));
        expect(s.privyService(0,0)==Storm::PrivyService::Ready,TEXT("supplied privy"));
        FScreenshotRequest::RequestScreenshot(TEXT("RoomInspection.png"),false,false);
    }
    pick(76,Grove->Ground(s.trees.back().pos)+FVector(0,0,20),Subject::Timber);
    if(CheckFrame==84) expect(ObjectIndex==int(s.trees.size())-1,TEXT("dropped stock"));
    pick(94,Grove->Character(0),Subject::Resident);
    if(CheckFrame==101) Page=2;
    if(CheckFrame==103 || CheckFrame==105 || CheckFrame==109 || CheckFrame==113)
        expect(Inspect && Inspected==Subject::Resident && Selected==0 && Page==2,TEXT("donor Pack open"));
    if(CheckFrame==102){
        s.people[0].skills.set(Bucket);
        s.people[0].water=2;
        expect(s.offerStock(1,{2},Storm::Good::Water,1),TEXT("offer one drink"));
    }
    if(CheckFrame==104){
        expect(s.revokeStock(1),TEXT("return drink"));
        s.people[0].sticks=1;
        s.people[0].packWood.add(Oak,1);
        expect(s.offerStock(1,{2},Storm::Good::Stick,1),TEXT("offer oak stick"));
    }
    if(CheckFrame==106){
        expect(s.revokeStock(1),TEXT("return stick"));
        expect(s.offerStock(1,{2},Storm::Good::Food,1) && s.reserveStock(2,1),TEXT("reserve last serving"));
    }
    if(CheckFrame==109) FScreenshotRequest::RequestScreenshot(TEXT("PackOffer.png"),false,false);
    if(CheckFrame==112){
        expect(s.revokeStock(1),TEXT("release last serving"));
        expect(Inspect && Page==2 && s.people[Selected].provisions==1 && !owner.Minds.Calls,TEXT("offline pack"));
    }
    auto control=[&](int frame,float left,float top){
        if(CheckFrame==frame){
            CampUI::Sheet ui(*this,Canvas);
            float panelX=ui.w-326+316*(1-CampUI::ease(InspectorSlide));
            expect(InspectorSlide==1,TEXT("inspector settled"));
            pc->SetMouseLocation(int((panelX+left)*ui.scale),int(top*ui.scale));
        }
        clickAt(frame);
    };
    control(114,118,137);
    if(CheckFrame==121) expect(Page==1,TEXT("body tab"));
    control(124,154,196);
    if(CheckFrame==130) expect(s.people[0].outfit==Outfit::Winter,TEXT("winter clothing"));
    control(137,251,196);
    if(CheckFrame==143) expect(s.people[0].outfit==Outfit::Unclothed,TEXT("no clothing"));
    control(150,57,196);
    if(CheckFrame==158){
        expect(s.people[0].outfit==Outfit::Summer && !owner.Minds.Calls,TEXT("summer clothing"));
        Inspect=false;
        auto& p=s.people[0];
        Focus=p.project.local(p.site,0,Construction::Extension::offset/2);
        Zoom=Desired=27;
        Tilt=46;
        Angle=-24;
    }
    if(CheckFrame==175 || CheckFrame==183 || CheckFrame==191){
        auto& p=s.people[0];
        auto& bay=p.project.extension;
        const FVector mainFloor=Grove->Ground(p.site);
        const FVector bayFloor=Grove->Ground(p.project.bay(p.site));
        TInlineComponentArray<UInstancedStaticMeshComponent*> batches(Grove);
        auto present=[&](const TCHAR* module,FVector floor){
            for(auto* batch:batches){
                if(!batch->GetStaticMesh() || batch->GetStaticMesh()->GetName()!=module) continue;
                for(int slot=0;slot<batch->GetInstanceCount();++slot){
                    FTransform pose;
                    if(batch->GetInstanceTransform(slot,pose) && pose.GetLocation().Equals(floor,1.)) return true;
                }
            }
            return false;
        };
        bool damaged=CheckFrame==183;
        expect(present(TEXT("LodgeRoof"),mainFloor) && !present(TEXT("Damage"),mainFloor),TEXT("intact main room"));
        expect(present(TEXT("LodgeRoof"),bayFloor)==!damaged && present(TEXT("Damage"),bayFloor)==damaged,
            TEXT("bay roof and damage after bay-only change"));
        if(CheckFrame==175){
            FScreenshotRequest::RequestScreenshot(TEXT("BothRoofs.png"),false,false);
            bay.roof.condition=.20;
        }
        if(CheckFrame==183){
            FScreenshotRequest::RequestScreenshot(TEXT("BayDamage.png"),false,false);
            bay.roof.condition=1;
        }
    }
    if(CheckFrame==192){
        expect(Households::careOpening(s),TEXT("naming household"));
        if(auto* home=s.household(0)){
            NameOffer proposed{"Alder","Alder"};
            expect(s.proposeName(home->id,1,proposed) && s.proposeName(home->id,3,proposed),TEXT("two surname votes"));
        } else expect(false,TEXT("missing naming household"));
        Recreate();
        Inspect=true;
        Inspected=Subject::Resident;
        Selected=0;
        Page=3;
        DetailOffset=0;
    }
    if(CheckFrame==211){
        expect(Inspect && Page==3 && !s.previousName(1).empty(),TEXT("household name history"));
        FScreenshotRequest::RequestScreenshot(TEXT("HouseholdNames.png"),false,false);
    }
    if(CheckFrame==217){
        s=Storm(731,false,2);
        s.settle();
        s.turns=0;
        s.time=360;
        int child=s.admitDependent(0,1);
        expect(child==2,TEXT("controlled cohort admission"));
        if(child>=0){
            s.time+=6*s.yearSeconds+37;
            s.people[child].hunger=s.people[child].thirst=.5;
            Recreate();
            Inspect=true;
            Inspected=Subject::Resident;
            Selected=child;
            Page=1;
            DetailOffset=0;
        }
    }
    if(CheckFrame==237){
        expect(Inspect && Inspected==Subject::Resident && Selected==2 && Page==1 && !owner.Minds.Calls,
            TEXT("offline child Body inspector"));
        FScreenshotRequest::RequestScreenshot(TEXT("CohortBody.png"),false,false);
    }
    if(CheckFrame==239){
        expect(Households::familyOpening(s) && s.tryFamily(0,2,true,true,0,0),TEXT("controlled family opening"));
        s.time+=2*Storm::gestationStageSeconds;
        s.people[0].project.condition=.1;
        for(int j:{1,2,3}) s.people[j].consent=false;
        s.reviewFamilies();
        Recreate();
        Inspect=true;
        Inspected=Subject::Resident;
        Selected=0;
        Page=1;
        DetailOffset=0;
    }
    if(CheckFrame==257){
        expect(Inspect && Selected==0 && Page==1 && !owner.Minds.Calls,TEXT("offline family Body inspector"));
        FScreenshotRequest::RequestScreenshot(TEXT("GestationBody.png"),false,false);
    }
    if(CheckFrame==263){
        expect(Households::careOpening(s),TEXT("household before bereavement"));
        s.controlled.fill(true);
        s.people[2].consent=false;
        s.people[0].thirst=1.2;
        for(int tick=0;tick<37;++tick) s.step();
        Recreate();
        Inspect=true;
        Inspected=Subject::Resident;
        Selected=2;
        Page=1;
        DetailOffset=0;
    }
    if(CheckFrame==280){
        expect(Inspect && Selected==2 && Page==1 && !owner.Minds.Calls && s.grieving(2) && !s.member(0),
            TEXT("offline bereaved partner Body inspector"));
        FScreenshotRequest::RequestScreenshot(TEXT("GriefBody.png"),false,false);
    }
    if(CheckFrame==283){
        s=professionClearing();
        for(int tick=0;tick<6;++tick) s.step();
        Recreate();
        Inspect=true;
        Inspected=Subject::Resident;
        Selected=1;
        Page=2;
        DetailOffset=0;
    }
    if(CheckFrame==302){
        expect(Inspect && Selected==1 && Page==2 && !owner.Minds.Calls &&
            s.people[1].job.type==Storm::MakeAxe && s.people[0].offer.goods.units==1,
            TEXT("offline toolmaker Pack inspector"));
        FScreenshotRequest::RequestScreenshot(TEXT("ToolmakerPack.png"),false,false);
    }
    if(CheckFrame==308){
        Storm trial;
        bool started=beforeBronze(trial);
        int maker=started?afterBronze(trial):-1;
        expect(maker>=0 && !trial.modelDecisions,TEXT("offline bronze production and use"));
        if(maker>=0){
            s=std::move(trial);
            Recreate();
            Inspect=true;
            Inspected=Subject::Resident;
            Selected=maker;
            Page=2;
            DetailOffset=0;
        }
    }
    if(CheckFrame==329){
        expect(Inspect && Page==2 && !owner.Minds.Calls && s.freshBatches>=2 &&
            s.people[Selected].bronzeAxes && s.people[Selected].bronzeCourses,TEXT("offline bronze Pack inspector"));
        FScreenshotRequest::RequestScreenshot(TEXT("BronzePack.png"),false,false);
    }
    if(CheckFrame==335){
        Storm trial;
        bool fitted=Construction::masonryOpening(trial) && Construction::masonryFitting(trial) &&
            Construction::masonryComplete(trial);
        expect(fitted,TEXT("offline dressed stone and fitting"));
        if(fitted){
            s=std::move(trial);
            Recreate();
            Inspect=true;
            Inspected=Subject::Site;
            ObjectIndex=0;
            InspectorSlide=0;
            DetailOffset=0;
            ObjectSpot=s.people[0].site;
        }
    }
    if(CheckFrame==355){
        expect(Inspect && Inspected==Subject::Site && s.people[0].project.masonry && !owner.Minds.Calls,
            TEXT("offline masonry site inspector"));
        FScreenshotRequest::RequestScreenshot(TEXT("MasonrySite.png"),false,false);
    }
}

// Exercise the real controller and HUD. VillageFiles isolates this run from player worlds.
void AStormView::DesktopCheck(){
    auto& state=Camp();
    auto* controller=GetOwningPlayerController();
    auto* viewport=controller->GetWorld()->GetGameViewport()->Viewport;
    ++CheckFrame;
    auto press=[&](int at,FKey key){
        if(CheckFrame!=at && CheckFrame!=at+1) return;
        bool down=CheckFrame==at;
        controller->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),
            key,down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto expect=[&](bool ok,const TCHAR* label){
        if(!ok){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Desktop frame %d failed %s"),CheckFrame,label);
        }
    };
    press(8,EKeys::One);
    if(CheckFrame==12) expect(state.Sim.size()==1,TEXT("solo"));
    press(14,EKeys::Three);
    if(CheckFrame==18) expect(state.Sim.size()==30,TEXT("large roster"));
    press(20,EKeys::F6);
    press(24,EKeys::Two);
    if(CheckFrame==28) expect(state.Sim.size()==8,TEXT("eight settlers"));
    press(30,EKeys::F7);
    if(CheckFrame==34) expect(state.Sim.size()==30,TEXT("restore preset"));
    press(36,EKeys::Two);
    press(40,EKeys::Enter);
    if(CheckFrame==46) expect(!state.Setup && state.Sim.size()==8 && !state.Minds.Calls,TEXT("offline start"));
    press(48,EKeys::SpaceBar);
    press(52,EKeys::F5);
    if(CheckFrame==58){
        state.FinishSave();
        expect(state.Message==TEXT("Camp saved"),TEXT("manual save"));
    }
    press(62,EKeys::F9);
    if(CheckFrame==70) expect(state.Restores==1 && !state.Rate,TEXT("manual reload"));
    for(int i=0;i<4;i++){
        constexpr int rates[]={0,1,5,25};
        const int start=78+20*i;
        if(CheckFrame==start){
            state.Rate=rates[i];
            CampUI::Sheet ui(*this,Canvas);
            controller->SetMouseLocation(int(64*ui.scale),int((ui.h-35)*ui.scale));
        }
        press(start+2,EKeys::LeftMouseButton);
        if(CheckFrame==start+6){
            expect(WorldOpen && !state.Rate && ResumeRate==rates[i],TEXT("open status"));
            WorldTab=1;
        }
        if(CheckFrame==start+9) expect(WorldOpen && !state.Rate,TEXT("tree remains paused"));
        press(start+11,EKeys::Escape);
        if(CheckFrame==start+15) expect(!WorldOpen && !PauseMenu && state.Rate==rates[i],TEXT("restore rate"));
    }
    press(160,EKeys::N);
    if(CheckFrame>=164){
        CampUI::Sheet ui(*this,Canvas);
        auto frame=ui.workspace();
        auto move=[&](int at,float x,float y){
            if(CheckFrame==at) controller->SetMouseLocation(int(x*ui.scale),int(y*ui.scale));
        };
        float field=frame.x+24+frame.w*.30f*.32f;
        float step=FMath::Clamp((frame.foot-frame.body-238)/7,36.f,55.f);
        move(164,field+24,frame.body+73);
        press(166,EKeys::LeftMouseButton);
        if(CheckFrame==170) expect(Form.menu==1,TEXT("landscape popup"));
        press(172,EKeys::Down);
        press(175,EKeys::Enter);
        if(CheckFrame==179) expect(!Form.menu && state.Setup && Region==1,TEXT("popup consumed Enter"));
        move(180,field+20,frame.body+73+step);
        press(182,EKeys::LeftMouseButton);
        press(185,EKeys::Three);
        press(188,EKeys::Two);
        press(191,EKeys::Enter);
        if(CheckFrame==195) expect(state.Setup && state.Sim.seed==32 && Count==8,TEXT("seed keyboard isolation"));
        press(198,EKeys::Tab);
        press(201,EKeys::Tab);
        press(204,EKeys::SpaceBar);
        if(CheckFrame==208) expect(VillageTab==1,TEXT("keyboard roster navigation"));
        press(210,EKeys::L);
        if(CheckFrame==214) expect(state.Sim.people[0].locked,TEXT("lock"));
        press(216,EKeys::L);
        if(CheckFrame==219) Roster.editor=true;
        if(CheckFrame==224 && Roster.prose){
            FSlateApplication::Get().SetKeyboardFocus(Roster.prose,EFocusCause::SetDirectly);
            FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(TEXT('é'),FModifierKeysState(),0,false));
        }
        if(CheckFrame==228){
            expect(Roster.typing() && Roster.dirty() && Roster.draft.Contains(TEXT("é")),TEXT("native typing"));
            expect(Roster.resolve(EAppReturnType::Cancel) && Roster.dirty(),TEXT("cancel preserves draft"));
            expect(!Roster.resolve(EAppReturnType::Yes),TEXT("editor save"));
            Roster.reload(state.Sim,Selected);
            expect(!Roster.dirty() && Roster.draft.Contains(TEXT("é")),TEXT("editor reopen"));
            Roster.numbers=TEXT("consent 4");
            expect(Roster.resolve(EAppReturnType::Yes) && Roster.dirty() && !Roster.error.IsEmpty(),TEXT("retain invalid draft"));
            expect(!Roster.resolve(EAppReturnType::No) && !Roster.dirty(),TEXT("discard reloads original"));
            Roster.release();
            VillageTab=0;
        }
    }
    // Test picker and override precedence with a synthetic inventory. Remain in setup.
    auto& minds=state.Minds;
    if(CheckFrame==232){
        StartedDiscovery=true;
        minds.ForcedOffline=minds.Locked=false;
        minds.Global.Empty();
        minds.Override[0]=TEXT("*");
        minds.Models={TEXT("Fixture local model with a deliberately long variant and quantization label Q4")};
        SettingsPage=true;DecisionTab=0;
        expect(CampUI::ModelFit(minds,minds.Models[0]).Size==TEXT("Unknown"),TEXT("unavailable estimate"));
    }
    press(235,EKeys::G);
    press(239,EKeys::Down);
    press(242,EKeys::Enter);
    if(CheckFrame==246) expect(state.Setup && !ModelMenu && !minds.Global.IsEmpty() && minds.effective(0)==minds.Global,TEXT("model inheritance"));
    press(247,EKeys::O);
    press(251,EKeys::Down);
    press(254,EKeys::Enter);
    if(CheckFrame==257) expect(minds.effective(0).IsEmpty() && minds.effective(1)==minds.Global,TEXT("offline override"));
    press(258,EKeys::L);
    if(CheckFrame==262){
        expect(minds.Locked && minds.effective(1).IsEmpty(),TEXT("offline lock wins"));
        minds.ForcedOffline=true;
        minds.Models.Empty();minds.Global.Empty();
        SettingsPage=false;
        state.Setup=false;
        state.Sim=Storm(731,false,30);
        state.Sim.settle();
        Recreate();
        state.Rate=0;
        state.Sim.time=20*720;
        state.Sim.usage.add(20,29,730,false,-1);
        WorldOpen=true;WorldTab=0;ChartDay=-1;RankOffset=0;
    }
    press(265,EKeys::Left);
    press(268,EKeys::PageDown);
    if(CheckFrame==271) expect(ChartDay==20 && RankOffset>0 && !state.Rate,TEXT("day inspection and rankings"));
    if(CheckFrame==275){
        expect(!state.Minds.Calls,TEXT("zero inference"));
        UE_LOG(LogTemp,Display,TEXT("Desktop gate: %s"),DesktopPassed?TEXT("PASS"):TEXT("FAIL"));
        UKismetSystemLibrary::QuitGame(this,controller,EQuitPreference::Quit,false);
    }
}

// Deterministic UI tour. Use a disposable world and never touch player saves.
void AStormView::InterfaceCheck(){
    auto& owner=Camp();
    const bool film=FParse::Param(FCommandLine::Get(),TEXT("UIFilm"));
    UIDelta=film?1.f/30:1.f/60;
    ++CheckFrame;
    const int frames=film?54:34;
    int leg=(CheckFrame-1)/frames;
    if(CheckFrame%frames==1){
        GetOwningPlayerController()->SetMouseLocation(4,4);
        switch(leg){
        case 0: break;
        case 1: VillageTab=1;RosterExpanded=true;break;
        case 2: Roster.release();SettingsPage=true;DecisionTab=0;break;
        case 3:
            owner.Setup=false;owner.Rate=0;owner.Sim=Storm(731,false,8);
            owner.Sim.settle();owner.Sim.turns=0;
            Recreate();Zoom=Desired=4;Angle=-15;Focus={0,0};break;
        case 4:
            owner.Sim.fireside=true;
            owner.Sim.people[0].name="Agnes";
            owner.Sim.transcript.push_back({0,1,0,-1,0,"wood","Let's all gather wood for houses.",255});
            owner.Sim.recordReflection(2,"wood for houses","I can help with shelter, but I want a say in how we divide the work.",0,-12,"Agnes assigned everyone the same job without asking us.",1);
            owner.Sim.recordReflection(2,"scouting","I can see the edge of the forest from here. I should bring back enough wood before the rain starts.");
            Inspect=true;Selected=2;Following=true;Page=8;Desired=14;break;
        case 5:
            owner.Sim.transcript.push_back({0,1,1,-1,0,"Accept / wood for houses","",255});
            owner.Sim.transcript.push_back({0,1,2,-1,0,"Counter / scouting","",255});
            owner.Sim.transcript.push_back({0,1,3,-1,0,"refuse","",255});
            Chronicle=true;ChatTab=1;HistoryTop=OpenThought=0;break;
        case 6: Chronicle=false;Page=5;break;
        case 7: Panel=true;VillageTab=0;Following=false;break;
        case 8: VillageTab=1;break;
        case 9:{
            Panel=Inspect=false;Following=true;Selected=0;Zoom=Desired=18;
            ++owner.Sim.time;
            auto bearSite=owner.Sim.people[0].pos;
            bearSite.x*=1.6;bearSite.y*=1.6;
            owner.Sim.beasts={{bearSite,Storm::Bear}};
            owner.Sim.wildlifeStep();break;}
        case 10:
            Panel=SettingsPage=true;DecisionTab=5;
            if(owner.Minds.OpeningLimit){
                DecisionTab=2;
                owner.Sim=Storm(731,false,9,Clearing::Forest,false,Storm::CampTerrain);
                owner.Sim.settle(3);
                owner.Sim.allowance.limit=owner.Minds.OpeningLimit;
                for(int actor=0;actor<owner.Sim.size();++actor)
                    owner.Sim.accountRequest(actor,!owner.Sim.allowance.exhausted(owner.Sim.time));
            }
            owner.Minds.Diagnostics.Add(TEXT("t=128  #42  Agnes  /  Test provider  /  12.0s  /  Timeout / rules fallback"));
            break;
        case 11:
            Panel=SettingsPage=false;WorldOpen=true;WorldTab=0;
            owner.Sim.time=6*720;
            for(int d=0;d<7;d++){
                owner.Sim.usage.add(d,d,2400+(d*3091)%7100,false,-1);
                owner.Sim.usage.add(d,2,500+(d*901)%2900,true,-1);
            }
            owner.Sim.people[0].skills.set(Clearing::Timber);
            owner.Sim.people[1].skills.set(Clearing::Masonry);
            break;
        case 12: WorldTab=1;break;
        case 13:
            WorldTab=0;
            owner.Sim.usage={};
            owner.Sim.time=720;
            break;
        case 14:
            WorldOpen=false;
            NewCamp();
            VillageTab=1;
            Roster.editor=true;
            break;
        case 15:{
            Roster.release();
            Storm checkpoint(731,false,8);
            checkpoint.settle();
            checkpoint.step();
            if(Clearing::VillageFiles::save(checkpoint,true)!=TEXT("Camp saved") ||
               Clearing::VillageFiles::save(checkpoint)!=TEXT("Camp saved")){
                UE_LOG(LogTemp,Error,TEXT("UI review restore points failed"));
            }
            Listed=false;
            VillageTab=2;
            break;
        }
        case 16:
            VillageTab=0;
            Count=30;
            break;
        case 17:
            VillageTab=1;
            Selected=29;
            break;
        case 18:
            Roster.release();
            VillageTab=0;
            Count=1;
            break;
        case 19:
            owner.Setup=false;
            owner.Sim=Storm(731,false,30);
            owner.Sim.settle();
            Recreate();
            owner.Rate=0;
            WorldOpen=true;
            WorldTab=0;
            owner.Sim.time=29*720;
            for(int i=0;i<30;i++){
                owner.Sim.usage.add(i,i,100*(i+1),false,-1);
                owner.Sim.usage.add(i,i,25*(i+1),true,.01);
            }
            break;
        case 20:
            WorldOpen=false;
            owner.Sim=Storm(731,false,8);
            owner.Sim.settle();
            Recreate();
            Chronicle=Inspect=true;
            ChatTab=1;Page=0;
            owner.Sim.transcript.push_back({0,1,0,-1,0,"wood","Could we gather wood for homes?",255});
            owner.Sim.transcript.push_back({0,1,1,-1,0,"Accept / wood for houses","I can help with carrying.",255});
            Zoom=Desired=26;
            break;
        default: UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);return;
        }
    }
    const TCHAR* names[]={TEXT("Setup"),TEXT("Roster"),TEXT("Choices"),TEXT("Play"),TEXT("Plan"),TEXT("Log"),TEXT("Knowledge"),TEXT("Village"),TEXT("Actions"),TEXT("Encounter"),TEXT("Diagnostics"),TEXT("Status"),TEXT("Tree"),
        TEXT("NoUsage"),TEXT("Soul"),TEXT("Saves"),TEXT("Thirty"),TEXT("LastSettler"),TEXT("Solo"),TEXT("Priced"),TEXT("HUD")};
    if(film && leg<UE_ARRAY_COUNT(names) && CheckFrame>6)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("CampUI%04d.png"),CheckFrame),false,false);
    else if(CheckFrame%frames==28 && leg<UE_ARRAY_COUNT(names))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("UI%d%s.png"),Canvas->SizeX,names[leg]),leg==1 || leg==14 || leg==17,false);
}
