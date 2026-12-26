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
    if(CheckFrame==160){
        expect(!state.Minds.Calls,TEXT("zero inference"));
        UE_LOG(LogTemp,Display,TEXT("Desktop gate: %s"),DesktopPassed?TEXT("PASS"):TEXT("FAIL"));
        UKismetSystemLibrary::QuitGame(this,controller,EQuitPreference::Quit,false);
    }
}
