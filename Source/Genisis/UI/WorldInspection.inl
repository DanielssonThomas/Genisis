void AStormView::PointAtWorld(CampUI::Sheet& ui,bool blocked){
    auto* pc=GetOwningPlayerController();
    float x=0,y=0;
    FVector origin,ray;
    if(blocked || !Grove || !pc->GetMousePosition(x,y) || !pc->DeprojectScreenPositionToWorld(x,y,origin,ray)){
        UnderCursor=Cycled={};
        return;
    }
    const double focal=Canvas->SizeX/(2*tan(FMath::DegreesToRadians(Eye->GetCameraComponent()->FieldOfView*.5)));
    auto hits=Grove->Query(Camp().Sim,origin,ray,focal,Picking::tolerance(Canvas->SizeY));
    FVector2D pixel(x,y);
    if(FVector2D::Distance(pixel,CyclePixel)>Picking::tolerance(Canvas->SizeY)) Cycled={};
    auto previous=UnderCursor;
    UnderCursor=hits.IsEmpty()?Picking::Target{}:hits[0].target;
    const bool cycle=pc->WasInputKeyJustPressed(EKeys::Z) && hits.Num()>1;
    for(int j=0;j<hits.Num();j++){
        if(cycle && hits[j].target==(Inspect?Current():previous)){
            UnderCursor=hits[(j+1)%hits.Num()].target;
            break;
        }
        if(!cycle && hits[j].target==previous && Picking::retain(hits[j],hits[0])) UnderCursor=previous;
    }
    if(cycle){Cycled=UnderCursor;CyclePixel=pixel;}
    else if(Cycled){
        if(hits.ContainsByPredicate([&](const auto& h){return h.target==Cycled;})) UnderCursor=Cycled;
        else Cycled={};
    }
    if(!cycle && !ui.click) return;
    ui.click=false;
    Inspect=bool(UnderCursor);
    if(!Inspect){Following=false;return;}
    Inspected=UnderCursor.kind;
    ObjectIndex=UnderCursor.index;
    ObjectPart=UnderCursor.part;
    Grove->Locate(Camp().Sim,UnderCursor,ObjectSpot);
    DetailOffset=0;
    if(Inspected==Subject::Resident){Selected=ObjectIndex;Page=0;InspectorMore=false;}
    else if(!cycle) Following=false;
}

