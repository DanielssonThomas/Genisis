void AStormView::Details(float w,float h){
    using namespace CampUI;
    using namespace Clearing;
    auto& s=Camp().Sim;
    auto& m=Camp().Minds;
    Sheet ui(*this,Canvas);
    ui.click&=Inspect && !HelpOpen;
    float x=w-378+384*(1-ease(InspectorSlide)),y=96;
    auto& p=s.people[Selected];
    const TCHAR* titles[]={TEXT("Plan"),TEXT("Body"),TEXT("Pack"),TEXT("Bonds"),TEXT("Memory"),TEXT("Skills"),TEXT("Home"),TEXT("Model")};
    Page=FMath::Clamp(Page,0,7);
    if(ui.hit(x+16,y+78,328,72))
        Page=int((ui.mx-x-16)/82)+4*int(ui.my>=y+114);
    if(LastPage!=Page || LastPerson!=Selected){
        BodySlide=0;DetailOffset=0;LastPage=Page;LastPerson=Selected;
    }
    slide(BodySlide,true,UIDelta*1.35f);
    struct Entry {FString name,value; FLinearColor ink; double gauge;};
    TArray<Entry,TInlineAllocator<20>> rows;
    auto field=[&](FString name,FString value,FLinearColor ink=Paper){rows.Add(Entry{name,value,ink,-1});};
    auto note=[&](FString value,FLinearColor ink=Paper){if(!value.IsEmpty()) field({},value,ink);};
    auto gauge=[&](FString name,double value,bool risk=true){
        rows.Add(Entry{name,percent(value),risk && value>.72?Gold:Mint,value});
    };
    auto decimal=[](double n){return FString::Printf(TEXT("%.2f"),n);};
    auto resident=[&](int i){return i>=0?who(s.people[i]):FString(TEXT("None"));};
    if(Page==0){
        note(p.goal.empty()?TEXT("Find shelter"):str(p.goal),Mint);
        note(str(p.reason));
        note(str(p.symptom),Gold);
        field(TEXT("Wood"),number(p.wood)+TEXT(" / 6"));
        gauge(TEXT("Shelter"),p.work/180.,false);
        if(p.job.type>=0) field(TEXT("Time left"),number(p.job.remaining)+TEXT(" s"));
        if(p.obligation) field(TEXT("Agreement"),TEXT("#")+number(p.obligation));
        if(!p.last.empty()) note(str(p.last),Muted);
        if(!s.sourceLabel[Selected].empty()) field(TEXT("Decision"),str(s.sourceLabel[Selected]));
    } else if(Page==1){
        gauge(TEXT("Thirst"),p.thirst);gauge(TEXT("Hunger"),p.hunger);gauge(TEXT("Fatigue"),p.tired);
        gauge(TEXT("Wetness"),p.wet);gauge(TEXT("Cold"),p.cold);gauge(TEXT("Mood"),p.mood,false);
        field(TEXT("Strength"),FString::Printf(TEXT("%.0f base   /   %.0f now"),p.strength,p.effective()));
        field(TEXT("Shoulder injury"),number(p.injury));
        field(TEXT("Dexterity"),number(FMath::RoundToInt(p.dexterity)));
        field(TEXT("Endurance"),number(FMath::RoundToInt(p.stamina)));
        field(TEXT("Skill"),number(FMath::RoundToInt(p.skill)));
        field(TEXT("Water trips"),number(p.riverTrips));
        field(TEXT("Detours"),number(p.detours));
        note(str(p.status),Mint);
    } else if(Page==2){
        field(p.pack?TEXT("Pack"):TEXT("Pockets"),FString::Printf(TEXT("%.1f / %d L"),p.volume(),p.pack?15:4));
        field(TEXT("Weight"),FString::Printf(TEXT("%.1f kg"),p.mass()));
        field(TEXT("Hands used"),number(p.hands())+TEXT(" / 2"));
        field(TEXT("Sticks"),number(p.sticks));field(TEXT("Stone"),number(p.stone));field(TEXT("Fibre"),number(p.fibre));
        field(TEXT("Provisions"),number(p.provisions));field(TEXT("Timber"),number(p.load));
        if(p.tool) field(TEXT("Tool"),TEXT("Axe"));
        gauge(TEXT("Solo pole risk"),p.risk(3,0,false));
    } else if(Page==3){
        if(s.size()==1) note(TEXT("No other settlers yet."),Muted);
        else {
            if(GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::Y) || ui.hit(x+16,y+164,328,32)) ++Partner;
            Partner%=s.size();
            if(Partner==Selected) Partner=(Partner+1)%s.size();
            auto& link=p.ties[Partner];
            field(TEXT("Next bond   Y"),resident(Partner),Mint);
            field(TEXT("Trust"),decimal(link.trust));field(TEXT("Gratitude"),decimal(link.thanks));
            field(TEXT("Anger"),decimal(link.anger));
            for(auto id:link.evidence) if(auto* fact=s.fact(id))
                field(TEXT("#")+number(id)+TEXT("   ")+agreement(fact->kind),result(fact->outcome));
        }
    } else if(Page==4){
        for(auto& memory:p.landmarks) note(str(memory),Mint);
        for(auto it=p.story.rbegin();it!=p.story.rend();it++) note(str(*it));
        if(rows.IsEmpty()) note(TEXT("No memories yet."),Muted);
    } else if(Page==5){
        note(FString::Printf(TEXT("%d wood stands   /   %d supply sites"),int(p.discovered.size()),int(p.known.count())),Muted);
        for(int k=0;k<TechniqueCount;k++) if(p.skills[k]||p.clues[k]){
            if(p.skills[k]) field(str(recipes[k].name),TEXT("Learned"),Mint);
            else note(str(recipes[k].clue),Gold);
            if(p.trials[k]) note(FString::Printf(TEXT("%d trials   /   %d failed"),p.trials[k],p.failures[k])+
                (p.teacher[k]>=0?TEXT("   /   ")+resident(p.teacher[k]):FString()),Muted);
        }
    } else if(Page==6){
        int home=s.place(Selected);
        note(home<0?TEXT("Seeking shelter"):str(s.kit[s.people[home].house].id),Mint);
        field(TEXT("Bed with"),resident(p.bed));field(TEXT("Guest"),resident(p.guest));
        field(TEXT("Time inside"),number(p.roomTime)+TEXT(" s"));
        gauge(TEXT("Protection"),p.protection,false);gauge(TEXT("Comfort"),p.comfort,false);
        field(TEXT("Crowding"),decimal(p.crowding));field(TEXT("Beauty"),decimal(p.joy));
        if(p.mealAt) field(TEXT("Last meal"),stamp(p.mealAt));
    } else {
        FString model=m.effective(Selected);
        note(model.IsEmpty()?TEXT("Offline rules"):model,Mint);
        field(TEXT("Last choice"),str(s.sourceLabel[Selected]));
        note(str(s.publicReason[Selected]));
        field(TEXT("Requests"),number(m.PerCalls[Selected]));field(TEXT("Failed"),number(m.PerFailures[Selected]));
        field(TEXT("Tokens"),number(m.PerTokens[Selected]));
        field(TEXT("Last response"),decimal(m.ResponseTime[Selected])+TEXT(" s"));
        field(TEXT("Camp model share"),percent(double(s.modelDecisions)/FMath::Max(1,s.decisions)));
        note(m.Status,Gold);
    }

    constexpr int perPage=8;
    DetailOffset=FMath::Clamp(DetailOffset,0,FMath::Max(0,(rows.Num()-1)/perPage));
    int start=DetailOffset*perPage,count=FMath::Min(perPage,rows.Num()-start);
    float footer=y+174+count*34;
    ui.panel(x,y,360,footer-y+56);
    ui.text(x+18,y+28,186,who(p),Paper,17,true);
    ui.text(x+18,y+54,212,task(p),Mint,11);
    if(ui.button(x+216,y+20,85,32,Following?TEXT("Following"):TEXT("Follow"),Following,TEXT("Follow settler   ·   F"))) Following=!Following;
    if(ui.close(x+311,y+20)) Inspect=Following=false;
    for(int j=0;j<8;j++){
        float tx=x+16+82*(j%4),ty=y+78+36*(j/4);
        ui.button(tx,ty,78,32,titles[j],Page==j);
    }
    for(int i=0;i<count;i++){
        auto& row=rows[start+i];
        float cy=y+180+i*34+8*(1-ease(BodySlide));
        if(row.gauge>=0){
            ui.text(x+20,cy,109,row.name,Paper,11);
            ui.meter(x+132,cy-3,148,row.gauge,row.ink);
            ui.text(x+284,cy,54,row.value,row.ink,11,true,2);
        } else if(row.name.IsEmpty()) ui.text(x+20,cy,320,row.value,row.ink,12);
        else ui.pair(x+20,cy,320,row.name,row.value,row.ink);
    }
    ui.box(x+16,footer-6,328,1,Rule);
    if(ui.button(x+16,footer+6,36,32,TEXT("<"),false,TEXT("Previous settler   ["))) Selected=(Selected+s.size()-1)%s.size();
    if(ui.button(x+56,footer+6,36,32,TEXT(">"),false,TEXT("Next settler   ]"))) Selected=(Selected+1)%s.size();
    if(rows.Num()>perPage){
        if(ui.button(x+171,footer+6,173,32,DetailOffset?TEXT("Back to start"):TEXT("More details")))
            DetailOffset=(DetailOffset+1)%((rows.Num()+perPage-1)/perPage);
    } else ui.text(x+102,footer+22,236,TEXT("Tab   /   Next section"),Muted,10,false,2);
    ui.tooltip();
}
