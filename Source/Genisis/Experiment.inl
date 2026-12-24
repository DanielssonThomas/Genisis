// The observer is the only consumer of aggregate activity and the chronicle.
void AStormView::Experiment(float w,float h){
    auto key=[&](FKey button){return GetOwningPlayerController()->WasInputKeyJustPressed(button);};
    auto& m=Minds;
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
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
    FLinearColor mint(.36,.86,.65),gold(1,.64,.21);
    DrawRect(FLinearColor(.012,.036,.042),12,12,w-24,h-24);
    float y=35;
    auto line=[&](FString value,FLinearColor ink=FLinearColor::White){
        DrawText(value,ink,38,y,GEngine->GetSmallFont(),1.15);
        y+=27;
    };
    auto display=[](FString id){return id.IsEmpty()?FString(TEXT("Rules")):id==TEXT("*")?FString(TEXT("Inherit")):id;};
    line(TEXT("G E N I S I S     /     DECISIONS                                  F8 return"),mint);
    line(m.ForcedOffline?TEXT("Offline forced on command line"):Setup || !Rate?TEXT("L  Offline lock    /    M  Discover installed models"):TEXT("Pause with Space to change decisions"),gold);
    line(m.Locked?TEXT("LOCKED    /    rules for everyone"):TEXT("Local only    /    127.0.0.1:11434    /    cloud disabled"),mint);
    line(TEXT("G  Global    ")+display(m.Global).Left(50));
    line(FString::Printf(TEXT("[ ]  Person %02d    O override    %s    R reset"),Selected+1,*display(m.Override[Selected])));
    line(TEXT("A  Apply global to all     /     F6 save experiment     F7 load"));
    line(FString::Printf(TEXT("E  Budget %d   J person %s   /   reasoning effort unavailable"),m.Effort?160:96,m.Budget[Selected]<0?TEXT("inherit"):m.Budget[Selected]?TEXT("160"):TEXT("96")));
    line(m.Strict?TEXT("S  Strict   /   hold at decisions, retry errors"):TEXT("S  Continuous   /   rules after 12s or invalid reply"));
    line(FString(TEXT("Resident    "))+(m.Pinned.IsEmpty()?TEXT("one ID per run"):*m.Pinned),gold);
    line(TEXT("ChatGPT disabled   /   no OAuth registration or plan grant"));
    line(TEXT("Remote cap 0     Rate 0     Exhaustion blocked    Cloud off"));
    line(TEXT("B  30 local    3  30 Luna    6  6 Terra   /   installed IDs only"));
    line(TEXT("No off-PC data. Local: name, SOUL excerpt, observations, goals,"));
    line(TEXT("symptoms, inventory, skills, memories, nearby ties and actions."));
    line(m.Status.Left(70),gold);
    line(FString::Printf(TEXT("%d calls    %d errors    %d tokens    %.2fs last"),m.Calls,m.Failed,m.Tokens,m.Latency));
    line(FString::Printf(TEXT("Waiting %d    oldest %.1fs    local %d / %d strategic choices"),m.Blocked,m.Age,Sim.modelDecisions,Sim.decisions),mint);
    for(int i=0;i<Sim.size();i++){
        DrawText(FString::Printf(TEXT("%02d   %s  %s"),i+1,*display(m.effective(i)).Left(22),m.effective(i).IsEmpty()?TEXT(""):m.budgetFor(i)?TEXT("160"):TEXT("96")),
            Selected==i?gold:mint,625+(i/15)*260,82+(i%15)*26,GEngine->GetSmallFont(),1.1f);
    }
}

