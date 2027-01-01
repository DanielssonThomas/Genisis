void AStormView::PointAtWorld(CampUI::Sheet& ui,bool blocked){
    auto* pc=GetOwningPlayerController();
    float x=0,y=0;
    FVector origin,ray;
    if(blocked || !Grove || !pc->GetMousePosition(x,y) || !pc->DeprojectScreenPositionToWorld(x,y,origin,ray)){
        UnderCursor=Cycled={};
        return;
    }
    const double focal=Canvas->SizeX/(2*tan(FMath::DegreesToRadians(Eye->GetCameraComponent()->FieldOfView*.5)));
    Clearing::Point ground{1.e9,1.e9};
    auto hits=Grove->Query(Camp().Sim,origin,ray,focal,Picking::tolerance(Canvas->SizeY),&ground);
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
    if(EnteredRoom && (UnderCursor.kind!=Subject::Site || UnderCursor.index!=EnteredRoom.Owner)) ChooseRoom({});
    auto& world=Camp().Sim;
    if(ui.click && world.ecology() && (!UnderCursor || pc->IsInputKeyDown(EKeys::LeftShift)) &&
        world.withinMap(ground) && (!world.fireside || world.revealed(ground))){
        auto centimetres=[&world](double coordinate){
            int end=2*world.mapRadius()*100-int(world.continental());
            return FMath::Min(end,FMath::RoundToInt32((coordinate+world.mapRadius())*100));
        };
        UnderCursor={Subject::Ground,centimetres(ground.x),centimetres(ground.y)};
        Cycled={};
    }
    ui.click=false;
    Inspect=bool(UnderCursor);
    if(!Inspect){Following=false;return;}
    Inspected=UnderCursor.kind;
    ObjectIndex=UnderCursor.index;
    InspectedAnimal=Inspected==Subject::Wildlife?world.beasts[ObjectIndex].id:0;
    ObjectPart=UnderCursor.part;
    Grove->Locate(Camp().Sim,UnderCursor,ObjectSpot);
    DetailOffset=0;
    if(Inspected==Subject::Resident){Selected=ObjectIndex;Page=0;InspectorMore=false;}
    else if(!cycle) Following=false;
}