void AStormView::ObjectDetails(CampUI::Sheet& ui,float x,float y){
    using namespace CampUI;
    using namespace Clearing;
    auto& s=Camp().Sim;
    int id=ObjectIndex;
    FString title;
    struct Fact {FString label,value;};
    TArray<Fact,TInlineAllocator<16>> facts;
    auto field=[&](FString label,FString value){facts.Add(Fact{label,value});};
    auto name=[&](int i){return i>=0 && i<s.size()?str(s.people[i].fullName()):FString(TEXT("None"));};
    switch(Inspected){
    case Subject::Wildlife:{
        if(id>=int(s.beasts.size())){Inspect=false;return;}
        auto& b=s.beasts[id];
        ObjectSpot=b.pos;
        if(b.awayUntil>s.time || !s.revealed(b.pos)){Inspect=false;return;}
        title=str(b.species())+TEXT(" #")+number(id+1);
        field(TEXT("Activity"),str(b.activity));
        field(TEXT("Threat"),b.keeper>=0?FString(TEXT("Tame")):str(b.threat()));
        field(TEXT("Potential yield"),str(b.yieldName()));
        field(TEXT("Keeper"),b.keeper<0?FString(TEXT("Wild")):name(b.keeper));
        field(TEXT("Hunger"),percent(b.hunger));
        field(TEXT("Thirst"),percent(b.thirst));
        field(TEXT("Fatigue"),percent(b.fatigue));
        double need=std::max({b.fatigue,b.hunger,b.thirst});
        field(TEXT("Condition"),need>=.8?TEXT("Urgent needs"):need>=.5?TEXT("Needs care"):TEXT("Settled"));
        if(b.opponent>=0){
            field(TEXT("Opponent"),name(b.opponent));
            field(TEXT("Resolve"),number(b.resolve));
        }
        break;
    }
    case Subject::Supply:{
        const TCHAR* sources[]={TEXT("Water source"),TEXT("Berry bushes"),TEXT("Stone outcrop"),TEXT("Reed bed")};
        const TCHAR* yields[]={TEXT("Drinks"),TEXT("Food"),TEXT("Stone"),TEXT("Fibre")};
        title=sources[id];
        field(TEXT("Provides"),yields[id]);
        if(id==Clearing::Storm::StoneNode && s.bankStone>=0){
            if(ObjectPart>Storm::Shelves) title=TEXT("Loose stone");
            field(TEXT("Remaining"),number(s.bankStone));
            field(TEXT("Gather with"),!s.bankStone?TEXT("Depleted"):s.needsPick()?TEXT("Stone tool or axe"):TEXT("By hand"));
        } else field(TEXT("Supply"),TEXT("Unlimited"));
        int known=0;
        for(auto& p:s.people) known+=int(p.known[id]);
        field(TEXT("Known to"),number(known)+TEXT(" / ")+number(s.size()));
        break;
    }
    case Subject::Timber:{
        if(id>=int(s.trees.size())){Inspect=false;return;}
        auto& tree=s.trees[id];
        title=id<90?TEXT("Timber stand"):TEXT("Dropped timber");
        field(TEXT("Units left"),number(tree.stock));
        field(TEXT("Availability"),!tree.stock?TEXT("Depleted"):tree.owner>=0?TEXT("Reserved"):TEXT("Available"));
        if(tree.owner>=0) field(TEXT("Reserved by"),name(tree.owner));
        break;
    }
    case Subject::Storage:
        title=TEXT("Storage rack");
        field(TEXT("Resident"),name(id));
        field(TEXT("Installed at"),str(s.kit[s.people[id].house].id));
        break;
    case Subject::Site:{
        if(id>=s.size()){Inspect=false;return;}
        auto& p=s.people[id];
        ObjectSpot=p.site;
        auto& a=p.project;
        auto stock=s.materials(id);
        auto cover=s.shelter(id);
        auto k=Construction::stage(p.work);
        title=a.claimed()?str(a.plan().label):p.work==180?str(s.kit[p.house].id):FString(TEXT("Building site"));
        field(TEXT("Resident"),name(id));
        if(a.claimed()){
            field(TEXT("Site choice"),str(a.choice));
            auto land=s.assessGround(p.site);
            field(TEXT("Stability"),percent(land.stability));
            field(TEXT("Flood risk"),percent(land.flood));
            field(TEXT("Phase"),str(Construction::sequence[k].name));
            bool working=s.constructionAnchor(id).active;
            field(TEXT("Builder"),working?str(p.name):p.task==Build?TEXT("Approaching"):p.work==180?TEXT("At home / away"):
                p.task==Gather || p.task==Lift?TEXT("Gathering"):p.load?TEXT("Hauling"):!s.ready(p)?TEXT("Needs timber"):str(p.symptom));
            if(k!=Construction::Occupied) field(TEXT("Technique"),s.aptitude(id,k)>.7?TEXT("Practised"):TEXT("Needs help"));
            if(p.partner>=0) field(TEXT("Helper"),name(p.partner));
            field(TEXT("Condition"),percent(a.condition));
            field(TEXT("Structure"),str(s.warning(p)));
            if(a.condition<.72) field(TEXT("Repair"),number(a.plan().patch)+TEXT(" sticks"));
            field(TEXT("Held / moving"),number(stock.reserved)+TEXT(" / ")+number(stock.transit));
            field(TEXT("Pile / fitted"),number(stock.loose)+TEXT(" / ")+number(stock.used));
            if(a.fitted || a.stone || a.cord) field(TEXT("Extra kit"),FString::Printf(TEXT("%d boards %d rock %d ties"),a.fitted,a.stone,a.cord));
            field(TEXT("Beds"),number(cover.occupants)+TEXT(" / ")+number(cover.capacity));
        }
        field(TEXT("Construction"),percent(p.work/180.));
        field(TEXT("Timber in"),number(p.wood)+TEXT(" / 6"));
        if(p.guest>=0) field(TEXT("Guest"),name(p.guest));
        field(TEXT("Protection"),percent(cover.protection));
        for(int j=Hearth;j<ItemCount;++j) if(p.furniture[j]) field(TEXT("Installed"),str(s.kit[j].id));
        break;
    }
    case Subject::Fire:
        title=TEXT("Campfire");
        field(TEXT("Meeting"),s.talking()?TEXT("In progress"):TEXT("Idle"));
        break;
    case Subject::Woodland:
        title=TEXT("Forest tree");
        field(TEXT("Use"),TEXT("Cover / obstacle"));
        field(TEXT("Timber stock"),TEXT("None"));
        break;
    default:return;
    }
    field(TEXT("Ground"),s.flooded(ObjectSpot)?TEXT("Flooded"):TEXT("Above flood"));
    field(TEXT("Location"),FString::Printf(TEXT("%.1f, %.1f m"),ObjectSpot.x,ObjectSpot.y));
    InspectorHeight=60+22*facts.Num();
    ui.panel(x,y,308,InspectorHeight);
    icon(ui,Inspected==Subject::Wildlife?Symbol::Heart:Symbol::World,x+22,y+21,Mint);
    ui.text(x+42,y+21,Inspected==Subject::Wildlife?154:223,title,Paper,Section,true);
    if(Inspected==Subject::Wildlife && ui.button(x+201,y+9,70,Control,Following?TEXT("Following"):TEXT("Follow"),Following,TEXT("Follow animal   ·   F"))){
        Following=!Following;
        if(Following) ManualCamera=true;
    }
    if(ui.close(x+274,y+7)) Inspect=Following=false;
    ui.box(x+10,y+42,288,1,Rule);
    float cy=y+57;
    for(auto& fact:facts){
        ui.text(x+12,cy,112,fact.label,Muted,Body);
        ui.text(x+126,cy,170,fact.value,Paper,Body,true,2);
        cy+=22;
    }
}
