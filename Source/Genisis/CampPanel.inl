void AStormView::PickModel(float x,float y){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto& m=Camp().Minds;
    TArray<FString> options=m.Models;
    options.Insert(FString(),0);
    if(ModelMenu==3) options.Insert(FString(TEXT("*")),0);
    if(m.Pending.IsValid() && m.Active<0){
        ui.panel(x,y,300,46);
        ui.text(x+14,y+23,272,TEXT("Finding available models ..."),Mint,11,true);
        if(ui.click || GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::Escape)) ModelMenu=0;
        ModelCursor=-1;
        return;
    }
    TArray<FString> labels=options;
    for(auto& id:labels){
        if(id.IsEmpty()) id=TEXT("Offline rules");
        else if(id==TEXT("*")) id=TEXT("Inherit global");
    }
    int selected=options.IndexOfByKey(ModelMenu==3?m.Override[Selected]:m.Global);
    int choice=ui.popup(x,y,labels,selected,ModelCursor,ModelOffset);
    if(choice==INDEX_NONE-1) return;
    if(options.IsValidIndex(choice)){
        m.invalidate(Camp().Sim);
        m.Locked=false;
        if(Camp().Setup) m.Pinned.Empty();
        if(ModelMenu==3) m.Override[Selected]=options[choice];
        else m.Global=options[choice];
        if(ModelMenu==1) m.Strict=false;
    }
    ModelMenu=0;
    ModelCursor=-1;
}
void AStormView::Recreate(){
    Camp().StopSpeech();Camp().Spoken=0;ModelMenu=0;
    auto& Sim=Camp().Sim;
    auto& Minds=Camp().Minds;
    auto& Seconds=Camp().Seconds;
    HelpOpen=Editing=Previewing=Panel=HiddenUI=false;
    VillageTab=0;InspectorSlide=LogSlide=0;LastMenu=-1;SpeedSlot=-1;
    Minds.invalidate(Sim);
    Minds.Pinned.Empty();
    Minds.Calls=Minds.Failed=Minds.Tokens=0;
    for(int i=0;i<30;i++){
        Minds.PerCalls[i]=Minds.PerFailures[i]=Minds.PerTokens[i]=0;
        Minds.ResponseTime[i]=0;
    }
    Listed=false;DeleteId.Empty();
    for(auto& icon:Icons) icon={};
    for(auto& flash:TrustFlash) flash={};
    DraggingMap=ManualCamera=false;
    ChatTab=ChatOffset=0;InConversation=false;
    Following=Chronicle=SettingsPage=false;
    Page=0;Filter=-1;
    Offset=DayOffset=0;
    if(Grove) Grove->Destroy();
    Grove=nullptr;
    Selected=0;
    Partner=Sim.size()>1?1:0;
    Focus={};
    Zoom=Desired=12;
    Seconds=0;
    Inspect=false;
}


void AStormView::NewCamp(){
    auto& state=Camp();
    auto& s=state.Sim;
    WorldSeed=s.seed;Region=PreviousRegion=s.biome;Count=s.size();EqualRoster=s.equal;
    s=Storm(WorldSeed,false,Count,s.biome,EqualRoster);
    // A previous world's online provider must never start on a fresh roster by accident.
    if(state.Minds.Global.StartsWith(TEXT("ChatGPT / "))) state.Minds.Global.Empty();
    for(auto& id:state.Minds.Override) if(id.StartsWith(TEXT("ChatGPT / "))) id=TEXT("*");
    state.Setup=true;state.Rate=0;state.Message=Clearing::VillageFiles::definitions(s);
    Recreate();
}

void AStormView::WeatherInput(FKey key){
    auto& state=Camp();
    auto& s=state.Sim;
    state.Minds.invalidate(s);
    if(key==EKeys::T) s.stormNow();
    if(key==EKeys::I) s.intensity=s.intensity>=1?.35:std::min(1.,s.intensity+.35);
    if(key==EKeys::C){
        s.weather=Clearing::Climate((s.weather+1)%4);
        if(!state.Setup){s.start=s.time;s.end=s.time+240;}
    }
}