void AStormView::Details(float w,float h){
    using namespace Clearing;
    auto& p=Sim.people[Selected];
    float x=w-404,y=168;
    FLinearColor mint(.36,.86,.65),gold(1,.64,.21);
    DrawRect(FLinearColor(.012,.036,.042,.96),x,124,382,FMath::Min(474.f,h-138));
    auto text=[](const std::string& str){return FString(UTF8_TO_TCHAR(str.c_str()));};
    auto row=[&](FString msg,FLinearColor ink=FLinearColor::White){
        if(y<h-32) DrawText(msg.Left(49),ink,x+16,y,GEngine->GetSmallFont(),1.08);
        y+=23;
    };
    const TCHAR* titles[]={TEXT("Plan"),TEXT("Body"),TEXT("Pack"),TEXT("Bonds"),TEXT("Memory"),TEXT("Skills"),TEXT("Home"),TEXT("Model")};
    row(FString::Printf(TEXT("[ %02d  %s ]    %s    /    F  %s"),p.id,*text(p.name),Following?TEXT("Following"):TEXT("Free"),Following?TEXT("release"):TEXT("follow")),mint);
    row(TEXT("Tab next    [ ] switch    click a tab"),gold);
    auto pc=GetOwningPlayerController();
    float mx=0,my=0;
    pc->GetMousePosition(mx,my);
    if(pc->WasInputKeyJustPressed(EKeys::LeftMouseButton) && mx>=x && mx<x+380 && my>=124 && my<166) Page=int((mx-x)/95)+4*int(my>=145);
    for(int j=0;j<8;j++){
        float tx=x+95*(j%4),ty=124+(j/4)*21;
        if(j==Page) DrawRect(FLinearColor(.08,.27,.25),tx,ty,95,21);
        DrawText(titles[j],j==Page?mint:FLinearColor::White,tx+12,ty+1,GEngine->GetSmallFont(),1.08);
    }
    if(Page==0){
        row(text(p.goal),mint);
        row(text(p.reason));
        row(text(p.symptom),gold);
        row(TEXT("Latest   ")+text(p.last));
        row(FString::Printf(TEXT("Shelter   %d/6 poles    %d/180 work"),p.wood,p.work));
        row(FString::Printf(TEXT("Job   %ds left    /    Promise %d"),p.job.remaining,p.obligation));
    }
    if(Page==1){
        row(FString::Printf(TEXT("Strength %.0f to %.0f    injury -%d"),p.strength,p.effective(),p.injury));
        row(FString::Printf(TEXT("Dexterity %.0f    Endurance %.0f    Skill %.0f"),p.dexterity,p.stamina,p.skill));
        row(FString::Printf(TEXT("Thirst %.0f    Hunger %.0f    Fatigue %.0f"),100*p.thirst,100*p.hunger,100*p.tired));
        row(FString::Printf(TEXT("Wet %.0f    Cold %.0f    Mood %.0f"),100*p.wet,100*p.cold,p.mood*100));
        row(text(p.status),mint);
    }
    if(Page==2){
        row(FString::Printf(TEXT("%d hands used   %.1f kg   %.1f/%d L"),p.hands(),p.mass(),p.volume(),p.pack?15:4));
        row(FString::Printf(TEXT("Sticks %d    Stone %d    Fibre %d"),p.sticks,p.stone,p.fibre));
        row(FString::Printf(TEXT("Provisions %d    Timber %d    Solo risk %.0f%%"),p.provisions,p.load,p.risk(3,0,false)*100));
        row(p.pack?TEXT("Pack"):TEXT("Pockets"));if(p.tool) row(TEXT("Axe"));
    }
    if(Page==3){
        if(pc->WasInputKeyJustPressed(EKeys::Y)) Partner=(Partner+1)%Sim.size();
        Partner%=Sim.size();
        row(TEXT("Y  next bond    /    trust, thanks, anger"),mint);
        auto& link=p.ties[Partner];
        row(FString::Printf(TEXT("%02d  %s    %+.2f    %.2f    %.2f"),Partner+1,*text(Sim.people[Partner].name),link.trust,link.thanks,link.anger));
        for(auto id:link.evidence){
            auto& a=*Sim.fact(id);
            row(FString::Printf(TEXT("#%d    %ds    %d to %d    result %d"),id,a.started,a.from+1,a.to+1,a.outcome));
        }
    }
    if(Page==4) for(auto& fact:p.landmarks) if(!fact.empty()) row(text(fact),mint);
    if(Page==4) for(auto it=p.story.rbegin();it!=p.story.rend();it++) row(text(*it));
    if(Page==5){
        row(FString::Printf(TEXT("%d stands found    %d supply sites"),int(p.discovered.size()),int(p.known.count())));
        for(int k=0;k<TechniqueCount;k++) if(p.skills[k]||p.clues[k]){
            row(p.skills[k]?UTF8_TO_TCHAR(recipes[k].name):UTF8_TO_TCHAR(recipes[k].clue),p.skills[k]?mint:gold);
            if(p.trials[k]) row(FString::Printf(TEXT("Trials %d    Failed %d    Mentor %d"),p.trials[k],p.failures[k],p.teacher[k]+1));
        }
    }
    if(Page==6){
        row(Sim.place(Selected)<0?TEXT("Seeking shelter"):text(Sim.kit[Sim.people[Sim.place(Selected)].house].id),mint);
        row(FString::Printf(TEXT("Mood %.0f%%    Room time %ds"),p.mood*100,p.roomTime));
        row(FString::Printf(TEXT("Protection %.2f    Comfort %.2f"),p.protection,p.comfort));
        row(FString::Printf(TEXT("Crowding %.2f    Beauty %+.2f"),p.crowding,p.joy));
        row(FString::Printf(TEXT("Guest %d    Bed %d"),p.guest+1,p.bed+1));
    }
    if(Page==7){
        auto id=Minds.effective(Selected);
        row(id.IsEmpty()?TEXT("Rules"):id,mint);
        row(text(Sim.sourceLabel[Selected]),gold);
        auto reason=text(Sim.publicReason[Selected]);
        while(!reason.IsEmpty()){row(reason.Left(43));reason.RightChopInline(FMath::Min(43,reason.Len()));}
        row(FString::Printf(TEXT("Personal %d calls    %d errors    %d tokens"),Minds.PerCalls[Selected],Minds.PerFailures[Selected],Minds.PerTokens[Selected]));
        row(FString::Printf(TEXT("%.2fs last response for this settler"),Minds.ResponseTime[Selected]));
        row(FString::Printf(TEXT("Camp    %d calls   %d failed   %d tokens"),Minds.Calls,Minds.Failed,Minds.Tokens));
        row(FString::Printf(TEXT("%.2fs last    %d waiting    %.1fs oldest"),Minds.Latency,Minds.Blocked,Minds.Age));
        row(FString::Printf(TEXT("Local %d / %d    %.1f%% of plans"),Sim.modelDecisions,Sim.decisions,100.*Sim.modelDecisions/FMath::Max(1,Sim.decisions)),mint);
        row(Minds.Status,gold);
        row(Minds.Strict?TEXT("Strict / holds at decisions"):TEXT("Continuous / 12s timeout"));
    } else {
        row(TEXT("Decision   ")+text(Sim.sourceLabel[Selected]),gold);
        row(text(Sim.publicReason[Selected]));
    }
}