void AStormView::DrawSurvey(CampUI::Sheet& ui){
    using namespace CampUI;
    const auto& world=Camp().Sim;
    auto* player=GetOwningPlayerController();
    // Sample a fixed screen grid. Deprojection keeps labels legible at any zoom.
    const float left=Chronicle?340:12,right=ui.w-(Inspect?340:12);
    const bool territory=SurveyLayer==Clearing::Storm::GroundLayer::Territory;
    const float width=territory?144:SurveyLayer==Clearing::Storm::GroundLayer::Resources?160:113;
    std::map<Clearing::Storm::Cell,std::string> labels;
    const int columns=FMath::Clamp(int((right-left)/width),1,7);
    const float top=112,bottom=ui.h-80;
    if(right-left<width || bottom<=top) return;
    ui.panel((ui.w-264)/2,58,264,28);
    ui.text((ui.w-264)/2,72,264,str(Clearing::Storm::layerName(SurveyLayer))+TEXT("    ·    Backslash to cycle"),Mint,Body,true,1);
    for(int row=0;row<5;++row) for(int col=0;col<columns;++col){
        float cx=left+(right-left)*(col+.5f)/columns,cy=top+(bottom-top)*(row+.5f)/5;
        FVector origin,ray;
        if(!player->DeprojectScreenPositionToWorld(cx*ui.scale,cy*ui.scale,origin,ray) || ray.Z>=0) continue;
        Clearing::Point spot;
        if(!Grove->SampleSurface(origin,ray,spot)) continue;
        auto sample=world.surveyGround(spot,Selected);
        if(!sample) continue;
        ui.box(cx-width/2+3,cy-11,width-6,22,Ink,Corner);
        auto label=sample->label(SurveyLayer);
        if(territory){
            auto cell=world.claimCell(spot);
            auto [entry,fresh]=labels.try_emplace(cell);
            if(fresh){
                auto claim=world.regionClaim(cell.first,cell.second);
                entry->second=claim.status();
                for(int camp:claim.camps) entry->second+=" "+std::to_string(camp+1);
            }
            label=entry->second;
        }
        ui.text(cx-width/2+5,cy,width-10,str(label),Paper,Body,true,1);
    }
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
    auto patchDetails=[&](int kind){
        auto& type=s.productSpec(kind);
        title=str(type.name);
        field(TEXT("Habitat"),str(s.assessGround(s.productSite(kind)).zone()));
        field(TEXT("Available"),number(s.harvest[kind].units)+TEXT(" / ")+number(type.capacity));
        if(!s.inSeason(kind)) field(TEXT("Regrowth"),TEXT("Out of season"));
        else {
            auto growth=s.regrowth(kind);
            field(TEXT("Regrowth"),growth.flush?
                number(growth.flush)+TEXT(" per ")+number(growth.delay)+TEXT(" s"):FString(TEXT("Frozen")));
        }
    };
    switch(Inspected){
    case Subject::Ground:{
        auto plot=s.surveyGround(ObjectSpot,Selected);
        if(!plot){Inspect=false;return;}
        const auto& g=plot->land;
        title=str(g.zone());
        auto [east,north]=Storm::claimCell(ObjectSpot);
        const auto claim=s.regionClaim(east,north);
        field(TEXT("Territory"),str(claim.status()));
        field(TEXT("64 m region"),FString::Printf(TEXT("%d, %d"),east,north));
        for(auto& [party,homes]:claim.homes) for(int site:homes)
            field(TEXT("Camp ")+number(party+1),TEXT("Occupied home #")+number(site+1));
        for(auto& [party,workers]:claim.workers) for(int worker:workers)
            field(TEXT("Camp ")+number(party+1),TEXT("Repeated use #")+number(worker+1));
        for(auto [site,actor,right]:claim.agreements)
            field(TEXT("Site #")+number(site+1),(right==Storm::Extract?TEXT("Extract #"):TEXT("Alter #"))+number(actor+1));
        for(auto [signer,party]:claim.signatures)
            field(TEXT("Camp ")+number(s.campOf(signer)+1)+TEXT(" #")+number(signer+1),
                  TEXT("Recognizes camp ")+number(party+1));
        for(auto& pact:s.associations)
            if(pact.region==Storm::Cell{east,north} && s.hallRecognized(pact))
                field(TEXT("Shared hall #")+number(pact.hall+1),TEXT("Agreement #")+number(pact.agreement));
        field(TEXT("Biome"),str(plot->biomeName()));
        field(TEXT("Soil"),str(g.soil()));
        field(TEXT("Elevation"),FString::Printf(TEXT("%.1f m"),g.elevation));
        field(TEXT("Grade"),percent(g.slope));
        field(TEXT("Moisture"),percent(plot->water));
        field(TEXT("Drainage"),percent(g.drainage));
        field(TEXT("Fertility"),percent(g.fertility));
        field(TEXT("Planting"),percent(g.planting));
        field(TEXT("Stability"),percent(g.stability));
        field(TEXT("Flood risk"),percent(g.flood));
        field(TEXT("Foundation"),percent(g.suitability));
        if(g.restriction()) field(TEXT("Blocked"),str(g.restriction()));
        if(g.footing(true)>g.suitability) field(TEXT("After drainage"),percent(g.footing(true)));
        field(TEXT("Preparation"),str(g.prepare()));
        field(TEXT("Surface clues"),str(g.geology()));
        field(TEXT("Deposits"),plot->ore<0?FString(TEXT("Unconfirmed")):number(plot->ore)+TEXT(" ore"));
        if(!s.historicalTreaties && s.member(Selected) && s.silverSite().distance(ObjectSpot)<=2 &&
           s.knowsSeam(s.people[Selected],s.silverSeam())) field(TEXT("Silver ore"),number(s.silverLeft));
        break;
    }
    case Subject::Patch:
        patchDetails(id);
        break;
    case Subject::Wildlife:{
        if(id>=int(s.beasts.size())){Inspect=false;return;}
        auto& b=s.beasts[id];
        ObjectSpot=b.pos;
        if(b.awayUntil>s.time || !s.revealed(b.pos)){Inspect=false;return;}
        title=str(b.species())+TEXT(" #")+number(b.id?b.id:id+1);
        auto stage=s.animalStage(b);
        field(TEXT("Stage"),stage==Storm::AnimalStage::Nursing?TEXT("Nursing"):
            stage==Storm::AnimalStage::Juvenile?TEXT("Juvenile"):TEXT("Adult"));
        if(b.dam) field(TEXT("Parents"),FString::Printf(TEXT("#%d / #%d"),b.dam,b.sire));
        field(TEXT("Activity"),str(b.activity));
        if(s.ecology()) field(TEXT("Diet"),str(Storm::niches[b.kind].diet));
        field(TEXT("Threat"),b.keeper>=0?FString(TEXT("Tame")):s.nursing(b)?FString(TEXT("Young")):str(b.threat()));
        field(TEXT("Potential yield"),str(b.yieldName()));
        field(TEXT("Keeper"),b.keeper<0?FString(TEXT("Wild")):name(b.keeper));
        if(b.keeper>=0 && b.fedAt){
            const int careLeft=FMath::Max(0,Storm::animalReviewSeconds-(s.time-b.fedAt));
            field(TEXT("Care"),careLeft?FString::Printf(TEXT("Fed / %d s to harvest"),careLeft):FString(TEXT("Ready for harvest")));
        }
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
        if(id==0 && s.trackSupplies()){
            field(TEXT("Drinks left"),number(s.spring.units));
            field(TEXT("Waste"),s.springWaste?TEXT("Contaminated"):TEXT("Clear"));
            field(TEXT("Water"),s.springSource()==Clearing::Inventory::WaterSource::Contaminated?TEXT("Boil first"):TEXT("Protected"));
        } else if(id==Clearing::Storm::StoneNode && s.bankStone>=0){
            if(ObjectPart>Storm::Shelves) title=TEXT("Loose stone");
            field(TEXT("Loose"),number(s.looseCount()));
            field(TEXT("In rock"),number(s.bankStone-s.looseCount()));
            field(TEXT("Gather with"),!s.bankStone?TEXT("Depleted"):s.needsPick()?TEXT("Stone tool or axe"):TEXT("By hand"));
        } else if(s.ecology() && (id==1 || id==3)){
            int kind=id==1?Berries:Reeds;
            patchDetails(kind);
            field(TEXT("Gather with"),id==3?TEXT("Hand / axe"):TEXT("By hand"));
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
        if(id>=90) field(TEXT("Wood"),str(timber(tree.species).name));
        if(id<90 && s.ecology()){
            auto& wood=timber(tree.species);
            title=str(wood.name)+TEXT(" stand");
            if(tree.bearsFruit()){
                auto& spec=plantSpec(tree.fruit);
                for(auto& item:Storm::orchard) if(item.fruit==tree.fruit) title=str(item.form);
                field(TEXT("Fruit"),str(spec.name));
                field(TEXT("Harvest"),!tree.standing()?FString(TEXT("Felled")):
                    number(tree.ripe(s.time,Storm::yearSeconds)?tree.crop.units:0)+TEXT(" / ")+number(spec.capacity));
                FString season;
                static constexpr const TCHAR* quarters[]={TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
                for(int q=0;q<4;++q) if(spec.seasonMask&(1<<q)){
                    if(!season.IsEmpty()) season+=TEXT(" / ");
                    season+=quarters[q];
                }
                field(TEXT("Ripens"),spec.seasonMask==allSeasons?FString(TEXT("All year")):season);
                if(tree.standing()) field(TEXT("Pick"),tree.ripe(s.time,Storm::yearSeconds)?TEXT("Walk within 1.8 m"):
                    growsIn(spec.seasonMask,s.time,Storm::yearSeconds)?TEXT("Regrowing"):TEXT("Out of season"));
                if(!tree.standing()) break;
                if(tree.fruit==PlantSpecies::Banana){
                    field(TEXT("Stem"),TEXT("Non-woody"));
                    break;
                }
                field(TEXT("Timber"),str(wood.name)+TEXT(" / ")+number(tree.stock));
                field(TEXT("Owner"),tree.owner<0?FString(TEXT("Unclaimed")):name(tree.owner));
                break;
            }
            field(TEXT("Use"),str(wood.use));
            field(TEXT("Growth"),tree.stock==wood.yield?TEXT("Mature"):tree.stock>2?TEXT("Growing"):TEXT("Young"));
            field(TEXT("Maturity"),percent(tree.maturity()));
            field(TEXT("Durability"),percent(wood.durability));
            field(TEXT("Hardness"),percent(wood.hardness));
            field(TEXT("Effort"),percent(wood.effort));
            field(TEXT("Quality"),percent(wood.quality));
        }
        field(TEXT("Units left"),number(tree.stock));
        field(TEXT("Availability"),!tree.stock?TEXT("Depleted"):tree.owner>=0?TEXT("Reserved"):TEXT("Available"));
        if(tree.owner>=0) field(TEXT("Reserved by"),name(tree.owner));
        break;
    }
    case Subject::Storage:
        title=TEXT("Storage rack");
        field(TEXT("Resident"),name(id));
        field(TEXT("Installed at"),str(s.kit[s.people[id].house].id));
        field(TEXT("Stone"),number(s.people[id].rack.stone));
        field(TEXT("Fibre"),number(s.people[id].rack.fibre));
        field(TEXT("Sticks"),number(s.people[id].rack.sticks));
        if(s.hearthHazard(s.people[id])) field(TEXT("Hearth risk"),TEXT("Remove sticks"));
        field(TEXT("Access"),!s.installed(s.people[id],Clearing::Rack)?TEXT("Closed"):
            s.atFitting(s.people[id])?TEXT("Resident nearby"):TEXT("Resident away"));
        break;
    case Subject::Site:{
        if(id>=s.size()){Inspect=false;return;}
        auto& p=s.people[id];
        ObjectSpot=p.site;
        auto& a=p.project;
        auto stock=s.materials(id);
        auto cover=s.shelter(id);
        auto room=s.dwellingOccupancy(id);
        auto k=Construction::stage(p.progress());
        title=a.claimed()?str(a.plan().label):p.work==180?str(s.kit[p.house].id):FString(TEXT("Building site"));
        field(TEXT("Owner"),name(id));
        if(p.work==180 && a.claimed()){
            field(TEXT("Main room"),a.masonry?TEXT("Masonry / 45% less wear"):
                p.dressedStone?TEXT("Block ready / needs 1 stick"):TEXT("Timber"));
            if(Storm::masonryJob(p.job.type))
                field(TEXT("Mason"),str(Storm::masonryAction(p.job.type))+FString::Printf(TEXT(" / %d s"),p.job.remaining));
        }
        if(p.work==180){
            using Service=Storm::PrivyService;
            if(p.furniture[Privy]){
                auto service=s.privyService(id,id);
                field(TEXT("Privy"),service==Service::Closed?TEXT("Room closed"):
                    service==Service::TooClose?TEXT("Near spring"):
                    service==Service::Empty?TEXT("Needs fibre"):TEXT("Ready"));
                field(TEXT("Owner cover"),number(p.fibre)+TEXT(" uses"));
            } else {
                field(TEXT("Privy"),s.nearSpring(p.site)?TEXT("Near spring"):
                    !s.knowsPrivy(p)?TEXT("Stone + joinery"):TEXT("Unbuilt"));
            }
        }
        if(a.claimed()){
            field(TEXT("Site choice"),str(a.choice));
            auto land=s.assessGround(p.site);
            field(TEXT("Stability"),percent(land.stability));
            field(TEXT("Flood risk"),percent(land.flood));
            field(p.extending()?TEXT("Sleeping bay"):TEXT("Phase"),a.safe()?str(Construction::sequence[k].name):FString(TEXT("Evacuated")));
            bool working=s.constructionAnchor(id).active;
            field(TEXT("Builder"),working?str(p.name):p.task==Build?FString(TEXT("Approaching")):FString(CampUI::task(p)));
            if(k!=Construction::Occupied) field(TEXT("Technique"),s.aptitude(id,k)>.7?TEXT("Practised"):TEXT("Needs help"));
            if(p.partner>=0) field(TEXT("Helper"),name(p.partner));
            field(TEXT("Condition"),percent(a.weakest()));
            if(a.fire.active()){
                field(TEXT("Fire source"),a.fire.source==Storm::Blaze::Boiling?TEXT("Boiling water"):TEXT("Cooking"));
                field(TEXT("Burning"),a.fire.phase==Storm::Blaze::RackFlame?TEXT("Rack / evacuate"):
                    a.fire.phase==Storm::Blaze::RoofFlame?TEXT("Main roof"):TEXT("Roof and bay"));
            }else if(s.hearthHazard(p)) field(TEXT("Hearth risk"),TEXT("Wood beside hearth"));
            field(TEXT("Structure"),str(s.warning(p)));
            if(p.patching()){
                field(a.needsShore()?TEXT("Shore"):TEXT("Restore"),FString::Printf(TEXT("%s / %d stick%s"),
                    a.atBay()?TEXT("Bay"):TEXT("Main"),
                    a.plan().patch,a.plan().patch==1?TEXT(""):TEXT("s")));
                field(TEXT("Work"),FString::Printf(TEXT("%d / %d s"),a.mending,s.repairSeconds(p)));
            }
            int sectionStart=facts.Num();
            auto sectionRows=[&](const TCHAR* label,const Construction::RoomStructure& shell){
                field(label,TEXT("Condition"));
                field(TEXT("Foundation"),percent(shell.condition));
                field(TEXT("Frame"),percent(shell.supports.condition));
                field(TEXT("Walls"),percent(shell.walls.condition));
                field(TEXT("Roof"),percent(shell.roof.condition));
                field(TEXT("Damp"),percent(shell.damp()));
                field(TEXT("Mold"),percent(shell.moldLevel()));
                field(TEXT("Rot"),percent(shell.decay()));
            };
            if(p.work==180) sectionRows(TEXT("Main room"),a);
            if(a.extension.work==180) sectionRows(TEXT("Sleeping bay"),a.extension);
            if(CheckFrame==73 && FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))){
                bool fits=p.work==180 && a.extension.work==180 && facts.Num()-sectionStart==16;
                for(int row=sectionStart;row<facts.Num();++row){
                    const auto& fact=facts[row];
                    float labelWidth=ui.measure(fact.label,ui.font(Body,false));
                    float valueWidth=ui.measure(fact.value,ui.font(Body,true));
                    UE_LOG(LogTemp,Display,TEXT("Room inspection %s (%g/112) %s (%g/170)"),
                        *fact.label,labelWidth,*fact.value,valueWidth);
                    fits &= labelWidth<=112 && valueWidth<=170;
                }
                if(!fits){
                    DesktopPassed=false;
                    UE_LOG(LogTemp,Error,TEXT("Room inspection missing rooms or clipping section data"));
                }
            }
            field(TEXT("Held / moving"),number(stock.reserved)+TEXT(" / ")+number(stock.transit));
            field(TEXT("Pile / fitted"),number(stock.loose)+TEXT(" / ")+number(stock.used));
            auto& course=Construction::sequence[k];
            if(course.preferred!=Unsorted){
                field(TEXT("Preferred"),str(timber(course.preferred).name));
                int board=s.boardFor(p,course);
                if(board>=0) field(p.boards()[board]==course.preferred?TEXT("Using"):TEXT("Substitute"),
                                   str(timber(p.boards()[board]).name));
            }
            TimberBatch loose,installed;
            for(int j=0;j<p.stock();++j) (j<stock.used?installed:loose).add(p.boards()[j],1);
            timberRows(field,TEXT("On pile"),loose,stock.loose);
            timberRows(field,TEXT("Installed"),installed,stock.used);
            timberRows(field,TEXT("Fittings"),a.fittings,a.fitted);
            if(stock.used || a.fitted) field(TEXT("Durability"),percent(s.durability(p)));
            if(a.fitted || a.stone || a.cord) field(TEXT("Extra kit"),FString::Printf(TEXT("%d boards %d rock %d ties"),a.fitted,a.stone,a.cord));
        }
        field(TEXT("Beds"),number(room.occupants())+TEXT(" / ")+number(room.capacity));
        if(a.extension.side && !p.extending())
            field(TEXT("Sleeping bay"),room.bayUsable?TEXT("Open"):TEXT("Closed"));
        if(room.extra>=0) field(TEXT("Bay guest"),name(room.extra));
        else if(a.extension.guest>=0) field(TEXT("Bay reserved"),name(a.extension.guest));
        if(room.flooded) field(TEXT("Status"),TEXT("Flooded"));
        if(room.owner>=0) field(TEXT("Resident"),name(room.owner));
        field(TEXT("Construction"),percent(p.progress()/180.));
        field(TEXT("Timber in"),number(p.stock())+TEXT(" / 6"));
        if(room.guest>=0) field(TEXT("Guest"),name(room.guest));
        else if(p.guest>=0) field(TEXT("Promised to"),name(p.guest));
        field(TEXT("Protection"),percent(cover.protectionNow()));
        field(TEXT("Insulation"),percent(cover.insulationNow()));
        for(int j=Hearth;j<ItemCount;++j) if(p.furniture[j]) field(TEXT("Installed"),str(s.kit[j].id));
        break;
    }
    case Subject::Fire:
        title=TEXT("Campfire");
        field(TEXT("Meeting"),s.talking() && s.meetingAtFire()?TEXT("In progress"):TEXT("Idle"));
        break;
    case Subject::Woodland:
        title=s.ecology()?str(timber(s.speciesAt(ObjectSpot)).name):FString(TEXT("Forest tree"));
        field(TEXT("Use"),TEXT("Cover / obstacle"));
        field(TEXT("Timber stock"),TEXT("None"));
        break;
    default:return;
    }
    if(s.ecology()){
        auto local=s.climateAt(ObjectSpot);
        if(s.fireside) field(TEXT("Season"),str(local.season.name));
        field(TEXT("Air"),FString::Printf(TEXT("%.1f °C"),local.air));
        field(TEXT("Rain"),local.frozen?FString(TEXT("Frozen")):percent(local.rain));
        field(TEXT("Wind"),FString::Printf(TEXT("%.2f x"),local.wind));
    }
    field(TEXT("Ground"),s.flooded(ObjectSpot)?TEXT("Flooded"):TEXT("Above flood"));
    field(TEXT("Location"),FString::Printf(TEXT("%.1f, %.1f m"),ObjectSpot.x,ObjectSpot.y));
    const int perPage=FMath::Max(3,int((ui.h-y-115)/22));
    const int pages=FMath::Max(1,FMath::DivideAndRoundUp(facts.Num(),perPage));
    DetailOffset=FMath::Clamp(DetailOffset,0,pages-1);
    const int first=DetailOffset*perPage,count=FMath::Min(perPage,facts.Num()-first);
    InspectorHeight=60+22*count+(pages>1?34:0);
    ui.panel(x,y,308,InspectorHeight);
    icon(ui,Inspected==Subject::Wildlife?Symbol::Heart:Symbol::World,x+22,y+21,Mint);
    FHomeRoom mainRoom{id},extraRoom{id,true};
    bool enter=Inspected==Subject::Site && mainRoom.complete(s);
    bool hasBay=enter && extraRoom.complete(s);
    ui.text(x+42,y+21,hasBay?89:enter || Inspected==Subject::Wildlife?154:223,title,Paper,Section,true);
    if(enter){
        auto roomButton=[&](FHomeRoom room,float left,const TCHAR* label,const TCHAR* tip){
            const bool inside=EnteredRoom==room;
            if(ui.button(x+left,y+9,66,Control,inside?TEXT("Exit"):label,inside,tip)) ChooseRoom(room);
        };
        roomButton(mainRoom,hasBay?134:204,TEXT("Enter"),TEXT("Enter or leave home   ·   Enter"));
        if(hasBay) roomButton(extraRoom,204,TEXT("Bay"),TEXT("Visit the sleeping bay"));
    }
    if(Inspected==Subject::Wildlife && ui.button(x+201,y+9,70,Control,Following?TEXT("Following"):TEXT("Follow"),Following,TEXT("Follow animal   ·   F"))){
        Following=!Following;
        if(Following) ManualCamera=true;
    }
    if(ui.close(x+274,y+7)){
        if(EnteredRoom) ChooseRoom({});
        Inspect=Following=false;
    }
    ui.box(x+10,y+42,288,1,Rule);
    float cy=y+57;
    for(int j=0;j<count;++j){
        auto& fact=facts[first+j];
        ui.text(x+12,cy,112,fact.label,Muted,Body);
        ui.text(x+126,cy,170,fact.value,Paper,Body,true,2);
        cy+=22;
    }
    if(pages>1){
        ui.text(x+12,cy+12,88,number(DetailOffset+1)+TEXT(" / ")+number(pages),Muted,Body);
        if(ui.button(x+146,cy,74,Control,TEXT("Previous"))) DetailOffset=FMath::Max(0,DetailOffset-1);
        if(ui.button(x+224,cy,74,Control,TEXT("Next"))) DetailOffset=(DetailOffset+1)%pages;
    }
}
