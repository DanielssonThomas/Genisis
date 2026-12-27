// Real F8 and viewport pointer input. Four launches share one disposable user profile.
void AStormView::DisplayCheck(){
    int stage=0;
    FString path;
    FParse::Value(FCommandLine::Get(),TEXT("DisplayStage="),stage);
    FParse::Value(FCommandLine::Get(),TEXT("DisplayOutput="),path);
    auto& owner=Camp();
    auto* player=GetOwningPlayerController();
    auto* viewport=player->GetWorld()->GetGameViewport()->Viewport;
    const int f=++CheckFrame;
    if(f==1){
        owner.Setup=false;
        owner.Rate=0;
        owner.Sim=Storm(473,false,8);
        Clearing::VillageFiles::definitions(owner.Sim);
        owner.Sim.settle();
        for(int i=0;i<260;i++) owner.Sim.step();
        Recreate();
        DisplayOriginal=owner.Sim.snapshot();
    }
    auto expect=[&](bool ok,const TCHAR* label){
        if(!ok){
            DisplayLog.Appendf(TEXT("FAIL %d %s\n"),f,label);
            DesktopPassed=false;
        }
    };
    auto press=[&](int at,FKey key){
        if(f!=at && f!=at+1) return;
        player->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),key,
            f==at?IE_Pressed:IE_Released,f==at?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    CampUI::Sheet ui(*this,Canvas);
    auto frame=ui.workspace();
    const float x=frame.x+frame.rail+20,y=frame.body,width=frame.x+frame.w-x-20;
    auto click=[&](int at,float left,float top){
        if(f==at || f==at+1) ReviewPointer({FMath::RoundToInt(left*ui.scale),FMath::RoundToInt(top*ui.scale)});
        press(at+1,EKeys::LeftMouseButton);
    };
    int animation=-1,reach=-1,foliage=-1;
    Graphics.Each([&](const TCHAR* option,int value,int){
        if(!FCString::Strcmp(option,TEXT("Animation"))) animation=value;
        if(!FCString::Strcmp(option,TEXT("ShadowDistance"))) reach=value;
        if(!FCString::Strcmp(option,TEXT("Horizon"))) foliage=value;
    });
    auto setting=[](const TCHAR* key){
        auto* variable=IConsoleManager::Get().FindConsoleVariable(key);
        return variable?variable->GetInt():-1;
    };
    auto record=[&](){
        DisplayLog.Appendf(TEXT("f=%d source=%d scale=%d tex=%d geom=%d motion=%d foliage=%d range=%d shadow=%d reach=%d fx=%d world=%u\n"),
            f,Fidelity,setting(TEXT("r.ScreenPercentage")),Graphics.Textures,Graphics.Geometry,animation,foliage,
            RenderPreset,Graphics.Shadow,reach,EnvironmentEffects,Grove?Grove->GetUniqueID():0);
    };
    auto custom=[&](){
        bool saved=false;
        GConfig->GetBool(TEXT("Genisis.Display"),TEXT("Custom"),saved,GGameUserSettingsIni);
        expect(saved && setting(TEXT("r.ScreenPercentage"))==75 && !Graphics.Textures && Graphics.Geometry==2 &&
            animation==1 && foliage==1 && RenderPreset==1 && Graphics.Shadow==3 && !reach && EnvironmentEffects==14,
            TEXT("independent custom settings, rendering scale and flags"));
        expect(setting(TEXT("r.ShadowQuality"))==5 && setting(TEXT("r.Shadow.MaxCSMResolution"))==4096 &&
            setting(TEXT("r.MaxAnisotropy"))==2 && setting(TEXT("r.SSR.Quality"))==4,TEXT("custom renderer settings"));
    };
    auto named=[&](int j){
        bool saved=true;
        GConfig->GetBool(TEXT("Genisis.Display"),TEXT("Custom"),saved,GGameUserSettingsIni);
        expect(!saved && Fidelity==j && setting(TEXT("r.ScreenPercentage"))==Meadow::Levels[j].Scale &&
            Graphics.Textures==j && Graphics.Geometry==j && animation==j && foliage==j && RenderPreset==1 &&
            Graphics.Shadow==j && reach==j && EnvironmentEffects==Meadow::Effects[j],TEXT("named preset and preserved view distance"));
        expect(setting(TEXT("r.ShadowQuality"))==Meadow::Levels[j].Shadow &&
            setting(TEXT("r.Shadow.MaxCSMResolution"))==Meadow::Levels[j].ShadowSize &&
            setting(TEXT("r.MaxAnisotropy"))==Meadow::Levels[j].Anisotropy,TEXT("preset renderer settings"));
    };
    press(7,EKeys::F8);
    click(12,frame.x+frame.rail/2,y+104);
    if(f==18){
        record();
        expect(SettingsPage && DecisionTab==4,TEXT("F8 to Rendering"));
        if(stage==1) expect(Fidelity==2 && setting(TEXT("r.ScreenPercentage"))==85 && Graphics.Textures==3 &&
            !Graphics.Geometry && !animation && foliage==2 && RenderPreset==3 && Graphics.Shadow==1 &&
            reach==1 && EnvironmentEffects==12,TEXT("legacy profile decouples animation and shadow reach"));
        if(stage==2 || stage==4) custom();
        if(stage==3) named(3);
        if(Grove) BeforeControls=Grove->GetUniqueID();
    }
    const float step=(frame.foot-y-286)/4;
    if(stage==1){
        const int chosen[]={0,0,2,1,1,1,3,0};
        const float span=(width-32)/2;
        for(int i=0;i<8;i++){
            int at=22+6*i;
            click(at,x+(i/4)*(span+32)+(chosen[i]+.5f)*span/(i?4:3),y+196+(i%4)*step);
            if(f!=at+4) continue;
            record();
            if(i==2) expect(Graphics.Geometry==2 && !animation,TEXT("geometry leaves animation alone"));
            if(i==6) expect(Graphics.Shadow==3 && reach==1,TEXT("shadow size leaves reach alone"));
            if(i!=2 && i!=4) expect(Grove && BeforeControls==Grove->GetUniqueID(),TEXT("no rebuild on a light change"));
            if(Grove) BeforeControls=Grove->GetUniqueID();
        }
        click(71,x+width*.3f,frame.foot-82);
        if(f==76){record();custom();}
    }
    if(stage==2) for(int j=0;j<4;j++){
        click(22+j*8,x+width*(j+.5f)/5,y+107);
        if(f==27+j*8){record();named(j);}
    }
    if(stage==3){
        click(22,x+width*.9f,y+107);
        if(f==27){record();custom();}
    }
    if(f==(stage==1?80:stage==2?56:34)){
        FScreenshotRequest::RequestScreenshot(path/FString::Printf(TEXT("Display%d.png"),stage),false,false);
    }
    if(stage>=3){
        press(39,EKeys::F8);
        press(44,EKeys::Escape);
        press(49,EKeys::Escape);
        if(f==53) expect(PauseMenu && owner.PaceDialogue==(stage==4),TEXT("dialogue timing at startup"));
        click(54,ui.w/2,(ui.h-447)/2+312);
        if(f==60){
            bool saved=stage!=3;
            GConfig->GetBool(TEXT("Genisis.Playback"),TEXT("PaceDialogue"),saved,GGameUserSettingsIni);
            expect(PauseMenu && saved==(stage==3) && owner.PaceDialogue==saved,TEXT("change dialogue timing through pause menu"));
            DisplayLog.Appendf(TEXT("follow=%d\n"),int(saved));
            FScreenshotRequest::RequestScreenshot(path/FString::Printf(TEXT("Playback%d.png"),stage),false,false);
        }
    }
    const int done=stage==1?80:stage==2?56:60;
    if(f>=done+4 && !FScreenshotRequest::IsScreenshotRequested()){
        expect(owner.Sim.snapshot()==DisplayOriginal && !owner.Rate && !owner.Minds.Calls,TEXT("paused world byte equality"));
        DisplayLog+=DesktopPassed?TEXT("PASS\n"):TEXT("FAIL\n");
        FFileHelper::SaveStringToFile(DisplayLog,*(path/FString::Printf(TEXT("Display%d.txt"),stage)),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UKismetSystemLibrary::QuitGame(this,player,EQuitPreference::Quit,false);
    }
}
