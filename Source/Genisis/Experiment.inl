void AStormView::Experiment(float w,float h){
    using namespace CampUI;
    auto& Sim=Camp().Sim;
    auto& m=Camp().Minds;
    bool Setup=Camp().Setup;
    int Rate=Camp().Rate;
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
    Sheet ui(*this,Canvas);
    if(ModelMenu) ui.click=false;
    FKey command;
    auto key=[&](FKey button){return command==button || GetOwningPlayerController()->WasInputKeyJustPressed(button);};
    auto display=[](FString id){return id.IsEmpty()?FString(TEXT("Rules")):id==TEXT("*")?FString(TEXT("Inherit")):id;};
    float panelHeight=DecisionTab==4?344.f:632.f;
    float x=(ui.w-600)/2,y=(ui.h-panelHeight)/2+16*(1-ease(MenuSlide));
    ui.box(0,0,ui.w,ui.h,FLinearColor(.005f,.015f,.02f,.4f));
    ui.panel(x,y,600,panelHeight);
    ui.heading(x+28,y+32,430,TEXT("G E N I S I S     /     CAMP SETTINGS"));
    ui.text(x+28,y+71,416,TEXT("Settings"),Paper,19,true);
    if(ui.close(x+550,y+22)) {SettingsPage=false;return;}
    const TCHAR* tabs[]={TEXT("Provider"),TEXT("Settlers"),TEXT("Activity"),TEXT("Privacy"),TEXT("Rendering")};
    int chosenTab=ui.tabs(x+28,y+108,544,tabs,DecisionTab==5?2:DecisionTab,DecisionCursor,UIDelta);
    if(DecisionTab==5 && chosenTab==2 && !ui.hit(x+28,y+108,544,38)) chosenTab=5;
    if(chosenTab!=DecisionTab){DecisionTab=chosenTab;return;}
    auto action=[&](int row,const TCHAR* title,FString value,FKey button){
        float top=y+164+row*48;
        if(ui.over(x+28,top,544,42)) ui.box(x+28,top,544,42,Field,7);
        ui.text(x+38,top+21,177,title,Muted,12);
        ui.text(x+218,top+21,286,value,Paper,12,true,2);
        ui.box(x+521,top+6,42,30,Hovered,6);
        ui.text(x+521,top+21,42,button.ToString(),Mint,11,true,1);
        if(ui.hit(x+28,top,544,42)) command=button;
    };
    auto button=[&](int col,int row,const TCHAR* title,FKey k){
        if(ui.button(x+28+184*col,y+156+48*row,176,39,title,false,k.ToString())) command=k;
    };
    if(DecisionTab==0){
        action(0,TEXT("Offline lock"),m.ForcedOffline?TEXT("Forced on"):m.Locked?TEXT("On"):TEXT("Off"),EKeys::L);
        action(1,TEXT("Model sources"),m.Pending.IsValid() && m.Active<0?TEXT("Scanning ..."):TEXT("Discover installed"),EKeys::M);
        action(2,TEXT("Global choice"),display(m.Global),EKeys::G);
        action(3,TEXT("Response tokens"),m.Effort?TEXT("512"):TEXT("320"),EKeys::E);
        action(4,TEXT("Simulation"),m.Strict?TEXT("Strict"):TEXT("Continuous"),EKeys::S);
        ui.text(x+38,y+431,522,m.Strict?TEXT("Wait for each choice and retry errors."):TEXT("Use rules after provider timeout or invalid reply."),Muted,11);
        button(0,6,TEXT("Apply to all"),EKeys::A);
        button(1,6,TEXT("Save settings"),EKeys::F6);
        button(2,6,TEXT("Load settings"),EKeys::F7);
        ui.text(x+38,y+503,530,TEXT("Each settler can inherit or choose a separate model."),Muted,11);
    } else if(DecisionTab==1){
        if(ui.button(x+28,y+164,44,40,TEXT("<"))) command=EKeys::LeftBracket;
        if(ui.button(x+528,y+164,44,40,TEXT(">"))) command=EKeys::RightBracket;
        ui.text(x+84,y+184,432,who(Sim.people[Selected]),Mint,15,true,1);
        action(1,TEXT("Override"),display(m.Override[Selected]),EKeys::O);
        action(2,TEXT("Response tokens"),m.Budget[Selected]<0?TEXT("Inherit"):m.Budget[Selected]?TEXT("512"):TEXT("320"),EKeys::J);
        action(3,TEXT("Reset"),TEXT("Use camp settings"),EKeys::R);
        ui.pair(x+38,y+384,516,TEXT("Effective choice"),display(m.effective(Selected)),Mint);
        if(Setup){
            ui.heading(x+38,y+431,520,TEXT("PRESETS   /   INSTALLED MODELS ONLY"));
            button(0,6,TEXT("30 local   B"),EKeys::B);button(1,6,TEXT("30 Luna   3"),EKeys::Three);button(2,6,TEXT("6 Terra   6"),EKeys::Six);
        }
    } else if(DecisionTab==2){
        if(ui.button(x+34,y+462,530,42,TEXT("View model log   /   ")+number(m.Diagnostics.Num())+TEXT(" recent entries"))){
            DecisionTab=5;DiagnosticOffset=0;return;
        }
        ui.pair(x+34,y+184,530,TEXT("Resident model"),m.Pinned.IsEmpty()?TEXT("None"):m.Pinned);
        ui.pair(x+34,y+227,530,TEXT("Calls / errors"),number(m.Calls)+TEXT(" / ")+number(m.Failed));
        ui.pair(x+34,y+270,530,TEXT("Tokens"),number(m.Tokens));
        ui.pair(x+34,y+313,530,TEXT("Last response"),FString::Printf(TEXT("%.2f s"),m.Latency));
        ui.pair(x+34,y+356,530,TEXT("Queue / oldest"),FString::Printf(TEXT("%d   /   %.1f s"),m.Blocked,m.Age));
        ui.pair(x+34,y+399,530,TEXT("Local decisions"),number(Sim.modelDecisions)+TEXT(" / ")+number(Sim.decisions),Mint);
        ui.meter(x+34,y+434,530,double(Sim.modelDecisions)/FMath::Max(1,Sim.decisions),Mint);
    } else if(DecisionTab==5){
        int count=m.Diagnostics.Num();
        DiagnosticOffset=FMath::Clamp(DiagnosticOffset,0,FMath::Max(0,count-1));
        if(!count) ui.text(x+34,y+212,530,TEXT("No model errors or cancellations recorded this session."),Muted,11);
        int end=count-DiagnosticOffset;
        float top=y+162;
        int n=end-1;
        for(;n>=0;n--){
            auto rows=ui.wrap(520,m.Diagnostics[n],11);
            float span=rows.Num()*17+16;
            if(top+span>y+470) break;
            ui.box(x+30,top,540,span-3,Field,6);
            for(int j=0;j<rows.Num();j++) ui.text(x+40,top+14+j*17,520,rows[j],j?Gold:Paper,11);
            top+=span;
        }
        if(ui.button(x+30,y+478,124,36,TEXT("Older")) && n>=0) DiagnosticOffset=count-1-n;
        if(ui.button(x+160,y+478,124,36,TEXT("Newer"))) DiagnosticOffset=FMath::Max(0,DiagnosticOffset-1);
        if(ui.button(x+290,y+478,124,36,TEXT("Latest"))) DiagnosticOffset=0;
        if(ui.button(x+420,y+478,150,36,TEXT("Logs folder")))
            FPlatformProcess::ExploreFolder(*FPaths::ConvertRelativePathToFull(FPaths::ProjectLogDir()));
    } else if(DecisionTab==4){
        ui.heading(x+28,y+183,540,TEXT("SCENERY DRAW DISTANCE"));
        const TCHAR* labels[]={TEXT("180 m"),TEXT("320 m"),TEXT("500 m"),TEXT("Unlimited")};
        for(int j=0;j<4;j++) if(ui.button(x+28+j*137,y+210,132,34,labels[j],RenderPreset==j)){
            RenderPreset=j;
            if(Grove) Grove->SetRange(DrawMetres[j]);
            GConfig->SetInt(TEXT("Genisis.Display"),TEXT("RenderPreset"),j,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        ui.text(x+28,y+276,540,TEXT("500 m keeps the clearing visible at wide zoom. Lower values improve performance."),Muted,11);
        ui.text(x+28,y+305,540,TEXT("Changes apply immediately and are saved on this computer."),Mint,11);
    } else {
        ui.heading(x+34,y+188,530,TEXT("MODEL ACCESS"));
        const TCHAR* privacy[]={TEXT("Requests include the settler's name, profile excerpt,"),
            TEXT("observations, goals, symptoms, supplies, skills, memories,"),
            TEXT("nearby relationships and available actions."),
            TEXT("ChatGPT via Codex sends this data online and uses plan quota."),
            TEXT("Ollama requires a verified local-only server."),
            TEXT("Each decision starts with fresh context.")};
        for(int i=0;i<6;i++) ui.text(x+34,y+230+i*34+(i>=3?24:0),530,privacy[i],Paper,12);
    }
    if(DecisionTab==4){ui.tooltip();return;}
    ui.box(x+28,y+533,544,1,Rule);
    ui.text(x+32,y+560,534,m.ForcedOffline?TEXT("Local discovery is disabled for this session."):m.Status,Gold,11);
    ui.text(x+32,y+596,534,m.Locked||m.ForcedOffline?TEXT("Offline rules for everyone"):TEXT("Model access enabled"),Mint,12,true);
    if(ModelMenu){PickModel(x+218,y+(ModelMenu==2?302:254));return;}
    ui.tooltip();
    if(key(EKeys::LeftBracket)) Selected=(Selected+Sim.size()-1)%Sim.size();
    if(key(EKeys::RightBracket)) Selected=(Selected+1)%Sim.size();
    if(!Rate || Setup){
        if(key(EKeys::L) && !m.ForcedOffline){
            m.invalidate(Sim);
            m.Locked=!m.Locked;
            m.Status=m.Locked?TEXT("Offline lock active"):TEXT("Unlocked / M to connect");
        }
        if(key(EKeys::M)) m.scan(true);
        if(Setup && !m.Locked && (key(EKeys::B)||key(EKeys::Three)||key(EKeys::Six))){
            FString chosen=m.Global;
            if(key(EKeys::Three)||key(EKeys::Six)){
                chosen.Empty();
                for(auto& id:m.Models) if(id== (key(EKeys::Three)?TEXT("luna"):TEXT("terra")) ||
                    id==(key(EKeys::Three)?TEXT("luna:latest"):TEXT("terra:latest"))) chosen=id;
            }
            if(!m.Models.Contains(chosen)) m.Status=TEXT("Exact ID unavailable / scan first");
            else {
                Count=key(EKeys::Six)?6:30;
                m.Global=chosen;
                for(auto& id:m.Override) id=TEXT("*");
                for(auto& budget:m.Budget) budget=-1;
                m.PresetSize=Count;
                m.settings(true);
                SettingsPage=false;
                return;
            }
        }
        if(key(EKeys::G)||key(EKeys::O)){
            ModelMenu=key(EKeys::G)?2:3;ModelOffset=0;return;
        }
        if(key(EKeys::J)||key(EKeys::G)||key(EKeys::O)||key(EKeys::A)||key(EKeys::R)||key(EKeys::S)||key(EKeys::E)||key(EKeys::F7)){
            m.invalidate(Sim);


            if(key(EKeys::R)){m.Override[Selected]=TEXT("*");m.Budget[Selected]=-1;}
            if(key(EKeys::A)){
                for(auto& id:m.Override) id=TEXT("*");
                for(auto& budget:m.Budget) budget=-1;
            }
            if(key(EKeys::J)) m.Budget[Selected]=(m.Budget[Selected]+2)%3-1;
            if(key(EKeys::S)) m.Strict=!m.Strict;
            if(key(EKeys::E)) m.Effort=1-m.Effort;
            if(key(EKeys::F7)){
                m.settings(false);
                if(Setup && m.PresetSize) Count=m.PresetSize;
            }
            if(Setup) m.Pinned.Empty();
        }
        if(key(EKeys::F6)){m.PresetSize=Sim.size();m.settings(true);}
    }

}
