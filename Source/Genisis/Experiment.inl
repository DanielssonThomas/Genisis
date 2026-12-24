void AStormView::Experiment(float w,float h){
    using namespace CampUI;
    auto& Sim=Camp().Sim;
    auto& m=Camp().Minds;
    bool Setup=Camp().Setup;
    int Rate=Camp().Rate;
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
    Sheet ui(*this,Canvas);
    FKey command;
    auto key=[&](FKey button){return command==button || GetOwningPlayerController()->WasInputKeyJustPressed(button);};
    auto display=[](FString id){return id.IsEmpty()?FString(TEXT("Rules")):id==TEXT("*")?FString(TEXT("Inherit")):id;};
    float x=(ui.w-600)/2,y=(ui.h-632)/2+16*(1-ease(MenuSlide));
    ui.box(0,0,ui.w,ui.h,FLinearColor(.005f,.015f,.02f,.4f));
    ui.panel(x,y,600,632);
    ui.heading(x+28,y+32,430,TEXT("G E N I S I S     /     CAMP SETTINGS"));
    ui.text(x+28,y+71,416,TEXT("Decisions"),Paper,23,true);
    if(ui.close(x+550,y+22)) {SettingsPage=false;return;}
    const TCHAR* tabs[]={TEXT("Provider"),TEXT("Settlers"),TEXT("Activity"),TEXT("Privacy")};
    DecisionTab=ui.tabs(x+28,y+108,544,tabs,DecisionTab,DecisionCursor,UIDelta);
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
        action(1,TEXT("Local models"),TEXT("Discover installed"),EKeys::M);
        action(2,TEXT("Global choice"),display(m.Global),EKeys::G);
        action(3,TEXT("Response tokens"),m.Effort?TEXT("160"):TEXT("96"),EKeys::E);
        action(4,TEXT("Simulation"),m.Strict?TEXT("Strict"):TEXT("Continuous"),EKeys::S);
        ui.text(x+38,y+431,522,m.Strict?TEXT("Wait for each choice and retry errors."):TEXT("Use rules after 12 seconds or an invalid reply."),Muted,11);
        button(0,6,TEXT("Apply to all"),EKeys::A);
        button(1,6,TEXT("Save settings"),EKeys::F6);
        button(2,6,TEXT("Load settings"),EKeys::F7);
        ui.text(x+38,y+503,530,TEXT("One resident model per run. Reasoning effort unavailable."),Muted,11);
    } else if(DecisionTab==1){
        if(ui.button(x+28,y+164,44,40,TEXT("<"))) command=EKeys::LeftBracket;
        if(ui.button(x+528,y+164,44,40,TEXT(">"))) command=EKeys::RightBracket;
        ui.text(x+84,y+184,432,who(Sim.people[Selected]),Mint,15,true,1);
        action(1,TEXT("Override"),display(m.Override[Selected]),EKeys::O);
        action(2,TEXT("Response tokens"),m.Budget[Selected]<0?TEXT("Inherit"):m.Budget[Selected]?TEXT("160"):TEXT("96"),EKeys::J);
        action(3,TEXT("Reset"),TEXT("Use camp settings"),EKeys::R);
        ui.pair(x+38,y+384,516,TEXT("Effective choice"),display(m.effective(Selected)),Mint);
        if(Setup){
            ui.heading(x+38,y+431,520,TEXT("PRESETS   /   INSTALLED MODELS ONLY"));
            button(0,6,TEXT("30 local   B"),EKeys::B);button(1,6,TEXT("30 Luna   3"),EKeys::Three);button(2,6,TEXT("6 Terra   6"),EKeys::Six);
        }
    } else if(DecisionTab==2){
        ui.pair(x+34,y+184,530,TEXT("Resident model"),m.Pinned.IsEmpty()?TEXT("None"):m.Pinned);
        ui.pair(x+34,y+227,530,TEXT("Calls / errors"),number(m.Calls)+TEXT(" / ")+number(m.Failed));
        ui.pair(x+34,y+270,530,TEXT("Tokens"),number(m.Tokens));
        ui.pair(x+34,y+313,530,TEXT("Last response"),FString::Printf(TEXT("%.2f s"),m.Latency));
        ui.pair(x+34,y+356,530,TEXT("Queue / oldest"),FString::Printf(TEXT("%d   /   %.1f s"),m.Blocked,m.Age));
        ui.pair(x+34,y+399,530,TEXT("Local decisions"),number(Sim.modelDecisions)+TEXT(" / ")+number(Sim.decisions),Mint);
        ui.meter(x+34,y+434,530,double(Sim.modelDecisions)/FMath::Max(1,Sim.decisions),Mint);
    } else {
        ui.heading(x+34,y+188,530,TEXT("LOCAL ONLY    /    127.0.0.1:11434"));
        const TCHAR* privacy[]={TEXT("Local requests include the settler's name, profile excerpt,"),
            TEXT("observations, goals, symptoms, supplies, skills, memories,"),
            TEXT("nearby relationships and available actions."),
            TEXT("ChatGPT is disabled. No OAuth registration or plan grant."),
            TEXT("Remote requests and rate limits are zero. Cloud use is off."),
            TEXT("Optimized context and personal graphs are off.")};
        for(int i=0;i<6;i++) ui.text(x+34,y+230+i*34+(i>=3?24:0),530,privacy[i],Paper,12);
    }
    ui.box(x+28,y+533,544,1,Rule);
    ui.text(x+32,y+560,534,m.ForcedOffline?TEXT("Local discovery is disabled for this session."):m.Status,Gold,11);
    ui.text(x+32,y+596,534,m.Locked||m.ForcedOffline?TEXT("Offline rules for everyone"):TEXT("Local inference only"),Mint,12,true);
    ui.tooltip();
    if(key(EKeys::LeftBracket)) Selected=(Selected+Sim.size()-1)%Sim.size();
    if(key(EKeys::RightBracket)) Selected=(Selected+1)%Sim.size();
    if(!Rate || Setup){
        if(key(EKeys::L) && !m.ForcedOffline){
            m.invalidate(Sim);
            m.Locked=!m.Locked;
            m.Status=m.Locked?TEXT("Offline lock active"):TEXT("Unlocked / M to connect");
        }
        if(key(EKeys::M)) m.scan();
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
        auto cycle=[&](FString& id,bool individual){
            int index=m.Models.Find(id);
            if(id==TEXT("*")) id.Empty();
            else if(id.IsEmpty() && m.Models.Num()) id=m.Models[0];
            else if(index>=0 && index+1<m.Models.Num()) id=m.Models[index+1];
            else id=individual?TEXT("*"):TEXT("");
        };
        if(key(EKeys::J)||key(EKeys::G)||key(EKeys::O)||key(EKeys::A)||key(EKeys::R)||key(EKeys::S)||key(EKeys::E)||key(EKeys::F7)){
            m.invalidate(Sim);
            if(key(EKeys::G)) cycle(m.Global,false);
            if(key(EKeys::O)) cycle(m.Override[Selected],true);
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
            else if(!m.Pinned.IsEmpty() && m.Global!=m.Pinned && !m.Global.IsEmpty()){
                m.Status=TEXT("New resident ID needs a fresh run");
            }
        }
        if(key(EKeys::F6)){m.PresetSize=Sim.size();m.settings(true);}
    }

}
