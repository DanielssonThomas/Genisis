void AStormView::PickObject(CampUI::Sheet& ui){
    if(!Grove) return;
    auto& s=Camp().Sim;
    double best=1;
    auto candidate=[&](Subject kind,int index,Clearing::Point spot,double height,double radius){
        if(s.fireside && !s.revealed(spot)) return;
        FVector2D pixel;
        FVector base=kind==Subject::Wildlife?Grove->Animal(index):Grove->Ground(spot);
        if(!GetOwningPlayerController()->ProjectWorldLocationToScreen(base+FVector(0,0,height),pixel)) return;
        double score=std::hypot(pixel.X-ui.mx*ui.scale,pixel.Y-ui.my*ui.scale)/FMath::Max(12.,Zoom*radius);
        if(score>=best) return;
        best=score;
        Inspected=kind;
        ObjectIndex=index;
        ObjectSpot=spot;
        Inspect=true;
    };
    if(s.fireside){
        candidate(Subject::Fire,0,{},35,.85);
        for(int i=0;i<int(s.beasts.size());++i){
            auto& b=s.beasts[i];
            if(b.awayUntil<=s.time) candidate(Subject::Wildlife,i,b.pos,30,.85);
        }
    }
    for(int i=0;i<4;i++) candidate(Subject::Supply,i,s.resources[i],i?35:0,1.4);
    for(int i=0;i<int(s.trees.size());++i){
        auto& t=s.trees[i];
        if(i<90 || t.stock) candidate(Subject::Timber,i,t.pos,20,.85);
        if(i<90) for(int z:{100,200,300}) candidate(Subject::Timber,i,t.pos,z,.85);
    }
    for(int i=0;i<s.size();++i){
        auto& p=s.people[i];
        if(!p.work && !p.wood) continue;
        if(p.work) candidate(Subject::Site,i,p.site,80,1.9);
        if(s.bankStone>=0 && i==0 && !p.work && p.wood){
            candidate(Subject::Site,i,p.site,18,1.5);
            candidate(Subject::Site,i,{p.site.x-1.98,p.site.y+1.93},20,1.);
            continue;
        }
        if(p.wood>p.work/30) candidate(Subject::Site,i,{p.site.x,p.site.y+1.5},20,.95);
    }
    if(s.fireside && !Inspect) for(auto& cell:s.woodland)
        for(auto spot:cell.second) for(int z:{30,135,240}) candidate(Subject::Woodland,0,spot,z,.8);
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
    case Subject::Site:{
        if(id>=s.size()){Inspect=false;return;}
        auto& p=s.people[id];
        ObjectSpot=p.site;
        title=p.work==180?str(s.kit[p.house].id):FString(TEXT("Building site"));
        field(TEXT("Resident"),name(id));
        field(TEXT("Construction"),percent(p.work/180.));
        field(TEXT("Timber delivered"),number(p.wood)+TEXT(" / 6"));
        field(TEXT("Loose timber"),number(FMath::Max(0,p.wood-p.work/30)));
        field(TEXT("Guest"),name(p.guest));
        field(TEXT("Protection"),percent(p.protection));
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
    ui.text(x+42,y+21,223,title,Paper,Section,true);
    if(ui.close(x+274,y+7)) Inspect=false;
    ui.box(x+10,y+42,288,1,Rule);
    float cy=y+57;
    for(auto& fact:facts){
        ui.text(x+12,cy,112,fact.label,Muted,Body);
        ui.text(x+126,cy,170,fact.value,Paper,Body,true,2);
        cy+=22;
    }
    FVector2D pixel;
    if(!Grove) return;
    FVector marker=Inspected==Subject::Wildlife?Grove->Animal(id):Grove->Ground(ObjectSpot);
    if(GetOwningPlayerController()->ProjectWorldLocationToScreen(marker,pixel)){
        float cx=pixel.X/ui.scale,sy=pixel.Y/ui.scale;
        for(float side:{-1.f,1.f}){
            ui.line(cx,sy+side*7,cx+10,sy,Mint,2);
            ui.line(cx,sy+side*7,cx-10,sy,Mint,2);
        }
    }
}