void AStormView::Observer(float width,float height,bool gate){
    using namespace Clearing;
    using namespace CampUI;
    auto& state=Camp();
    auto& Sim=state.Sim;
    auto& Minds=state.Minds;
    auto& Rate=state.Rate;
    auto& Setup=state.Setup;
    auto& Message=state.Message;
    Sheet ui(*this,Canvas);
    bool picking=ModelMenu!=0;
    if(picking) ui.click=false;
    FKey command;
    auto key=[&](FKey button){return !picking && (command==button || GetOwningPlayerController()->WasInputKeyJustPressed(button));};
    if(key(EKeys::F8) || (SettingsPage && key(EKeys::Escape))){
        SettingsPage=!SettingsPage;
        if(!Setup && SettingsPage) Rate=0;
    } else if(!Setup && key(EKeys::Escape)){Panel=false;return;}
    if(Setup) Preview();
    int menu=SettingsPage?6:VillageTab+(Setup?0:3);
    if(menu!=LastMenu){LastMenu=menu;MenuSlide=0;}
    slide(MenuSlide,true,UIDelta);
    if(SettingsPage){Experiment(width,height);return;}
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
    Partner%=Sim.size();
    if(Partner==Selected) Partner=(Partner+1)%Sim.size();
    auto& actor=Sim.people[Selected];
    const TCHAR* biomes[]={TEXT("Woodland"),TEXT("Rocky upland"),TEXT("Wetland")};
    const TCHAR* forecasts[]={TEXT("Clear"),TEXT("Rain"),TEXT("Wind"),TEXT("Cold")};
    auto frame=ui.workspace();
    float x=Setup?frame.x:20.f,y=(ui.h-644)/2;
    float base=y+166+12*(1-ease(MenuSlide));
    const TCHAR* tabs[]={Setup?TEXT("World"):TEXT("Overview"),Setup?TEXT("Roster"):TEXT("People"),TEXT("Saves")};
    int tab=VillageTab;
    if(Setup){
        ui.panel(x,frame.y,frame.w,frame.body-frame.y);
        ui.emblem(x+20,frame.y+10);
        ui.text(x+72,frame.y+27,142,TEXT("G E N I S I S"),Paper,Body,true);
        tab=ui.tabs(x+220,frame.y+8,394,tabs,VillageTab,VillageCursor,UIDelta);
        ui.panel(x,frame.body,446,frame.foot-frame.body);
        ui.text(x+26,frame.body+32,394,tab==0?TEXT("New clearing"):tabs[tab],Paper,15,true);
        base=frame.body+60;
    } else {
        ui.panel(x,y,446,644);
        ui.emblem(x+26,y+22);
        ui.heading(x+76,y+39,282,TEXT("G E N I S I S     /     FIRST STORM"));
        if(ui.close(x+394,y+24)){Panel=false;return;}
        ui.text(x+26,y+85,389,TEXT("Village"),Paper,19,true);
        tab=ui.tabs(x+26,y+117,394,tabs,VillageTab,VillageCursor,UIDelta);
    }
    if(Setup && tab==1 && tab!=VillageTab) RosterExpanded=true;
    if(tab!=VillageTab){Listed=false;DeleteId.Empty();VillageTab=tab;Editing=false;}
    const TCHAR* labels[]={TEXT("Name"),TEXT("Sex"),TEXT("Appearance"),TEXT("Strength"),TEXT("Dexterity"),
        TEXT("Endurance"),TEXT("Skill"),TEXT("Sharing"),TEXT("Sociability"),TEXT("Forgiveness"),
        TEXT("Colour preference"),TEXT("Roof"),TEXT("Wall"),TEXT("Floor"),TEXT("Trim")};
    auto action=[&](float left,float top,float span,const FString& text,FKey k,bool active=false){
        FString detail=text;
        if(k==EKeys::Equals) detail=TEXT("Add settler");
        if(k==EKeys::Hyphen) detail=TEXT("Remove settler");
        if(k==EKeys::One || k==EKeys::Two || k==EKeys::Three) detail=TEXT("Set settler count to ")+text;
        if(k==EKeys::Comma || k==EKeys::Period)
            detail=FString(k==EKeys::Comma?TEXT("Decrease "):TEXT("Increase "))+labels[EditorRow];
        if(ui.button(x+left,base+top,span,36,text,active,detail)) command=k;
    };
    auto option=[&](float top,const TCHAR* title,const FString& value,FKey k){
        ui.text(x+28,base+top+18,158,title,Muted,Body);
        if(ui.selectField(x+190,base+top,230,36,value,FString(TEXT("Change "))+title)) command=k;
    };
    auto trait=[](double n){return number(FMath::Clamp(FMath::RoundToInt(n*99),0,99));};
    FString values[]={str(actor.name),actor.female?TEXT("Female"):TEXT("Male"),number(actor.style+1),
        number(actor.strength),number(actor.dexterity),number(actor.stamina),number(actor.skill),trait(actor.giving),
        trait(actor.social),trait(actor.forgive),trait((actor.colour+1)*.5),number(actor.styleRoof+1),
        number(actor.styleWall+1),number(actor.styleFloor+1),number(actor.styleTrim+1)};
    if((VillageTab==0 || VillageTab==1) && Setup){
        ui.heading(x+28,base+18,160,TEXT("LANDSCAPE"));
        for(int i=0;i<3;i++){
            if(ui.button(x+26+133*i,base+39,127,38,biomes[i],Region==i)){
                Region=i;PreviousRegion=-1;
            }
        }
        ui.text(x+28,base+105,242,Region==3?FString(TEXT("Roll   /   "))+biomes[Sim.biome]:FString::Printf(TEXT("Seed  %u"),Sim.seed),Paper,12,true);
        action(269,87,151,TEXT("New seed"),EKeys::R);
        ui.box(x+26,base+139,394,1,Rule);
        ui.heading(x+28,base+165,200,TEXT("SETTLERS"));
        action(26,186,60,TEXT("1"),EKeys::One,Count==1);
        action(92,186,60,TEXT("8"),EKeys::Two,Count==8);
        action(158,186,60,TEXT("30"),EKeys::Three,Count==30);
        action(269,186,41,TEXT("-"),EKeys::Hyphen);
        ui.text(x+310,base+204,69,number(Count),Paper,14,true,1);
        action(379,186,41,TEXT("+"),EKeys::Equals);
        if(!Minds.ForcedOffline){
            if(ui.button(x+26,base+225,122,34,TEXT("Refresh models"),false,TEXT("Refresh models"))){
                Minds.Locked=false;Minds.scan(true,true);
            }
            FString current=Minds.Locked || Minds.Global.IsEmpty()?FString(TEXT("Offline rules")):Minds.Global;
            if(ui.selectField(x+154,base+225,266,34,current,TEXT("Choose world model"))){ModelMenu=1;ModelOffset=0;}
            if(Message.IsEmpty() && (Minds.Pending.IsValid() || !Minds.Locked)) ui.text(x+28,base+383,392,
                current.StartsWith(TEXT("ChatGPT / "))?TEXT("Online   /   Sends personal game context and uses plan quota"):Minds.Status,Gold,10);
        }
        option(261,TEXT("Weather"),forecasts[Sim.weather],EKeys::C);
        option(298,TEXT("Intensity"),percent(Sim.intensity),EKeys::I);
        option(335,TEXT("Starting stats"),Sim.equal?TEXT("Equal ranges"):TEXT("Varied ranges"),EKeys::E);
    } else if(VillageTab==0){
        ui.heading(x+28,base+19,394,FString(biomes[Sim.biome]).ToUpper()+FString::Printf(TEXT("    /    SEED %u"),Sim.seed));
        ui.text(x+28,base+55,396,FString::Printf(TEXT("%d settlers    /    %d shelters"),Sim.size(),Sim.roofs()),Paper,15,true);
        ui.pair(x+28,base+104,388,TEXT("Time"),FString::Printf(TEXT("Day %d    %s"),Sim.time/720+1,*stamp(Sim.time)));
        ui.pair(x+28,base+141,388,TEXT("Conditions"),climate(Sim));
        int next=Sim.active()?Sim.end:Sim.time<Sim.start?Sim.start:Sim.end+181;
        ui.pair(x+28,base+178,388,TEXT("Next change"),number(next-Sim.time)+TEXT(" s"));
        ui.pair(x+28,base+215,388,TEXT("Mud"),percent(Sim.mud));
        ui.box(x+26,base+243,394,1,Rule);
        ui.heading(x+28,base+268,330,TEXT("WEATHER CONTROLS"));
        action(26,291,190,TEXT("Start storm   T"),EKeys::T);
        action(225,291,195,TEXT("Cycle weather   C"),EKeys::C);
        option(337,TEXT("Intensity"),percent(Sim.intensity),EKeys::I);
    } else if(VillageTab==2){
        ui.heading(x+28,base+22,370,TEXT("SAVED WORLDS"));
        action(26,48,394,TEXT("Load manual save     F9"),EKeys::F9);
        action(26,94,394,TEXT("Load last autosave     F10"),EKeys::F10);
        if(!Setup) action(26,140,394,TEXT("Save this camp     F5"),EKeys::F5);
        ui.box(x+26,base+196,394,1,Rule);
        if(Setup){
            if(!Listed && !state.Saving.IsValid() && !state.QueuedSave.IsSet()){
                SavedWorlds=VillageFiles::worlds();
                Listed=true;WorldIndex=0;
            }
            if(Listed && SavedWorlds.Num()){
                if(ui.button(x+26,base+141,40,36,TEXT("<"))){WorldIndex=(WorldIndex+SavedWorlds.Num()-1)%SavedWorlds.Num();DeleteId.Empty();}
                if(ui.button(x+380,base+141,40,36,TEXT(">"))){WorldIndex=(WorldIndex+1)%SavedWorlds.Num();DeleteId.Empty();}
                auto id=SavedWorlds[WorldIndex];
                ui.text(x+72,base+159,302,number(WorldIndex+1)+TEXT(" / ")+number(SavedWorlds.Num())+TEXT("   ")+id.Left(12),Mint,12,true,1);
                if(ui.button(x+26,base+311,394,38,DeleteId==id?TEXT("Permanently erase ")+id.Left(12)+TEXT(" ? Click again"):TEXT("Delete selected world and all saves"))){
                    if(DeleteId==id){
                        Message=VillageFiles::eraseWorld(id)?TEXT("World deleted"):TEXT("Deletion incomplete");
                        Listed=false;DeleteId.Empty();return;
                    }
                    DeleteId=id;
                }
            } else ui.text(x+26,base+160,390,Listed?TEXT("No saved worlds"):TEXT("Finishing save..."),Muted);
            ui.heading(x+28,base+226,370,TEXT("ROSTER AND WEATHER"));
            action(26,252,190,TEXT("Save preset   F6"),EKeys::F6);
            action(225,252,195,TEXT("Load preset   F7"),EKeys::F7);
        } else {
            action(26,228,394,TEXT("New clearing     N"),EKeys::N);
            ui.text(x+28,base+300,390,TEXT("Save before leaving to keep recent progress."),Muted,11);
        }
    } else {
        action(26,0,40,TEXT("<"),EKeys::LeftBracket);
        ui.text(x+70,base+18,306,who(actor),Paper,16,true,1);
        action(380,0,40,TEXT(">"),EKeys::RightBracket);
        if(!Setup && !Rate && Editing){
            const TCHAR* sections[]={TEXT("Profile"),TEXT("Traits"),TEXT("Home")};
            for(int j=0;j<3;j++) if(ui.button(x+26+133*j,base+51,127,33,sections[j],EditorRow/5==j)) EditorRow=j*5;
            for(int j=0;j<5;j++){
                int k=5*(EditorRow/5)+j;
                float ty=base+98+43*j;
                if(ui.hit(x+27,ty,392,36)) EditorRow=k;
                ui.text(x+28,ty+18,172,labels[k],EditorRow==k?Mint:Paper,11,true);
                ui.text(x+246,ty+18,125,values[k],actor.locked?Muted:Paper,12,true,1);
                if(!actor.locked){action(202,ty-base,39,TEXT("-"),EKeys::Comma);action(381,ty-base,39,TEXT("+"),EKeys::Period);}
            }
            action(26,326,126,actor.locked?TEXT("Unlock   L"):TEXT("Lock   L"),EKeys::L,actor.locked);
            if(!actor.locked) action(159,326,126,TEXT("Reroll   V"),EKeys::V);
            if(!Setup) action(292,326,128,TEXT("Done   F4"),EKeys::F4);
        } else {
            ui.text(x+28,base+62,390,task(actor),Mint,14,true);
            ui.text(x+28,base+92,390,str(actor.reason),Muted,12);
            if(Sim.size()>1){
                option(120,TEXT("Partner"),who(Sim.people[Partner]),EKeys::Tab);
                auto& link=actor.ties[Partner];
                ui.text(x+28,base+184,394,FString::Printf(TEXT("Trust %d    Thanks %d    Anger %d"),bond(link.trust+.5),bond(link.thanks),bond(link.anger)),Muted,11);
                action(26,206,127,TEXT("Teach   Y"),EKeys::Y);action(159,206,127,TEXT("Design   J"),EKeys::J);
                action(292,206,128,TEXT("Food   G"),EKeys::G);
                action(26,251,127,TEXT("Invite   O"),EKeys::O);action(159,251,127,TEXT("Apologize   A"),EKeys::A);
                action(292,251,128,TEXT("Camp   P"),EKeys::P);
            }
            action(26,323,127,TEXT("Focus   F"),EKeys::F);
            action(159,323,127,TEXT("Interrupt   X"),EKeys::X);
            if(!Rate) action(292,323,128,TEXT("Edit   F4"),EKeys::F4);
            else action(292,323,128,TEXT("Pause"),EKeys::SpaceBar);
        }
        // The entire roster is accessible only when requested.
        float rx=x+462;
        int first=Selected/10*10;
        ui.panel(rx,y+60,260,540);
        ui.heading(rx+19,y+91,218,TEXT("SETTLERS     /     ")+number(Sim.size()));
        for(int j=first;j<FMath::Min(first+10,Sim.size());j++){
            auto& member=Sim.people[j];
            if(ui.button(rx+16,y+119+(j-first)*41,228,36,who(member)+(member.locked?TEXT("   *"):TEXT("")),j==Selected)) Selected=j;
        }
        if(ui.button(rx+16,y+544,107,34,TEXT("Previous"))) Selected=first?first-10:(Sim.size()-1)/10*10;
        if(ui.button(rx+131,y+544,113,34,TEXT("Next"))) Selected=first+10<Sim.size()?first+10:0;
    }
    if(Setup){
        float rx=x+462;
        y=frame.body;
        ui.panel(rx,y,frame.w-462,frame.foot-y);
        ui.heading(rx+24,y+34,230,TEXT("ROSTER    /    ")+number(Sim.size()));
        bool showDetails=RosterExpanded;
        int first=Selected/9*9;
        if(showDetails){
        if(ui.button(rx+276,y+17,62,34,TEXT("<"))) Selected=first?first-9:(Sim.size()-1)/9*9;
        ui.text(rx+339,y+34,72,number(first/9+1)+TEXT(" / ")+number((Sim.size()+8)/9),Paper,12,true,1);
        if(ui.button(rx+412,y+17,62,34,TEXT(">"))) Selected=first+9<Sim.size()?first+9:0;
        }
        if(ui.button(rx+482,y+17,114,34,RosterExpanded?TEXT("Collapse"):TEXT("Expand"))) RosterExpanded=!RosterExpanded;
        if(showDetails) for(int j=first;j<FMath::Min(first+9,Sim.size());j++){
            auto& member=Sim.people[j];
            float left=rx+24+(j-first)%3*193,top=y+66+(j-first)/3*46;
            if(ui.button(left,top,186,40,who(member),j==Selected)){
                RosterExpanded=j!=Selected || !RosterExpanded;
                Selected=j;
            }
        }
        if(showDetails){
            auto& resident=Sim.people[Selected];
            ui.heading(rx+24,y+231,220,who(resident));
            if(ui.button(rx+274,y+214,150,34,TEXT("Edit SOUL.md"))) Message=VillageFiles::setupSoul(Sim,Selected,true);
            if(ui.button(rx+432,y+214,164,34,TEXT("Apply saved file"))){
                Message=VillageFiles::setupSoul(Sim,Selected,false);
                if(Message.IsEmpty()) Message=TEXT("SOUL.md applied");
            }
            for(int k=0;k<15;k++){
                float sx=rx+24+(k/5)*193,sy=y+312+(k%5)*48;
                ui.text(sx,sy+8,183,labels[k],EditorRow==k?Mint:Muted,10,true);
                ui.text(sx+34,sy+30,116,values[k],Paper,12,true,1);
                if(!resident.locked){
                    if(ui.button(sx,sy+17,32,27,TEXT("-"),false,FString(TEXT("Decrease "))+labels[k])){EditorRow=k;command=EKeys::Comma;}
                    if(ui.button(sx+152,sy+17,32,27,TEXT("+"),false,FString(TEXT("Increase "))+labels[k])){EditorRow=k;command=EKeys::Period;}
                }
            }
            if(ui.button(rx+24,y+570,180,44,resident.locked?TEXT("Unlock   L"):TEXT("Lock   L"))) command=EKeys::L;
            if(!resident.locked && ui.button(rx+216,y+570,180,44,TEXT("Reroll   V"))) command=EKeys::V;
            ui.text(rx+405,y+592,191,TEXT("Starting cap   /   ")+number(Identity::startingMax),Muted,11,true,1);
            FString model=Minds.Override[Selected];
            if(model==TEXT("*")) model=TEXT("Default   /   ")+(Minds.Global.IsEmpty()?FString(TEXT("Offline rules")):Minds.Global);
            if(model.IsEmpty() || Minds.ForcedOffline) model=TEXT("Offline rules");
            if(ui.selectField(rx+24,y+260,572,38,TEXT("Model     ")+model,TEXT("Choose settler model")) && !Minds.ForcedOffline){
                ModelMenu=3;ModelOffset=0;
            }
        } else {
            int columns=Sim.size()>15?2:1;
            float widthPerColumn=576.f/columns;
            for(int j=0;j<Sim.size();j++){
                float top=y+64+(j%15)*37,left=rx+22+(j/15)*widthPerColumn;
                auto model=Minds.effective(j);
                if(model.IsEmpty() || Minds.ForcedOffline) model=TEXT("Offline rules");
                auto name=TEXT("+   ")+who(Sim.people[j]);
                if(ui.button(left,top,widthPerColumn-5,33,columns==1?name+TEXT("       /       ")+model:name,
                             Selected==j,model)){
                    Selected=j;RosterExpanded=true;
                }
            }
        }
    }
    auto status=Message.IsEmpty() && Setup && VillageTab==0?str(Sim.regeneration):Message;
    if(!status.IsEmpty() && !(Setup && VillageTab==0 && !Minds.Locked && Message.IsEmpty())) ui.text(x+27,base+394,392,status,Gold,10);
    if(Setup){
        ui.panel(x,frame.foot,frame.w,72);
        if(ui.button(x+frame.w-226,frame.foot+18,200,36,TEXT("Start simulation"),true,TEXT("Start simulation   ·   Enter"))) command=EKeys::Enter;
        if(ui.button(x+26,frame.foot+18,187,36,TEXT("Classic demo"),false,TEXT("Eight settlers   ·   D"))) command=EKeys::D;
    } else {
        if(ui.button(x+26,y+592,200,38,TEXT("Return   /   F2"),true)){Panel=false;return;}
        if(ui.button(x+233,y+592,187,38,TEXT("Inspect settler"))){Panel=false;Inspect=true;Page=0;return;}
    }
    float right=Setup?frame.x+frame.w:ui.w;
    float toolsY=Setup?frame.y:20;
    if(!Setup) ui.panel(right-220,toolsY,200,56);
    if(ui.button(right-211,toolsY+9,182,36,TEXT("Settings    F8"))){
        SettingsPage=true;Rate=0;Minds.StepRequested=false;return;
    }
    if(Setup && ui.button(right-414,toolsY+9,182,36,TEXT("Exit game"))){
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);return;
    }
    if(picking){PickModel(ModelMenu==3?x+486:x+154,ModelMenu==3?y+298:base+259);return;}
    ui.tooltip();

    if(!Setup){
        if(command==EKeys::SpaceBar) Rate=0;
        if(command==EKeys::F5) SaveCamp(false);
        if(command==EKeys::F9 || command==EKeys::F10) LoadCamp(command==EKeys::F10);
        if(command==EKeys::N){NewCamp();return;}
        if(command==EKeys::T || command==EKeys::C || command==EKeys::I) WeatherInput(command);
    }
    if(Setup){
        if(key(EKeys::One)) Count=1;
        if(key(EKeys::Two)) Count=8;
        if(key(EKeys::Three)) Count=30;
        if(key(EKeys::Add)||key(EKeys::Equals)) Count=FMath::Min(30,Count+1);
        if(key(EKeys::Subtract)||key(EKeys::Hyphen)) Count=FMath::Max(1,Count-1);
        if(key(EKeys::B)) Region=(Region+1)%4;
        if(key(EKeys::E)) EqualRoster=!EqualRoster;
        if(key(EKeys::R)) WorldSeed=FMath::Rand();
        if(key(EKeys::Left)) WorldSeed--;
        if(key(EKeys::Right)) WorldSeed++;
        if(Sim.size()!=Count || Sim.seed!=WorldSeed || Sim.equal!=EqualRoster || Region!=PreviousRegion || Sim.legacy){
            Storm next(WorldSeed,false,Count,Biome(Region),EqualRoster);
            for(int j=0;j<std::min(Sim.size(),Count);j++){
                if(!Sim.people[j].locked) continue;
                static_cast<Identity&>(next.people[j])=Sim.people[j];
                next.people[j].social=Sim.people[j].social;
            }
            next.uniqueNames();
            Sim=std::move(next);
            Previewing=false;
            Message=VillageFiles::definitions(Sim);
            PreviousRegion=Region;
        }
        if(key(EKeys::F6)){
            Message=VillageFiles::preset(Sim,true)?TEXT("Roster saved"):TEXT("Could not save roster");
        }
        if(key(EKeys::F7)){
            if(!VillageFiles::preset(Sim,false)){Message=TEXT("Preset missing or incompatible");return;}
            Previewing=false;
            Count=Sim.size();Region=PreviousRegion=Sim.biome;WorldSeed=Sim.seed;EqualRoster=Sim.equal;
            Message=VillageFiles::definitions(Sim);
        }
        if(key(EKeys::F9)||key(EKeys::F10)){
            if(VillageTab==2 && Listed && SavedWorlds.IsValidIndex(WorldIndex)) state.LoadId=SavedWorlds[WorldIndex];
            LoadCamp(key(EKeys::F10));return;
        }
        if(key(EKeys::C)) WeatherInput(EKeys::C);
        if(key(EKeys::I)) WeatherInput(EKeys::I);
        if(key(EKeys::Enter)||key(EKeys::D)){
            if(key(EKeys::D)) Sim=Storm();
            Message=VillageFiles::definitions(Sim);
            if(!Message.IsEmpty()) return;
            if(!Sim.legacy) for(int i=0;i<Sim.size();i++){
                Message=VillageFiles::setupSoul(Sim,i,false);
                if(!Message.IsEmpty()){Selected=i;return;}
            }
            for(auto& actorNew:Sim.people){
                actorNew.limitStartingStats();
                actorNew.assignVoice(FGuid::NewGuid().A);
            }
            if(!Sim.legacy) Sim.settle();
            Setup=false;Panel=false;Recreate();Rate=1;return;
        }
    }
    if(key(EKeys::LeftBracket)) Selected=(Selected+Sim.size()-1)%Sim.size();
    if(key(EKeys::RightBracket)) Selected=(Selected+1)%Sim.size();
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
    Partner=Partner%Sim.size();
    if(key(EKeys::Tab)) Partner=(Partner+1)%Sim.size();
    if(Partner==Selected) Partner=(Partner+1)%Sim.size();
    auto& p=Sim.people[Selected];
    const auto priorProfile=Setup && !p.locked && (key(EKeys::Comma)||key(EKeys::Period)||key(EKeys::V))?VillageFiles::generatedSoul(p):std::string{};

    if(!Setup && !Rate && key(EKeys::F4)){Editing=!Editing;VillageTab=1;}
    if(key(EKeys::LeftBracket)||key(EKeys::RightBracket)||key(EKeys::Down)||key(EKeys::Up)) VillageTab=1;
    bool editable=(Setup||(Rate==0&&Editing))&&!p.locked;
    if((Setup||Rate==0)&&key(EKeys::L)) p.locked=!p.locked;
    if(editable){
        if(!Setup && (key(EKeys::V)||key(EKeys::Comma)||key(EKeys::Period))) Minds.invalidate(Sim);
        auto old=p.style;
        if(key(EKeys::V)){
            ++p.rolls;
            p.randomize(Sim.seed,Selected,Sim.equal);
            Sim.uniqueNames(Selected);
            p.social=p.giving;
            Sim.note(Selected,"rerolled personal traits");
        }
        if(key(EKeys::Up)) EditorRow=(EditorRow+14)%15;
        if(key(EKeys::Down)) EditorRow=(EditorRow+1)%15;
        int direction=int(key(EKeys::Period))-int(key(EKeys::Comma));
        if(direction){
            if(EditorRow==0){
                Sim.changeName(Selected,direction);
            }
            if(EditorRow==1){p.female=!p.female;p.assignVoice(p.voiceId);p.style^=1;Sim.changeName(Selected);}
            if(EditorRow==2) p.style=(p.style+8+direction*2)%8;
            if(EditorRow>=3 && EditorRow<=6){
                int* stats[]={&p.strength,&p.dexterity,&p.stamina,&p.skill};
                auto& n=*stats[EditorRow-3];
                n=FMath::Clamp(n+direction,0,Setup?Identity::startingMax:99);
            }
            if(EditorRow>=7 && EditorRow<=10){
                double* traits[]={&p.giving,&p.social,&p.forgive,&p.colour};
                auto& n=*traits[EditorRow-7];
                bool hue=EditorRow==10;
                int value=FMath::RoundToInt((hue?(n+1)*.5:n)*99);
                n=FMath::Clamp(value+direction,0,99)/99.;
                if(hue) n=n*2-1;
            }
            int* styles[]={&p.styleRoof,&p.styleWall,&p.styleFloor,&p.styleTrim};
            if(EditorRow>=11){
                int& variant=*styles[EditorRow-11];
                variant=(variant+3+direction)%3;
                if(Grove) Grove->Refresh(Selected);
            }
            const std::string edit="observer edit / field "+std::to_string(EditorRow);
            Sim.note(Selected,edit);
            if(!Setup) Sim.logEvent(Selected,Storm::Strategy,edit);
        }
        if(old!=p.style && Grove){
            Grove->Destroy();Grove=nullptr;
        }
    }

    if(!priorProfile.empty()){
        Message=VillageFiles::syncSoul(Sim,Selected,priorProfile);
    }
    if(!Setup && !(Editing && !Rate)){
        if(key(EKeys::F)){Focus=p.pos;Following=false;}
        if(key(EKeys::X)) Sim.cancelJob(Selected);
        if(Selected!=Partner){
            if(key(EKeys::G)||key(EKeys::U)) Message=Sim.interact(Partner,Selected,Gift)?TEXT("Food given"):TEXT("Needs nearby food, space and consent");
            if(key(EKeys::Y)){
                bool started=false;
                for(int k=Rope;k<Footings;k++) if(Sim.beginLesson(Selected,Partner,k)){started=true;break;}
                Message=started?TEXT("Lesson accepted"):TEXT("Needs a willing learner with materials nearby");
            }
            if(key(EKeys::J)) Message=Sim.design(Selected,Partner)?TEXT("Joint design started"):TEXT("Needs joiner, mason, stone and proximity");
            if(key(EKeys::A)) Message=Sim.interact(Partner,Selected,Sorry)?TEXT("Apology considered"):TEXT("No nearby unresolved breach");
            if(key(EKeys::O)) Sim.interact(Partner,Selected,Invite);
            if(key(EKeys::P)) Message=Sim.interact(Partner,Selected,Clearing::Camp)?TEXT("Proposal recorded"):TEXT("Partner must be nearby");
        }
    }
    if(gate && Sim.time>165 && !GatePicture){
        GatePicture=true;
        FScreenshotRequest::RequestScreenshot(TEXT("VillageCheck.png"),false,false);
    }
}
