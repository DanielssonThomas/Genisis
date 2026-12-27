void AStormView::Experiment(float w,float h){
    using namespace CampUI;
    auto& Sim=Camp().Sim;
    auto& m=Camp().Minds;
    bool Setup=Camp().Setup;
    int Rate=Camp().Rate;
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
    Sheet ui(*this,Canvas);
    bool picking=ModelMenu!=0;
    if(picking) ui.click=false;
    FKey command;
    auto key=[&](FKey button){return !picking && (command==button || GetOwningPlayerController()->WasInputKeyJustPressed(button));};
    auto frame=ui.workspace();
    float x=frame.x+frame.rail+20,y=frame.body;
    float width=frame.x+frame.w-x-20;
    float footer=frame.foot+36;
    if(!Setup){
        ui.panel(frame.x,frame.y,frame.w,frame.h);
        ui.emblem(frame.x+18,frame.y+11);
        ui.text(frame.x+68,frame.y+27,300,TEXT("Camp settings"),Paper,Section,true);
        ui.box(frame.x,frame.body,frame.w,1,Rule);
    }
    ui.box(x-20,y,1,frame.foot-y,Rule);
    ui.text(frame.x+18,y+28,frame.rail-30,TEXT("Settings    F8"),Paper,Section,true);
    const TCHAR* pages[]={TEXT("Model"),TEXT("Presets"),TEXT("Activity"),TEXT("Privacy"),TEXT("Rendering"),TEXT("Model log")};
    const int order[]={0,4,1,2,5,3};
    float nav=y+50;
    for(int page:order){
        if(ui.button(frame.x+12,nav,frame.rail-24,31,pages[page],page==DecisionTab)){
            DecisionTab=page;
            return;
        }
        nav+=38;
    }
    auto button=[&](float left,float top,float span,const TCHAR* label,FKey k){
        if(ui.button(left,top,span,Control,label,false,label+FString(TEXT("   ·   "))+k.ToString())) command=k;
    };
    float rail=frame.x+12;
    button(rail,frame.foot-82,frame.rail-24,TEXT("Save settings   F6"),EKeys::F6);
    button(rail,frame.foot-48,frame.rail-24,TEXT("Load settings   F7"),EKeys::F7);
    ui.text(x,y+24,width,DecisionTab==0?TEXT("Decision model"):pages[DecisionTab],Paper,16,true);
    ui.text(x,y+46,width,m.ForcedOffline?TEXT("Offline session · discovery disabled"):m.Status,Muted,Body);
    ui.box(x,y+62,width,1,Rule);
    ui.box(frame.x,frame.foot,frame.w,1,Rule);
    ui.text(frame.x+18,footer,frame.w-240,m.Locked||m.ForcedOffline?TEXT("Offline rules for everyone"):
        TEXT("Changes apply immediately. Online models send settler data and use plan quota."),m.Locked?Mint:Gold,Body);
    if(ui.button(x+width-134,footer-13,134,Control,TEXT("Close    F8"),true)){SettingsPage=false;return;}
    float anchorX=x,anchorY=y+107;
    if(DecisionTab==0){
        float left=width*.46f,right=x+left+40,span=width-left-40;
        ui.box(right-20,y+74,1,214,Rule);
        ui.text(x,y+85,left,TEXT("World default"),Paper,Section,true);
        if(ui.selectField(x,y+103,left,Control,modelName(m.Global),TEXT("Choose world default"))) command=EKeys::G;
        anchorY=y+131;
        ui.text(x,y+151,left-160,m.ForcedOffline||m.Locked?TEXT("Offline lock active"):
            m.Pending.IsValid() && m.Active<0?TEXT("Scanning ..."):number(m.Models.Num())+TEXT(" models available"),Muted,Body);
        button(x+left-148,y+138,148,TEXT("Discover models"),EKeys::M);
        ui.text(x,y+186,134,TEXT("Response tokens"),Paper,Body);
        button(x+136,y+173,left-136,m.Effort?TEXT("512 tokens"):TEXT("320 tokens"),EKeys::E);
        button(x,y+208,left*.5f-4,m.ForcedOffline?TEXT("Forced offline"):m.Locked?TEXT("Offline lock on"):TEXT("Offline lock off"),EKeys::L);
        button(x+left*.5f+4,y+208,left*.5f-4,m.Strict?TEXT("Strict"):TEXT("Continuous"),EKeys::S);
        ui.text(x,y+251,left,m.Strict?TEXT("Wait for each choice and retry errors."):TEXT("Use rules after provider timeout or invalid reply."),Muted,Secondary);
        ui.text(x,y+271,left,TEXT("The offline lock takes priority over all overrides."),Muted,Secondary);
        ui.text(right,y+85,span-130,TEXT("Local models"),Paper,Section,true);
        button(right+span-120,y+71,120,TEXT("Refresh models"),EKeys::M);
        ModelMemory(ui,right,y+100,span);
        TArray<FString> locals;
        for(auto& id:m.Models) if(!id.StartsWith(TEXT("ChatGPT / "))) locals.Add(id);
        auto scroll=[&](float sx,float sy,float sw,float sh,int& offset,int count,int rows){
            if(ui.over(sx,sy,sw,sh)){
                if(key(EKeys::MouseScrollDown)) ++offset;
                if(key(EKeys::MouseScrollUp)) --offset;
            }
            offset=FMath::Clamp(offset,0,FMath::Max(0,count-rows));
            if(count>rows){
                ui.box(sx+sw-4,sy,4,sh,Rule,2);
                ui.box(sx+sw-4,sy+sh*offset/count,4,sh*rows/count,Mint,2);
            }
        };
        scroll(right,y+133,span,123,SettingsScroll,locals.Num(),3);
        ui.text(right+8,y+148,span*.42f,TEXT("Model"),Muted,Body);
        ui.text(right+span*.45f,y+148,span*.23f,TEXT("Est. VRAM"),Muted,Body);
        ui.text(right+span*.7f,y+148,span*.29f,TEXT("Fit"),Muted,Body);
        if(locals.IsEmpty()) ui.text(right+8,y+182,span-16,TEXT("No local models discovered"),Muted,Body);
        for(int i=SettingsScroll;i<FMath::Min(locals.Num(),SettingsScroll+3);i++){
            auto& id=locals[i];
            ModelFit fit(m,id);
            float top=y+163+30*(i-SettingsScroll);
            ui.box(right,top,span-6,1,Rule);
            ui.text(right+8,top+15,span*.45f-16,id,Paper,Body);
            ui.text(right+span*.45f,top+15,span*.24f,fit.Size,Paper,Body);
            ui.box(right+span*.7f,top+11,8,8,fit.Color,4);
            ui.text(right+span*.7f+14,top+15,span*.3f-20,fit.Status,fit.Color,Body);
            if(ui.over(right,top,span,30)){
                ui.hint=id;
                if(auto* info=m.Capacity.Find(id)) ui.hint+=TEXT("   ·   ")+info->Quant+TEXT("   ·   ")+fit.Size+TEXT("   ·   ")+fit.Status;
            }
        }
        ui.text(right,y+271,span,TEXT("One model at a time · file size + 8K cache allowance + runtime"),Muted,Secondary);
        if(ui.over(right,y+261,span,20)) ui.hint=TEXT("Assumes full GPU offload, 1 GiB FP16 cache (32 layers, 1024 KV channels) and 1 GiB runtime. Architecture and backend vary.");
        ui.box(x,y+293,width,1,Rule);
        ui.text(x,y+317,width-260,TEXT("Settler overrides"),Paper,14,true);
        button(x+width-244,y+304,112,TEXT("Reset selected"),EKeys::R);
        button(x+width-124,y+304,124,TEXT("Restore defaults"),EKeys::A);
        float table=y+340,row=FMath::Clamp((frame.foot-table-40)/8,30.f,44.f);
        int visible=FMath::Max(1,int((frame.foot-table-40)/row));
        scroll(x,table,width,frame.foot-table,SettingsOffset,Sim.size(),visible);
        float model=x+width*.22f,budget=x+width*.53f,status=x+width*.75f;
        ui.text(x+12,table+15,width*.2f,TEXT("Settler"),Muted,Body);
        ui.text(model,table+15,width*.28f,TEXT("Model"),Muted,Body);
        ui.text(budget,table+15,width*.2f,TEXT("Output budget"),Muted,Body);
        ui.text(status,table+15,width*.23f,TEXT("Effective choice"),Muted,Body);
        for(int i=SettingsOffset;i<FMath::Min(Sim.size(),SettingsOffset+visible);i++){
            float top=table+30+(i-SettingsOffset)*row,cy=top+row/2;
            if(Selected==i || ui.over(x,top,width,row)) ui.box(x,top,width-6,row,Field);
            ui.box(x,top,width-6,1,Rule);
            portrait(ui,x+10,cy-11,22,Sim.people[i]);
            ui.text(x+41,cy,width*.22f-49,str(Sim.people[i].fullName()),Paper,Body);
            if(ui.hit(x,top,width*.22f,row)) Selected=i;
            if(ui.selectField(model,cy-13,width*.27f,Control,modelName(m.Override[i]),TEXT("Choose settler model"))){
                Selected=i;
                command=EKeys::O;
            }
            if(i==Selected && ModelMenu==3){anchorX=model;anchorY=cy+15;}
            if(ui.button(budget,cy-13,width*.18f,Control,m.Budget[i]<0?TEXT("Inherited"):m.Budget[i]?TEXT("512"):TEXT("320"),false,TEXT("Cycle response tokens"))){
                Selected=i;
                command=EKeys::J;
            }
            auto id=m.effective(i);
            ui.text(status,cy,width*.25f-10,modelName(id),id.StartsWith(TEXT("ChatGPT / "))?Gold:Paper,Body);
        }
    } else if(DecisionTab==1){
        ui.heading(x,y+102,width,TEXT("INSTALLED MODELS ONLY"));
        button(x,y+134,174,TEXT("30 local   B"),EKeys::B);
        button(x+182,y+134,174,TEXT("30 Luna   3"),EKeys::Three);
        button(x+364,y+134,174,TEXT("6 Terra   6"),EKeys::Six);
        ui.text(x,y+190,width,TEXT("Select an installed model before applying a preset. Presets save the experiment and close settings."),Muted,Body);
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
        ui.heading(x+28,y+274,540,TEXT("GRAPHICS QUALITY"));
        bool changed=false;
        for(int j=0;j<4;j++) if(ui.button(x+28+j*137,y+301,132,34,Meadow::Levels[j].Name,Fidelity==j)){
            Fidelity=j; Graphics.Preset(j);
            EnvironmentEffects=Meadow::Effects[j];
            changed=true;
        }
        const auto& level=Meadow::Levels[Graphics.Resolution];
        ui.text(x+28,y+353,540,FString::Printf(TEXT("Scale %d%%    /    %s    /    Animation up to %d Hz"),level.Scale,
            level.AA==2?TEXT("Temporal AA"):TEXT("FXAA"),Meadow::Levels[Graphics.Geometry].FPS),Paper,12);
        const TCHAR* options[]={TEXT("Bounce light"),TEXT("Reflections"),TEXT("Dense plants"),TEXT("Shadows"),TEXT("Volumetric fog")};
        for(int j=0;j<5;j++){
            int flag=1<<j;
            bool enabled=(EnvironmentEffects&flag)!=0;
            FString label=FString(options[j])+(enabled?TEXT("  On"):TEXT("  Off"));
            if(ui.button(x+28+j%3*182,y+378+j/3*40,177,34,label,enabled)){
                EnvironmentEffects^=flag;
                changed=true;
            }
        }
        int column=0;
        Graphics.Each([&](const TCHAR* name,int& value){
            FString caption=FString(name)+TEXT(" ")+Meadow::Levels[value].Name;
            if(ui.button(x+28+column++*109,y+465,106,34,caption,false,TEXT("Cycle quality independently"))){
                value=(value+1)%4;
                changed=true;
            }
        });
        if(changed){
            Graphics.Each([](const TCHAR* name,int value){
                GConfig->SetInt(TEXT("Genisis.Display"),name,value,GGameUserSettingsIni);
            });
            ApplyFidelity();
            GConfig->SetInt(TEXT("Genisis.Display"),TEXT("Fidelity"),Fidelity,GGameUserSettingsIni);
            GConfig->SetInt(TEXT("Genisis.Display"),TEXT("EnvironmentEffects"),EnvironmentEffects,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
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
    if(picking){PickModel(anchorX,anchorY);return;}
    ui.tooltip();
    if(key(EKeys::LeftBracket)) Selected=(Selected+Sim.size()-1)%Sim.size();
    if(key(EKeys::RightBracket)) Selected=(Selected+1)%Sim.size();
    if(key(EKeys::LeftBracket)||key(EKeys::RightBracket)) SettingsOffset=Selected;
    if(!Rate || Setup){
        if(key(EKeys::L) && !m.ForcedOffline){
            m.invalidate(Sim);
            m.Locked=!m.Locked;
            m.Status=m.Locked?TEXT("Offline lock active"):TEXT("Unlocked / M to connect");
        }
        if(key(EKeys::M)) m.scan(true,true);
        if(Setup && !m.Locked && !m.ForcedOffline && (key(EKeys::B)||key(EKeys::Three)||key(EKeys::Six))){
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
        if(!m.ForcedOffline && (key(EKeys::G)||key(EKeys::O))){ DecisionTab=0;SettingsOffset=Selected;ModelCursor=-1;
            ModelMenu=key(EKeys::G)?2:3;ModelOffset=0;return;
        }
        if(key(EKeys::J)||key(EKeys::A)||key(EKeys::R)||key(EKeys::S)||key(EKeys::E)||key(EKeys::F7)){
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
                m.settings(false,Setup);
                if(Setup && m.PresetSize) Count=m.PresetSize;
            }
            if(Setup) m.Pinned.Empty();
        }
        if(key(EKeys::F6)){m.PresetSize=Sim.size();m.settings(true);}
    }

}
