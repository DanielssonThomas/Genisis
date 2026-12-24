// HUD implementation; the observer reads live state but all outcomes go through Storm.
void AStormView::Recreate(){
    Minds.invalidate(Sim);
    Minds.Pinned.Empty();
    Minds.Calls=Minds.Failed=Minds.Tokens=0;
    for(int i=0;i<30;i++){
        Minds.PerCalls[i]=Minds.PerFailures[i]=Minds.PerTokens[i]=0;
        Minds.ResponseTime[i]=0;
    }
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

void AStormView::Observer(float width,float height,bool gate){
    using namespace Clearing;
    auto* controller=GetOwningPlayerController();
    auto key=[&](FKey button){return controller->WasInputKeyJustPressed(button);};
    FLinearColor mint(.36,.86,.65),gold(1,.64,.21),paper(.87,.9,.82);
    DrawRect(FLinearColor(.012,.036,.042,Setup?1:.95),12,12,Setup?width-24:575,height-24);
    float line=28;
    auto row=[&](FString value,FLinearColor ink=FLinearColor::White){
        DrawText(value,ink,32,line,GEngine->GetSmallFont(),1.08f);
        line+=21;
    };
    auto narrow=[](const std::string& value){return FString(UTF8_TO_TCHAR(value.c_str()));};
    const TCHAR* biomes[]={TEXT("Woodland"),TEXT("Rocky upland"),TEXT("Wetland")};
    const TCHAR* forecasts[]={TEXT("Clear"),TEXT("Rain"),TEXT("Wind"),TEXT("Cold")};
    auto& world=Sim;
    if(key(EKeys::F8)){
        SettingsPage=!SettingsPage;
        if(!Setup && SettingsPage) Rate=0;
    }
    if(SettingsPage){
        Experiment(width,height);
        return;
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
            Sim=std::move(next);
            Message=VillageFiles::definitions(Sim);
            PreviousRegion=Region;
        }
        if(key(EKeys::F6)){
            VillageFiles::preset(Sim,true);
            Message=TEXT("Roster preset saved");
        }
        if(key(EKeys::F7)){
            VillageFiles::preset(Sim,false);
            Count=Sim.size();Region=PreviousRegion=Sim.biome;WorldSeed=Sim.seed;EqualRoster=Sim.equal;
            Message=VillageFiles::definitions(Sim);
        }
        if(key(EKeys::F9)||key(EKeys::F10)){
            FinishSave();
            Message=VillageFiles::load(Sim,key(EKeys::F10));
            if(Message==TEXT("Camp restored")){
                Setup=false;Panel=false;Recreate();Rate=0;return;
            }
        }
        if(key(EKeys::Enter)||key(EKeys::D)){
            if(key(EKeys::D)) Sim=Storm();
            Message=VillageFiles::definitions(Sim);
            if(!Message.IsEmpty()) return;
            Setup=false;Panel=false;Recreate();Rate=1;return;
        }
    }
    if(key(EKeys::LeftBracket)) Selected=(Selected+Sim.size()-1)%Sim.size();
    if(key(EKeys::RightBracket)) Selected=(Selected+1)%Sim.size();
    Selected=FMath::Clamp(Selected,0,Sim.size()-1);
    Partner=Partner%Sim.size();
    if(key(EKeys::Tab)) Partner=(Partner+1)%Sim.size();
    if(Partner==Selected) Partner=(Partner+1)%Sim.size();
    auto& p=world.people[Selected];
    auto& q=world.people[Partner];
    bool editable=(Setup||(Rate==0&&Editing))&&!p.locked;
    if((Setup||Rate==0)&&key(EKeys::L)) p.locked=!p.locked;
    if(editable){
        if(!Setup) Minds.invalidate(Sim);
        auto old=p.style;
        if(key(EKeys::V)){
            ++p.rolls;
            p.randomize(Sim.seed,Selected,Sim.equal);
            p.social=p.giving;
            Sim.note(Selected,"rerolled personal traits");
        }
        if(key(EKeys::Up)) EditorRow=(EditorRow+14)%15;
        if(key(EKeys::Down)) EditorRow=(EditorRow+1)%15;
        int direction=int(key(EKeys::Period))-int(key(EKeys::Comma));
        if(direction){
            if(EditorRow==0){
                const char* names[]={"Kim","Erik","Anna","Rowan","Sol","Mara","Iris","Oren","Oak","Noa"};
                p.name=names[(p.rolls++ + p.id)%10];
            }
            if(EditorRow==1){p.female=!p.female;p.style^=1;}
            if(EditorRow==2) p.style=(p.style+8+direction*2)%8;
            double* values[]={&p.strength,&p.dexterity,&p.stamina,&p.skill,&p.giving,&p.social,&p.forgive,&p.colour};
            if(EditorRow>=3 && EditorRow<=10){
                auto& n=*values[EditorRow-3];
                n=EditorRow<=6?FMath::Clamp(n+direction*5,0.,100.):FMath::Clamp(n+direction*.1,EditorRow==10?-1.:0.,1.);
            }
            int* styles[]={&p.styleRoof,&p.styleWall,&p.styleFloor,&p.styleTrim};
            if(EditorRow>=11){
                int& variant=*styles[EditorRow-11];
                variant=(variant+3+direction)%3;
                if(Grove) Grove->Refresh(Selected);
            }
            Sim.note(Selected,"observer edit / field "+std::to_string(EditorRow));
        }
        if(old!=p.style && !Setup && Grove){
            Grove->Destroy();Grove=nullptr;
        }
    }
    row(Setup?TEXT("G E N I S I S    /    NEW CLEARING"):TEXT("V I L L A G E    /    OBSERVER     F2 close"),mint);
    row(FString::Printf(TEXT("Seed %u    %s    %d adults   %s"),Sim.seed,biomes[Sim.biome],Sim.size(),*narrow(Sim.regeneration)),gold);
    if(Setup){
        row(TEXT("1 solo    2 eight    3 thirty     +/- count     B biome     R roll seed     Left/Right seed"));
        row(FString::Printf(TEXT("E equal stats %s     Climate %s    I intensity %.0f%%     B choice %s"),Sim.equal?TEXT("on"):TEXT("off"),forecasts[Sim.weather],Sim.intensity*100,Region==3?TEXT("roll"):biomes[Sim.biome]));
        if(key(EKeys::I)) Sim.intensity=Sim.intensity>=1?.35:std::min(1.,Sim.intensity+.35);
        if(key(EKeys::C)) Sim.weather=Climate((Sim.weather+1)%4);
        row(TEXT("Enter start    D classic storm    F6 save roster    F7 restore roster    F9 manual    F10 autosave"),mint);
        row(TEXT("F8 decisions    /    Optimized context OFF (planned)   Personal graph OFF (planned)"));
    } else {
        row(FString::Printf(TEXT("%02d:%02d    %dx    %s    %.0f%%    Next change %ds    Mud %.0f%%"),Sim.time/60,Sim.time%60,Rate,forecasts[Sim.active()?Sim.weather:0],Sim.intensity*100,Sim.active()?Sim.end-Sim.time:Sim.time>=Sim.end?Sim.end+181-Sim.time:Sim.start-Sim.time,100*Sim.mud));
        row(TEXT("T storm    C cycle weather    I strength    F5 save    F9 reload    F10 auto    N new"));
        row(TEXT("Optimized context off    /    Personal graph off    /    F8 decision settings"));
    }
    row(FString::Printf(TEXT("[ ]   %02d   %s   %s   /   L %s   V reroll   %s"),p.id,*narrow(p.name),p.female?TEXT("F"):TEXT("M"),p.locked?TEXT("unlock"):TEXT("lock"),editable?TEXT("Up/Down & , . edit"):TEXT("pause or unlock to edit")),mint);
    if(!Setup && !Rate && key(EKeys::F4)) Editing=!Editing;
    if(Setup || (Editing && !Rate)){
        FString entries[]={
            TEXT("Name   ")+narrow(p.name),p.female?TEXT("Female"):TEXT("Male"),FString::Printf(TEXT("Look   %d"),p.style),
            FString::Printf(TEXT("Strength   %.1f"),p.strength),FString::Printf(TEXT("Dexterity   %.1f"),p.dexterity),
            FString::Printf(TEXT("Endurance   %.1f"),p.stamina),FString::Printf(TEXT("Practice   %.1f"),p.skill),
            FString::Printf(TEXT("Sharing   %.2f"),p.giving),FString::Printf(TEXT("Sociability   %.2f"),p.social),
            FString::Printf(TEXT("Forgiveness   %.2f"),p.forgive),FString::Printf(TEXT("Colour preference   %+.1f"),p.colour),
            FString::Printf(TEXT("Roof   %d"),p.styleRoof),FString::Printf(TEXT("Wall   %d"),p.styleWall),
            FString::Printf(TEXT("Floor   %d"),p.styleFloor),FString::Printf(TEXT("Trim   %d"),p.styleTrim)};
        for(int k=0;k<15;k++) row(entries[k],k==EditorRow?gold:paper);
        row(TEXT("F4 toggle paused editor     Locked settlers keep their rolls"),mint);
        if(Setup){
            for(int j=0;j<Sim.size();j++){
                auto& person=Sim.people[j];
                DrawText(FString::Printf(TEXT("%02d   %s  %s"),j+1,*narrow(person.name),person.locked?TEXT("*"):TEXT("")),
                    j==Selected?gold:paper,608+144*(j/15),155+23*(j%15),GEngine->GetSmallFont(),1.15);
            }
        }
    } else {
        if(key(EKeys::F)) Focus=p.pos;

        if(key(EKeys::U)) Message=Sim.interact(Partner,Selected,Gift)?TEXT("Food given"):TEXT("Needs nearby food, space and consent");
        if(key(EKeys::Y)){
            bool started=false;
            for(int k=Rope;k<Footings;k++) if(Sim.beginLesson(Selected,Partner,k)){started=true;break;}
            Message=started?TEXT("Lesson accepted"):TEXT("Needs an available, willing learner with materials nearby");
        }
        if(key(EKeys::J)) Message=Sim.design(Selected,Partner)?TEXT("Joint design started"):TEXT("Needs joiner, mason, stone and proximity");
        if(key(EKeys::X)) Sim.cancelJob(Selected);
        if(key(EKeys::A)) Message=Sim.interact(Partner,Selected,Sorry)?TEXT("Apology considered"):TEXT("No nearby unresolved breach");
        if(key(EKeys::O)) Sim.interact(Partner,Selected,Invite);
        auto& bond=p.ties[Partner];
        row(narrow(p.status),gold);
        row(FString::Printf(TEXT("Shoulder %d    Trips %d    Detours %d    Mood %.0f   %s"),p.injury,p.riverTrips,p.detours,p.mood*100,*narrow(p.goal)));
        row(FString::Printf(TEXT("Strength %.0f > %.0f   Shoulder -%d   Dexterity %.0f   Endurance %.0f   Skill %.0f"),p.strength,p.effective(),p.injury,p.dexterity,p.stamina,p.skill));
        row(FString::Printf(TEXT("Thirst %.0f   Hunger %.0f   Fatigue %.0f   Wet %.0f   Cold %.0f    Mood %.0f"),100*p.thirst,100*p.hunger,100*p.tired,100*p.wet,100*p.cold,p.mood*100));
        row(FString::Printf(TEXT("Hands %d/2    %.1f kg    %.1f/%d L    Solo pole risk %.0f%%    Detours %d"),p.hands(),p.mass(),p.volume(),p.pack?15:4,p.risk(3,0,false)*100,p.detours));
        row(FString::Printf(TEXT("Sticks %d    Stone %d    Fibre %d   %s   %s   %s"),p.sticks,p.stone,p.fibre,p.pack?TEXT("Pack"):TEXT("Pockets"),p.tool?TEXT("Axe"):TEXT(""),*narrow(Sim.kit[p.house].id)));
        row(FString::Printf(TEXT("Cover %.2f    Comfort %.2f    Crowding %.2f    Beauty %+.2f"),p.protection,p.comfort,p.crowding,p.joy));
        row(FString::Printf(TEXT("Tab  /  %02d %s   Trust %+.2f   Thanks %.2f   Anger %.2f"),Partner+1,*narrow(q.name),bond.trust,bond.thanks,bond.anger),mint);
        if(key(EKeys::G)) Message=Sim.interact(Partner,Selected,Gift)?TEXT("Food shared"):TEXT("Needs nearby food, space and consent");
        if(key(EKeys::P)) Message=Sim.interact(Partner,Selected,Camp)?TEXT("Proposal recorded"):TEXT("Partner must be nearby");
        row(TEXT("F focus   Y teach   J design   A sorry   O invite   X interrupt   G give   P camp"));
        row(FString::Printf(TEXT("F4 paused edit   /   Job %ds    Home %d    Promise %d"),p.job.remaining,p.bed+1,p.obligation),gold);
        for(int k=0;k<TechniqueCount;k++){
            if(!p.skills[k] && !p.clues[k]) continue;
            row(FString::Printf(TEXT("%s   %s    trials %d   failed %d   teacher %d"),p.skills[k]?TEXT("Known"):TEXT("Clue"),
                p.skills[k]?UTF8_TO_TCHAR(recipes[k].name):UTF8_TO_TCHAR(recipes[k].clue),p.trials[k],p.failures[k],p.trials[k] && p.teacher[k]>=0?p.teacher[k]+1:0));
        }
        for(auto it=p.story.rbegin();it!=p.story.rend() && line<height-94;it++) row(narrow(*it),paper);
        const TCHAR* events[]={TEXT("Help"),TEXT("Breach"),TEXT("Gift"),TEXT("Apology"),TEXT("Invite"),TEXT("Camp"),TEXT("Talk"),TEXT("Haul"),TEXT("Departure"),TEXT("Design"),TEXT("Lesson")};
        const TCHAR* outcomes[]={TEXT("Broken"),TEXT("Declined"),TEXT("Pending"),TEXT("Kept")};
        if(!Sim.agreements.empty()){
            auto& evt=Sim.agreements.back();
            line=FMath::Min(line,height-78);
            row(FString::Printf(TEXT("Event %d    %d > %d    %s    %s"),evt.id,evt.from+1,evt.to+1,
                events[evt.kind],outcomes[evt.outcome+2]),mint);
        }
    }
    if(!Setup && !Editing && height>540){
        auto narrowName=[&](int id){return narrow(Sim.people[id].name);};
        float right=width-410;
        if(right>590){
            DrawRect(FLinearColor(.025,.055,.06,.92),right,18,392,318);
            DrawText(TEXT("C A M P    /    RECENT DECISIONS"),mint,right+14,34,GEngine->GetSmallFont(),1.08);
            int k=0;
            for(auto it=Sim.agreements.rbegin();it!=Sim.agreements.rend() && k<9;++it){
                auto& event=*it;
                const TCHAR* topics[]={TEXT("assisted"),TEXT("broke word"),TEXT("gave food"),TEXT("apologised"),TEXT("invited"),TEXT("proposed"),TEXT("spoke to"),TEXT("asked"),TEXT("left"),TEXT("designed with"),TEXT("taught")};
                auto decision=event.outcome==1?TEXT("done"):event.outcome==0?TEXT("open"):event.outcome==-1?TEXT("declined"):TEXT("broken");
                DrawText(FString::Printf(TEXT("%ds   %s %d  %s  %s %d   /   %s"),event.started,*narrowName(event.from),event.from+1,topics[event.kind],
                    *narrowName(event.to),event.to+1,decision),paper,right+14,65+k++*23,GEngine->GetSmallFont(),1.05);
            }
            DrawText(TEXT("P suggest site   G offer food   /   personal facts below"),gold,right+14,284,GEngine->GetSmallFont(),1.08);
            DrawText(FString::Printf(TEXT("Room time %ds    Last meal %ds   Local rain %s"),p.roomTime,p.mealAt,p.localRain?TEXT("yes"):TEXT("no")),
                paper,right+14,308,GEngine->GetSmallFont(),1.06);
        }
    }
    if(!Message.IsEmpty()) DrawText(Message,gold,32,height-44,GEngine->GetSmallFont(),1.14);
    if(gate && Sim.time>165 && !GatePicture){
        GatePicture=true;
        FScreenshotRequest::RequestScreenshot(TEXT("VillageCheck.png"),false,false);
    }
}
