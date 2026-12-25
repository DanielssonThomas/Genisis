void AStormView::Details(float w,float h){
    using namespace CampUI;
    using namespace Clearing;
    auto& s=Camp().Sim;
    auto& m=Camp().Minds;
    Sheet ui(*this,Canvas);
    ui.click&=Inspect && !HelpOpen;
    float x=w-378+384*(1-ease(InspectorSlide)),y=96;
    auto& p=s.people[Selected];
    const TCHAR* titles[]={TEXT("Plan"),TEXT("Body"),TEXT("Pack"),TEXT("Bonds"),TEXT("Memory"),TEXT("Tech tree"),TEXT("Home"),TEXT("Model"),TEXT("Inner thought")};
    Page=FMath::Clamp(Page,0,8);
    for(int j=0;j<9;j++)
        if(ui.hit(x+16+110*(j%3),y+76+31*(j/3),108,28)) Page=j;
    if(LastPage!=Page || LastPerson!=Selected){
        BodySlide=0;DetailOffset=0;HistoryTop=OpenThought=-1;ThoughtPage=0;OpinionsOnly=false;LastPage=Page;LastPerson=Selected;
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
    int techniqueRow[TechniqueCount]{};
    if(Page==0){
        note(FString::Printf(TEXT("Thirst %d     Hunger %d     Fatigue %d"),bond(p.thirst),bond(p.hunger),bond(p.tired)),Mint);
        note(FString::Printf(TEXT("STR %d     DEX %d     Skill %d     STA %d"),p.strength,p.dexterity,p.skill,p.stamina));
        if(Selected==s.leader) note(str(s.government),Gold);
        if(!p.goal.empty()) field(TEXT("Goal"),str(p.goal),Mint);
        if(p.task==Clearing::Walk){
            auto point=s.destination[Selected];
            field(TEXT("Destination"),FString::Printf(TEXT("%.1f, %.1f"),point.x,point.y));
            field(TEXT("Distance left"),decimal(p.pos.distance(point)));
        }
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
        field(TEXT("Strength"),FString::Printf(TEXT("%d base   /   %.0f now"),p.strength,p.effective()));
        field(TEXT("Injury penalty"),number(p.injury));
        field(TEXT("Dexterity"),number(p.dexterity));
        field(TEXT("Endurance"),number(p.stamina));
        field(TEXT("Skill"),number(p.skill));
        field(TEXT("Water trips"),number(p.riverTrips));
        field(TEXT("Detours"),number(p.detours));
        note(str(p.status),Mint);
    } else if(Page==2){
        field(p.pack?TEXT("Pack"):TEXT("Pockets"),FString::Printf(TEXT("%.1f / %d L"),p.volume(),p.pack?15:4));
        field(TEXT("Weight"),FString::Printf(TEXT("%.1f kg"),p.mass()));
        field(TEXT("Hands used"),number(p.hands())+TEXT(" / 2"));
        field(TEXT("Sticks"),number(p.sticks));field(TEXT("Stone"),number(p.stone));field(TEXT("Fibre"),number(p.fibre));
        field(TEXT("Provisions"),number(p.provisions));field(TEXT("Timber"),number(p.load));
        if(p.tool) field(TEXT("Tool"),TEXT("Stone axe"));
        if(p.skills[Bucket]) field(TEXT("Water"),number(p.water));
        if(p.provisions && p.foodExpiry) field(p.stale(s.time)?TEXT("Stale / spoils in"):TEXT("Spoils in"),number(p.foodExpiry-s.time)+TEXT(" s"));
        gauge(TEXT("Solo pole risk"),p.risk(3,0,false));
    } else if(Page==3){
        if(s.size()==1) note(TEXT("No other settlers yet."),Muted);
        else {
            if(GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::Y) || ui.hit(x+16,y+164,328,32)) ++Partner;
            Partner%=s.size();
            if(Partner==Selected) Partner=(Partner+1)%s.size();
            auto& link=p.ties[Partner];
            field(TEXT("Next bond   Y"),resident(Partner),Mint);
            field(TEXT("Trust"),number(bond(link.trust+.5)));field(TEXT("Gratitude"),number(bond(link.thanks)));
            field(TEXT("Anger"),number(bond(link.anger)));
            for(auto id:link.evidence) if(auto* fact=s.fact(id))
                field(TEXT("#")+number(id)+TEXT("   ")+agreement(fact->kind),result(fact->outcome));
        }
    } else if(Page==4){
        for(auto& memory:p.landmarks) note(str(memory),Mint);
        for(auto it=p.story.rbegin();it!=p.story.rend();it++) note(str(*it));
        if(rows.IsEmpty()) note(TEXT("No memories yet."),Muted);
    } else if(Page==5){
        note(TEXT("Village knowledge   /   Hover for names"),Mint);
        for(int root=0;root<TechniqueCount;root++){
            auto branch=std::string_view(recipes[root].branch);
            bool seen=false;
            for(int k=0;k<root;k++) if(branch==recipes[k].branch) seen=true;
            if(seen) continue;
            for(int k=root;k<TechniqueCount;k++){
                if(branch!=recipes[k].branch) continue;
                int holders=0;
                for(auto& person:s.people) if(person.skills[k]) ++holders;
                techniqueRow[k]=rows.Num();
                field(str(recipes[k].name),
                    (p.skills[k]?TEXT("Known   "):TEXT(""))+number(holders)+TEXT(" / ")+number(s.size()),
                    p.skills[k]?Mint:holders?Paper:Muted);
            }
        }
    } else if(Page==6){
        int home=s.place(Selected);
        note(home<0?TEXT("Seeking shelter"):str(s.kit[s.people[home].house].id),Mint);
        field(TEXT("Bed with"),resident(p.bed));field(TEXT("Guest"),resident(p.guest));
        field(TEXT("Time inside"),number(p.roomTime)+TEXT(" s"));
        gauge(TEXT("Protection"),p.protection,false);gauge(TEXT("Comfort"),p.comfort,false);
        field(TEXT("Crowding"),number(bond(p.crowding)));field(TEXT("Beauty"),number(bond(p.joy)));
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

    bool pending=m.Waiting[Selected];
    bool active=pending && m.Active==Selected;
    FString status;
    if(active) status=m.Pending.IsValid() && m.Pending.IsReady()?TEXT("Ready on arrival"):FString::Printf(TEXT("Thinking  %.1fs"),FMath::Max(0.,UIStamp-m.Sent));
    else if(pending) status=TEXT("Queued ...");
    float listTop=y+175+(pending?24:0);
    int perPage=FMath::Clamp(int((h-listTop-71)/25),3,Page==5?16:12);
    DetailOffset=FMath::Clamp(DetailOffset,0,FMath::Max(0,(rows.Num()-1)/perPage));
    int start=DetailOffset*perPage,count=FMath::Min(perPage,rows.Num()-start);
    float footer=listTop+count*25+6;
    if(Page==8) footer=FMath::Min(h-74,y+626);
    ui.panel(x,y,360,footer-y+56);
    double chance=s.successChance(Selected);
    float cx=x+45,cyRing=y+38;
    for(int n=0;n<64;n++){
        float a=(n-16)*PI/32,b=(n-15)*PI/32;
        ui.line(cx+28*cosf(a),cyRing+28*sinf(a),cx+28*cosf(b),cyRing+28*sinf(b),
            n<chance*64?(chance<.5?Gold:Mint):Rule,3);
    }
    ui.text(cx-28,cyRing-6,56,chance<0?FString(TEXT("--")):percent(chance),Paper,12,true,1);
    ui.text(cx-27,cyRing+9,54,TEXT("success"),Muted,8,false,1);
    FString action=task(p);
    if(p.job.type==77) action=TEXT("Trying ")+str(recipes[p.job.skill].name);
    if(p.job.type==Lesson) action=p.skills[p.job.skill]?TEXT("Teaching"):TEXT("Learning");
    if(p.job.type==Design) action=TEXT("Designing");
    if(p.job.type>=100) action=TEXT("Upgrading home");
    if(p.job.type==80) action=TEXT("Cooking");
    if(s.trips[Selected].guide>=0) action=s.trips[Selected].guide==Selected?TEXT("Leading"):TEXT("Following guide");
    if(s.talking() && s.participant(Selected)) action=s.exchange?str(s.objective()):TEXT("In discussion");
    ui.text(x+84,y+27,129,str(p.fullName()),Paper,12,true);
    ui.text(x+84,y+51,129,action,Mint,11,true);
    if(ui.over(x+12,y+5,64,65)) ui.hint=chance<0?TEXT("No success roll for this activity"):TEXT("Chance of success if uninterrupted. Travel and emergencies can interrupt a task.");
    if(ui.button(x+216,y+20,85,32,Following?TEXT("Following"):TEXT("Follow"),Following,TEXT("Follow settler   ·   F"))) Following=!Following;
    if(ui.close(x+311,y+20)) Inspect=Following=false;
    for(int j=0;j<9;j++){
        float tx=x+16+110*(j%3),ty=y+76+31*(j/3);
        ui.button(tx,ty,108,28,titles[j],Page==j);
    }
    if(pending){
        ui.text(x+18,y+182,164,status,Gold,10,true);
        ui.box(x+181,y+181,158*float(.5+.5*sin(UIStamp*4)),2,Mint);
    }
    if(Page==8){
        #include "ThoughtLog.inl"
        return;
    }
    for(int i=0;i<count;i++){
        auto& row=rows[start+i];
        float cy=listTop+12+i*25+4*(1-ease(BodySlide));
        if(Page==5 && start+i>0){
            int node=0;
            while(node<TechniqueCount && techniqueRow[node]!=start+i) ++node;
            if(node==TechniqueCount) continue;
            const auto& recipe=recipes[node];
            bool joins=false,continues=false;
            for(int k=0;k<TechniqueCount;k++){
                if(std::string_view(recipes[k].branch)!=recipe.branch) continue;
                joins|=techniqueRow[k]==start+i-1 && i>0;
                continues|=techniqueRow[k]==start+i+1 && i+1<count;
            }
            if(!joins) ui.text(x+20,cy,75,str(recipe.branch),Muted,10,true);
            if(joins || continues) ui.line(x+97,cy-(joins?13:0),x+97,cy+(continues?13:0),Rule,2);
            ui.line(x+97,cy,x+110,cy,Rule,2);
            ui.box(x+93,cy-4,8,8,row.ink,4);
            ui.text(x+116,cy,132,row.name,row.ink,11);
            ui.text(x+246,cy,94,row.value,row.ink,10,true,2);
        } else if(row.gauge>=0){
            ui.text(x+20,cy,109,row.name,Paper,11);
            ui.meter(x+132,cy-3,148,row.gauge,row.ink);
            ui.text(x+284,cy,54,row.value,row.ink,11,true,2);
        } else if(row.name.IsEmpty()) ui.text(x+20,cy,320,row.value,row.ink,11);
        else ui.pair(x+20,cy,320,row.name,row.value,row.ink);
        if(Page==5 && ui.over(x+20,cy-12,320,25)){
            for(int k=0;k<TechniqueCount;k++) if(techniqueRow[k]==start+i){
                auto& recipe=recipes[k];
                FString owners;
                for(auto& person:s.people) if(person.skills[k]){
                    if(!owners.IsEmpty()) owners+=TEXT(", ");
                    owners+=who(person);
                }
                ui.hint=str(recipe.name)+TEXT("   /   ")+(owners.IsEmpty()?TEXT("Undiscovered"):owners)+TEXT(". ");
                if(k==Footings) ui.hint+=TEXT("Joinery and shaped stone require two collaborators. ");
                if(recipe.prerequisite>=0) ui.hint+=TEXT("Requires ")+str(recipes[recipe.prerequisite].name)+TEXT(". ");
                ui.hint+=str(recipe.clue)+FString::Printf(TEXT(". Trials %d, failed %d."),p.trials[k],p.failures[k]);
                if(p.teacher[k]>=0 && p.skills[k]) ui.hint+=TEXT(" Taught by ")+resident(p.teacher[k]);
            }
        }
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
