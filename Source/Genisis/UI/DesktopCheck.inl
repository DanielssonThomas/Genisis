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
