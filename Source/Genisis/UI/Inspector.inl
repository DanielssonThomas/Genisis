void AStormView::Details(float w,float h){
    using namespace CampUI;
    using namespace Clearing;
    auto& s=Camp().Sim;
    auto& m=Camp().Minds;
    Sheet ui(*this,Canvas);
    ui.click&=Inspect && !HelpOpen;
    float x=w-326+316*(1-ease(InspectorSlide)),y=80;
    if(Inspected!=Subject::Resident){
        ObjectDetails(ui,x,y);
        return;
    }
    auto& p=s.people[Selected];
    const TCHAR* titles[]={TEXT("Plan"),TEXT("Body"),TEXT("Pack"),TEXT("Bonds"),TEXT("Memory"),TEXT("Tech tree"),TEXT("Home"),TEXT("Model"),TEXT("Inner thought")};
    Page=FMath::Clamp(Page,0,8);
    if(!Inspect || LastPerson!=Selected) InspectorMore=false;
    if(ui.hit(x+229,y+43,72,29)) InspectorMore=!InspectorMore;
    else if(ui.click && !ui.over(x+7,y+76,294,56)) InspectorMore=false;
    for(int j=0;j<3;j++)
        if(ui.hit(x+7+j*74,y+43,74,29)) Page=j;
    const bool showSections=InspectorMore;
    float contentTop=y+80+(showSections?58:0);
    if(showSections) for(int j=3;j<9;j++){
        if(ui.hit(x+7+(j%3)*98,y+76+(j/3-1)*28,98,27)){
            Page=j;
            InspectorMore=false;
            ui.click=false;
        }
    }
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
        field(TEXT("Current task"),task(p),Mint);
        if(auto* plan=s.residence(Selected)){
            field(TEXT("Household choice"),str(plan->label()),Gold);
            field(TEXT("Travel and supplies"),str(plan->comparison()));
            if(plan->founder) field(TEXT("Village #")+FString::FromInt(plan->founder),str(s.villageName(Selected)),Mint);
            if(plan->building()) field(TEXT("Original home"),who(s.people[plan->origin]));
        }
        const auto& trip=p.journey;
        if(trip.started>=0){
            const bool done=trip.finished>=0;
            const FString route=distantTimber(s,p)?TEXT("Distant timber"):TEXT("Local timber");
            field(TEXT("Camp ")+FString::FromInt(s.campOf(Selected)+1),route,Gold);
            field(done?TEXT("Last trip"):TEXT("Journey"),
                done?(trip.delivered?TEXT("Delivered"):TEXT("Interrupted")):(p.load?TEXT("Returning"):TEXT("Outbound")),Gold);
            if(!done) note(str(p.reason));
            const int elapsed=(done?trip.finished:s.time)-trip.started;
            field(TEXT("Round trip"),FString::Printf(TEXT("%.0f m  /  est. %d s"),trip.metres,trip.seconds));
            field(done?TEXT("Trip duration"):TEXT("Time away"),number(elapsed)+TEXT(" s"));
            field(done?TEXT("Delivered"):TEXT("Carrying"),FString::Printf(TEXT("%d / %d wood"),done?trip.delivered:p.load,trip.units),Mint);
        }
        gauge(TEXT("Wood"),p.wood/6.,false);
        rows.Last().value=number(p.wood)+TEXT(" / 6");
        gauge(TEXT("Shelter"),p.work/180.,false);
        gauge(TEXT("Thirst"),p.thirst);gauge(TEXT("Hunger"),p.hunger);gauge(TEXT("Fatigue"),p.tired);
        field(TEXT("Strength"),number(p.strength));
        field(TEXT("Dexterity"),number(p.dexterity));
        field(TEXT("Endurance"),number(p.stamina));
        field(TEXT("Skill"),number(p.skill));
        field(TEXT("Decision source"),s.sourceLabel[Selected].empty()?FString(TEXT("No decision yet")):str(s.sourceLabel[Selected]));
        auto& board=s.councilFor(Selected);
        if(s.campCount()>1 && trip.started<0) note(TEXT("Camp ")+FString::FromInt(s.campOf(Selected)+1),Gold);
        if(Selected==board.leader) note(str(board.government),Gold);
        auto& law=board.charter;
        field(TEXT("Shared duties"),number(law.duties)+TEXT(" / 2"),Gold);
        if(s.heardGame(Selected)) note(TEXT("Poor hunting returns reported"),Gold);
        if(CivicMotion==Charter::HuntLimit) field(TEXT("J  /  rest"),number(CivicRules&1?s.reportLife/2:s.reportLife)+TEXT(" s"));
        if(board.gameLimit.voters) field(TEXT("Snare support"),number(board.gameLimit.yes)+TEXT(" / ")+number(board.gameLimit.voters));
        if(s.limitActive(Selected)) field(TEXT("Rest snares"),number(board.gameLimit.until-s.time)+TEXT(" s"));
        if(CivicMotion==Charter::GameReport || s.charterReady(s.campOf(Selected))){
            field(TEXT("Charter"),str(Charter::label(law.form)),Mint);
            field(TEXT("G  /  V to ask"),str(Charter::label(CivicMotion)),Gold);
            int rules=law.form?int(law.unanimous)+2*int(law.pause):CivicRules;
            field(law.form?TEXT("Rules"):TEXT("J  /  rules"),FString(rules&1?TEXT("All"):TEXT("Majority"))+
                (rules&2?TEXT(" / pause"):TEXT(" / continue")));
            if(law.question) field(str(Charter::label(law.question)),number(law.yes)+TEXT(" yes of ")+number(law.enrolled));
            if(CivicMotion>=Charter::Cooperate){
                int peer=s.associationPartner(Selected,RecallIndex);
                field(TEXT("J  /  delegate"),peer<0?FString(TEXT("None nearby")):str(s.knownAs(Selected,peer)));
                if(CivicMotion==Charter::Unite) note(TEXT("Selected chair calls joint surveys"),Gold);
                if(CivicMotion==Charter::Federate) note(TEXT("Either delegate calls joint surveys"),Gold);
            }
            if(CivicMotion==Charter::Recall) field(TEXT("J  /  recall"),resident(law.recallCandidate(RecallIndex)));
            if(law.target>=0) field(TEXT("Under review"),resident(law.target));
            if(CivicMotion==Charter::Pledge) field(TEXT("J  /  planner"),resident(s.markerPlanner(Selected,RecallIndex)));
            if(CivicMotion==Charter::SurveyVote) field(TEXT("J  /  crew cap"),number(SurveyLimit));
            if(p.offer.marker) note(p.offer.claimant?TEXT("Marker held"):TEXT("Marker offered"),Gold);
            auto& book=board.trailSurvey;
            if(book.voters){
                field(TEXT("Survey support"),number(book.yes)+TEXT(" of ")+number(book.voters));
                field(TEXT("Stock support"),number(book.stockYes)+TEXT(" of ")+number(book.voters));
                field(TEXT("Markers used"),number(book.used)+TEXT(" / ")+number(book.allowance));
                field(TEXT("All markers"),number(book.installed));
                if(board.groupPlan.civic){
                    field(TEXT("Survey leader"),resident(board.groupPlan.planner-1));
                    if(book.reserved) field(TEXT("Pledged by"),resident(book.reserved-1));
                    field(TEXT("Volunteers"),number(int(board.groupPlan.members.size()))+TEXT(" / ")+number(book.limit));
                    field(TEXT("Authority left"),number(book.until-s.time)+TEXT(" s"));
                }
            }
            if(law.seated(Selected)) note(TEXT("Confirmed officer"),Mint);
            if(law.work) field(TEXT("Work grant"),number(law.workUntil-s.time)+TEXT(" s"),Mint);
            if(law.stock) field(TEXT("Stock grant"),number(law.stockUntil-s.time)+TEXT(" s"),Mint);
            if(law.dispute) field(TEXT("Challenged"),str(Charter::label(law.dispute)),Gold);
        }
        if(!p.goal.empty()) field(TEXT("Goal"),str(p.goal),Mint);
        if(p.task==Clearing::Walk){
            auto point=s.destination[Selected];
            field(TEXT("Destination"),FString::Printf(TEXT("%.1f, %.1f"),point.x,point.y));
            field(TEXT("Distance left"),decimal(p.pos.distance(point)));
        }
        if(trip.started<0 || trip.finished>=0) note(str(p.reason));
        note(str(p.symptom),Gold);
        if(p.job.type>=0) field(TEXT("Time left"),number(p.job.remaining)+TEXT(" s"));
        if(p.obligation) field(TEXT("Agreement"),TEXT("#")+number(p.obligation));
        if(!p.last.empty()) note(str(p.last),Muted);
    } else if(Page==1){
        if(p.deathCause){
            field(TEXT("Died"),number(p.diedAt)+TEXT(" s"),Gold);
            field(TEXT("Cause"),str(s.causeOfDeath(p.deathCause)));
            field(TEXT("Resident ID"),number(p.id));
        }
        if(p.mourns){
            field(s.grieving(Selected)?TEXT("Grieving"):TEXT("Remembering"),resident(p.mourns-1),Gold);
            field(TEXT("Learned at"),number(p.learnedAt)+TEXT(" s"));
            auto& lost=s.people[p.mourns-1];
            field(TEXT("Died at"),number(lost.diedAt)+TEXT(" s"));
            field(TEXT("Cause"),str(s.causeOfDeath(lost.deathCause)));
        }
        if(p.rescue) field(TEXT("Rescue window"),number(p.rescue)+TEXT(" s"),Gold);
        field(TEXT("Age"),FString::Printf(TEXT("%lld y / %lld s"),s.ageSeconds(Selected)/s.yearSeconds,s.ageSeconds(Selected)%s.yearSeconds));
        auto& attempt=p.gestation;
        if(attempt.started && !attempt.lost && !attempt.delivered){
            int stage=s.familyStage(Selected);
            FString phase;
            if(stage==4) phase=TEXT("Recovery");
            else if(stage) phase=FString::Printf(TEXT("Stage %d"),stage);
            else phase=TEXT("Birth pending");
            field(TEXT("Pregnancy"),phase);
            field(TEXT("Due"),FString::Printf(TEXT("%lld s"),1LL*attempt.at+3*Storm::gestationStageSeconds));
            field(TEXT("Population"),TEXT("1 place reserved"),Mint);
            field(TEXT("Work"),s.restrictedWork(Selected)?TEXT("Light duties"):TEXT("Usual duties"));
            field(TEXT("Bed"),attempt.shelter?resident(attempt.shelter-1):TEXT("Seeking shelter"),attempt.shelter?Mint:Gold);
            field(TEXT("Care"),attempt.helper?resident(attempt.helper-1):TEXT("Seeking support"),attempt.helper?Mint:Gold);
            if(stage){
                field(TEXT("Food / fatigue"),FString::Printf(TEXT("+%d%%"),5*FMath::Min(3,stage)));
                field(TEXT("Recovery ends"),FString::Printf(TEXT("%lld s"),1LL*attempt.at+Storm::yearSeconds));
            }
        }
        if(attempt.delivered || p.nameRecord){
            field(TEXT("Full name"),str(p.fullName())+TEXT(" #")+number(p.id));
            if(!p.formerName.empty()) field(TEXT("Previously"),str(p.formerName));
            if(p.nameRecord) field(TEXT("Born"),number(p.bornAt)+TEXT(" s"));
            if(attempt.delivered && s.familyStage(Selected)==4)
                field(TEXT("Recovery ends"),FString::Printf(TEXT("%lld s"),1LL*attempt.at+Storm::yearSeconds));
        }
        if(p.generation){
            field(TEXT("Generation"),number(p.generation));
            field(TEXT("Birth parents"),number(p.parents[0])+TEXT(" / ")+number(p.parents[1]));
        }
        if(s.member(Selected) && !s.adult(Selected)){
            auto needs=s.support(Selected);
            field(TEXT("Caregiver"),resident(needs.caregiver-1));
            if(needs.needsCare) note(TEXT("Seeking supervision"),Gold);
            if(needs.needsHome) note(TEXT("Needs a safe bed"),Gold);
            if(needs.needsFood) note(TEXT("Waiting for a meal"),Gold);
            if(needs.needsWater) note(TEXT("Waiting for a drink"),Gold);
        }
        gauge(TEXT("Thirst"),p.thirst);gauge(TEXT("Hunger"),p.hunger);gauge(TEXT("Fatigue"),p.tired);
        gauge(TEXT("Wetness"),p.wet);gauge(TEXT("Cold"),p.cold);gauge(TEXT("Mood"),p.mood,false);
        if(s.ecology()){
            auto e=s.exposureAt(Selected);
            field(TEXT("Air / felt"),FString::Printf(TEXT("%.1f / %.1f °C"),e.air,e.felt));
            gauge(TEXT("Rain cover"),e.cover,false);
            gauge(TEXT("Fire warmth"),e.heat,false);
            gauge(TEXT("Recovery"),e.recovery,false);
        }
        field(TEXT("Strength"),FString::Printf(TEXT("%d base   /   %.0f now"),p.strength,p.effective()));
        if(p.collapse){
            field(TEXT("Unable to work"),number(p.collapse)+TEXT(" s"));
            field(TEXT("Household care"),number(p.careSeconds)+TEXT(" s"));
        }
        field(TEXT("Injury penalty"),number(p.injury));
        field(TEXT("Dexterity"),number(p.dexterity));
        field(TEXT("Endurance"),number(p.stamina));
        field(TEXT("Skill"),number(p.skill));
        field(TEXT("Water trips"),number(p.riverTrips));
        field(TEXT("Detours"),number(p.detours));
        note(str(p.status),Mint);
    } else if(Page==2){
        using Gear=Life::Gear;
        const auto equipped=p.gear();
        const bool excess=p.overloaded();
        field(TEXT("Equipped"),equipped==Gear::Pack?TEXT("Pack"):equipped==Gear::Basket?TEXT("Basket"):TEXT("Pockets"),Mint);
        field(excess?TEXT("Overloaded"):TEXT("Space used"),
              FString::Printf(TEXT("%.2f / %.0f L"),p.volume(),p.capacityLitres()),excess?Gold:Paper);
        if(excess && !s.replayBeforeGear) note(TEXT("Slower travel and higher injury risk"),Gold);
        field(TEXT("Carried mass"),decimal(p.mass(s.replayBeforeGear))+TEXT(" kg"));
        gauge(TEXT("Fatigue"),p.tired);
        const int baskets=p.gearCount(Gear::Basket),packs=p.gearCount(Gear::Pack);
        if(baskets || packs) field(TEXT("Owned gear"),FString::Printf(TEXT("Baskets %d / Packs %d"),baskets,packs));
        if(p.metalworking || p.metalTrials || p.carriedStock(Inventory::Good::BronzeAxe)){
            field(TEXT("Bronzeworking"),p.metalworking?TEXT("Discovered"):p.metalTrials?TEXT("Trial failed"):TEXT("Untrained"),Gold);
            field(TEXT("Fresh smelts"),number(p.smelts));
            field(TEXT("Axes made"),number(p.axesMade));
            field(TEXT("Bronze cuts"),number(p.bronzeCourses),Mint);
        }
        for(auto& debt:s.agreements) if(debt.kind==TimberDispute && !debt.outcome){
            if(debt.from==Selected) field(TEXT("Owe 1 stick"),str(s.people[debt.to].name),Gold);
            if(debt.to==Selected) field(TEXT("Trade on hold"),str(s.people[debt.from].name),Gold);
        }
        field(TEXT("Hands used"),number(p.hands())+TEXT(" / 2"));
        using Inventory::Good;
        const auto& held=p.offer.goods;
        auto supply=[&](const TCHAR* label,Good kind,const TCHAR* capacity=TEXT("")){
            int freeUnits=p.availableStock(kind);
            if(held.units && held.kind==kind)
                field(label,FString::Printf(TEXT("%d free / %d reserved"),freeUnits,held.units),Gold);
            else field(label,number(freeUnits)+capacity);
        };
        if(p.seams[0] || p.outerSeams[0] || p.carriedStock(Good::Copper)) supply(TEXT("Copper"),Good::Copper);
        if(p.seams[1] || p.outerSeams[1] || p.carriedStock(Good::Tin)) supply(TEXT("Tin"),Good::Tin);
        if(p.seams.any()) field(TEXT("Seams known"),p.seams.all()?TEXT("East Cu / West Sn"):
            p.seams[0]?TEXT("East copper"):TEXT("West tin"));
        if(p.outerSeams.any()) field(TEXT("Distant seams"),p.outerSeams.all()?TEXT("Tropical Cu / Tundra Sn"):
            p.outerSeams[0]?TEXT("Tropical Cu"):TEXT("Tundra Sn"));
        if(p.seams.any() || p.outerSeams.any()) for(const auto& site:s.deposits){
            if(!s.sees(p,site.pos)) continue;
            for(const auto& vein:s.knownDeposits(Selected,s.resourceCell(site.pos.x),s.resourceCell(site.pos.y))){
                if(vein.kind==site.kind)
                    field(vein.kind==Good::Tin?(s.region(site.pos)==Tundra?TEXT("Tundra tin"):TEXT("Tin left west")):
                        (s.region(site.pos)==Tropical?TEXT("Tropical copper"):TEXT("Copper left east")),number(vein.units));
            }
        }
        if(p.metalworking || p.carriedStock(Good::Bronze)) supply(TEXT("Bronze"),Good::Bronze);
        if(p.carriedStock(Good::BronzeAxe)) supply(TEXT("Bronze axe"),Good::BronzeAxe);
        if(p.carriedStock(Good::Silver)) supply(TEXT("Silver ore"),Good::Silver);
        supply(TEXT("Sticks"),Good::Stick);
        supply(TEXT("Stone"),Good::Stone);
        supply(TEXT("Fibre"),Good::Fibre);
        supply(TEXT("Provisions"),Good::Food);
        if(p.hides || p.bones) field(TEXT("Hides / bones"),FString::Printf(TEXT("%d / %d"),p.hides,p.bones));
        if(p.rod) field(TEXT("Fishing rod / practice"),number(p.casts));
        if(p.huntAttempts || p.poorHunts){
            field(TEXT("Game caught / attempts"),FString::Printf(TEXT("%d / %d"),p.huntCatches,p.huntAttempts));
            if(p.poorHunts>=2) field(TEXT("Game"),TEXT("Poor returns / considering restraint"));
        }
        if(p.wastedFood) field(TEXT("Food waste"),FString::Printf(TEXT("%lld servings"),p.wastedFood));
        auto foodRows=[&](const TCHAR* custody,const auto& store){
            for(auto& lot:store.exposure.view(store.lots)){
                field(custody,number(lot.units)+TEXT(" x ")+str(lot.name()),Mint);
                const TCHAR* method=lot.preparation==Preparation::Dried?TEXT("Dried"):
                    lot.preparation==Preparation::Stewed?TEXT("Root and pulse stew"):
                    lot.preparation==Preparation::Smoked?TEXT("Smoked"):
                    lot.preparation==Preparation::FireCooked?TEXT("Campfire"):TEXT("Harvest");
                field(method,lot.harvested<0?FString(TEXT("Age unknown")):
                      TEXT("Age ")+number(s.time-lot.harvested)+TEXT(" s"));
                int left=lot.expiry-s.time;
                field(lot.expiry && left<=120?TEXT("Stale / left"):TEXT("Spoils in"),
                      !lot.expiry?FString(TEXT("Unknown")):left<=0?FString(TEXT("Spoiled")):number(left)+TEXT(" s"),
                      lot.expiry && left<=120?Gold:Paper);
                note(FString::Printf(TEXT("Rot %.2f s    Mold %.2f s"),lot.rot/100.,lot.mold/100.),Muted);
            }
        };
        if(p.bronzePot) field(TEXT("Cookware"),TEXT("Bronze pot"),Mint);
        foodRows(TEXT("Available"),p);
        foodRows(TEXT("Reserved"),held);
        for(auto& d:p.deposits) foodRows(TEXT("Placed"),d.goods);
        if(s.trackSupplies()){
            const auto& today=p.intake;
            using Inventory::FoodGroup;
            field(TEXT("Energy today"),number(today.kcal)+TEXT(" kcal"));
            field(TEXT("Protein today"),FString::Printf(TEXT("%.1f g"),today.protein()));
            if(p.seasoning) field(TEXT("Yarrow"),TEXT("Next cooked meal"));
            for(auto entry=today.recent.rbegin();entry!=today.recent.rend();++entry){
                const auto& serving=*entry;
                FString label=str(Inventory::portions[int(serving.group)].name);
                field(entry==today.recent.rbegin()?TEXT("Last serving"):TEXT("Earlier"),label);
                note(FString::Printf(TEXT("%s%s%s   %d kcal   %.1f g protein"),
                    *str(serving.method()),serving.seasoned?TEXT(" + yarrow"):TEXT(""),
                    serving.stale?TEXT(" / stale"):TEXT(""),serving.energy(),Inventory::portions[int(serving.group)].protein),Muted);
                note(FString::Printf(TEXT("Fullness %.2f    Enjoyment %+d"),serving.relief(),serving.enjoyment()),Muted);
            }
            field(TEXT("Pulses / roots"),FString::Printf(TEXT("%.1f g / %.1f g"),today.grams(FoodGroup::Pulses),today.grams(FoodGroup::Roots)));
            field(TEXT("Woodland trial"),p.triedWoodland?TEXT("Refuses raw"):TEXT("Unknown"));
            field(TEXT("Fruit / fungi"),FString::Printf(TEXT("%.1f g / %.1f g"),today.grams(FoodGroup::Fruit),today.grams(FoodGroup::Fungi)));
            field(TEXT("Diet today"),today.varied()?TEXT("Met"):TEXT("Incomplete"));
            field(TEXT("Safe drinks"),number(today.safeDrinks));
            if(p.water) field(TEXT("Boil before use"),number(p.drinks.count[int(Inventory::WaterSource::Contaminated)]));
            field(TEXT("Supply work"),number(p.supplies.work)+TEXT(" s"));
            if(p.skills[Farming]){
                const auto& bed=p.garden;
                field(TEXT("Garden"),str(bed.name()));
                field(TEXT("Practice"),number(bed.practice)+TEXT(" / 10"));
                if(bed.crop!=Crop::Empty){
                    field(TEXT("Plot"),FString::Printf(TEXT("%.1f, %.1f m"),bed.x,bed.y));
                    field(TEXT("Implement"),bed.tool?TEXT("Digging stick"):TEXT("By hand"));
                    field(TEXT("Plot work"),number(bed.labor)+TEXT(" / ")+number(bed.required)+TEXT(" s"));
                    field(TEXT("Irrigation"),TEXT("1 drink used"));
                    if(bed.ripeAt) field(TEXT("Harvest"),s.time>=bed.ripeAt?FString(TEXT("Ready")):number(bed.ripeAt-s.time)+TEXT(" s"));
                }else if(p.harvestAt>s.time) field(TEXT("Fallow"),number(p.harvestAt-s.time)+TEXT(" s"));
                else if(!p.water) field(TEXT("Needs"),TEXT("Water to plant"));
                else if(!p.provisions && s.chooseGarden(p).crop==Crop::Empty) field(TEXT("Needs"),TEXT("Suitable soil and season"));
            }
            field(TEXT("Surplus days"),number(p.supplies.surplusDays));
            if(s.time>=720) field(TEXT("Prior coverage"),FString::Printf(TEXT("%d / %d"),s.coverage.covered,s.coverage.eligible));
            if(p.known[0] && s.sees(p,s.resources[0])) field(TEXT("Spring drinks"),number(s.spring.units));
        }
        if(held.units){
            if(p.offer.priced && !p.offer.awaitingReply && s.people[p.offer.claimant-1].job.type==Storm::MakeAxe)
                field(TEXT("One serving for"),TEXT("1 stone axe / working"),Gold);
            else if(p.offer.priced) field(TEXT("One serving for"),p.offer.awaitingReply?TEXT("1 stick / pending"):TEXT("1 stick / working"),Gold);
            if(held.kind==Good::Stick) timberRows(field,TEXT("Reserved"),held.species,held.units);
            if(held.expiry) field(TEXT("Held food expiry"),number(held.expiry-s.time)+TEXT(" s"));
            field(TEXT("Offer ends in"),number(p.offer.deadline-s.time)+TEXT(" s"),Gold);
        }
        field(TEXT("Timber"),p.load?number(p.load)+TEXT(" × ")+str(timber(p.cargo).name):number(0));
        timberRows(field,TEXT("Sticks"),p.packWood,p.sticks);
        if(p.job.type>=100) timberRows(field,TEXT("Set aside"),p.jobWood,s.kit[p.job.type-100].wood);
        if(p.job.type==Storm::MakeAxe) field(TEXT("Toolmaker"),number(p.job.remaining)+TEXT(" s / 1 serving"),Gold);
        if(p.skills[Masonry] || p.dressedStone) field(TEXT("Dressed stone"),number(p.dressedStone));
        if(p.tool) field(TEXT("Stone axe"),p.skills[StoneAxe]?TEXT("Can make and use"):TEXT("Can use"),Mint);
        field(TEXT("Defence"),(p.skills[StoneAxe] || p.tool)?TEXT("Stone axe"):p.stone?TEXT("Loose stone"):TEXT("Fists"));
        if(p.skills[Bucket] || p.carriedStock(Good::Water)) supply(TEXT("Bucket / drinks"),Good::Water,TEXT(" / 2"));
        if(p.basket) field(TEXT("Basket free"),decimal(p.spaceLeft())+TEXT(" L"));
        if(p.hasBarrel()) field(TEXT("Barrel free"),number(p.barrelRoom())+TEXT(" / 5"));
        else if(p.skills[Barrel]) field(TEXT("Barrel"),TEXT("Recipe known"));
        auto rackRows=[&](int site){
            if(!s.mealAccess(Selected,site)) return;
            auto& owner=s.people[site];
            field(owner.mealAgreement?TEXT("Shared rack free"):TEXT("Private rack free"),
                  number(s.freeRack(owner))+TEXT(" / ")+number(s.rackCapacity));
            if(owner.project.masonry){
                auto local=s.climateAt(owner.site);
                double cellar=s.cellarTemperature(owner,local);
                field(TEXT("Cellar"),cellar<local.air?FString::Printf(TEXT("%.1f C / outside %.1f C"),cellar,local.air):TEXT("No cooling"));
            }
            foodRows(TEXT("Stored"),owner.rack);
        };
        for(auto& entry:s.titles){
            int site=entry.first;
            auto& host=s.people[site];
            if(!host.furniture[Rack] || !s.atFitting(p,host) ||
               (!s.siteRights(site,Selected) && !s.granaryUnits(Selected,site))) continue;
            field(TEXT("Granary #")+number(site+1),number(s.freeRack(host))+TEXT(" / ")+number(s.rackCapacity)+TEXT(" free"));
            if(site==Selected){
                field(TEXT("Private servings"),number(s.rackCapacity-s.freeRack(host)-s.rackLoad(host.rack)));
                continue;
            }
            field(TEXT("Deposit"),s.granaryAccess(Selected,site,Clearing::Storm::UseSite)?TEXT("Allowed"):TEXT("Closed"));
            field(TEXT("Your servings"),number(s.granaryUnits(Selected,site))+
                  (s.granaryAccess(Selected,site,Clearing::Storm::Extract)?TEXT(" / can retrieve"):TEXT(" / locked")));
            for(auto& bin:host.granary) if(bin.owner==Selected)
                foodRows(TEXT("Private lot"),bin.goods);
        }
        rackRows(Selected);
        int pantryPeer=s.mealPeer(Selected);
        if(pantryPeer>=0) rackRows(pantryPeer);
        field(TEXT("At building site"),number(s.materials(Selected).loose)+TEXT(" timber"));
        if(p.partner>=0) field(TEXT("Haul partner"),resident(p.partner));
        if(p.provisions && p.foodExpiry) field(p.stale(s.time)?TEXT("Stale / spoils in"):TEXT("Spoils in"),number(p.foodExpiry-s.time)+TEXT(" s"));
        gauge(TEXT("Solo pole risk"),p.risk(3,0,false,s.replayBeforeGear));
        if((CheckFrame==103 || CheckFrame==105 || CheckFrame==109 || CheckFrame==113) &&
           FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))){
            auto shown=[&](const TCHAR* label,const TCHAR* value){
                return rows.ContainsByPredicate([&](const Entry& row){return row.name==label && row.value==value;});
            };
            bool correct=false;
            if(CheckFrame==103) correct=shown(TEXT("Bucket / drinks"),TEXT("1 free / 1 reserved"));
            if(CheckFrame==105) correct=shown(TEXT("Sticks"),TEXT("0 free / 1 reserved")) &&
                shown(TEXT("Reserved"),TEXT("1 × Oak"));
            if(CheckFrame==109) correct=shown(TEXT("Provisions"),TEXT("0 free / 1 reserved")) &&
                shown(TEXT("Held food expiry"),TEXT("600 s")) && shown(TEXT("Offer ends in"),TEXT("60 s"));
            if(CheckFrame==113) correct=shown(TEXT("Provisions"),TEXT("1")) && shown(TEXT("Spoils in"),TEXT("600 s")) &&
                !rows.ContainsByPredicate([](const Entry& row){return row.name==TEXT("Offer ends in");});
            if(!correct){
                DesktopPassed=false;
                UE_LOG(LogTemp,Error,TEXT("Inspection frame %d failed Pack offer counts or timers"),CheckFrame);
            }
        }
    } else if(Page==3){
        if(s.size()==1) note(TEXT("No other settlers yet."),Muted);
        else {
            if(GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::Y) || (!DetailOffset && ui.hit(x+12,contentTop+(m.Waiting[Selected]?24:0),284,22))) ++Partner;
            Partner%=s.size();
            if(Partner==Selected) Partner=(Partner+1)%s.size();
            if(!Panel && Inspect && GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::B)){
                if(s.askHousehold(Selected,Partner)) m.Tape.householdRequest(s,Selected,Partner);
                else note(TEXT("No agreement this time"),Gold);
            }
            auto& link=p.ties[Partner];
            field(TEXT("Next bond   Y"),resident(Partner),Mint);
            if(s.treatyOffer(Selected,Partner,false)) note(TEXT("May offer passage only at this mine"),Gold);
            if(s.treatyOffer(Selected,Partner,true)) note(TEXT("May offer one shift / one silver each"),Mint);
            if(auto* home=s.household(Selected)){
                field(TEXT("Household #")+number(home->id),resident(home->from==Selected?home->to:home->from),Mint);
                field(TEXT("Shared food"),TEXT("Gift #")+number(home->care));
                int peer=home->from==Selected?home->to:home->from;
                auto& talk=s.nameTalk(home->id);
                field(TEXT("Family name"),str(talk.label()),talk.agreed()?Mint:Gold);
                field(TEXT("Your name"),str(p.fullName())+TEXT(" #")+number(p.id));
                if(!p.formerName.empty()) field(TEXT("Previously"),str(p.formerName));
                if(!talk.agreed() && talk.turns){
                    for(int side=0;side<2;++side){
                        int actor=side?home->to:home->from;
                        auto& offer=talk.offers[side];
                        if(!offer.empty()) field(TEXT("Offer #")+number(s.people[actor].id),str(offer.first+" / "+offer.second));
                    }
                    if(talk.declined) note(TEXT("One partner declined"),Gold);
                }
                if(CheckFrame==211 && FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))){
                    auto shown=[&](FString key,FString value){
                        return rows.ContainsByPredicate([&](const Entry& row){return row.name==key && row.value==value;});
                    };
                    if(!shown(TEXT("Family name"),TEXT("Alder")) ||
                       !shown(TEXT("Your name"),str(p.fullName())+TEXT(" #1")) ||
                       !shown(TEXT("Previously"),str(s.previousName(1)))){
                        DesktopPassed=false;
                        UE_LOG(LogTemp,Error,TEXT("Inspection failed household name, ID or previous name"));
                    }
                }
                auto dutyNow=s.homeDuty(Selected,peer);
                field(TEXT("Handovers"),number(home->deliveriesMade),Mint);
                if(p.collapse && p.careSeconds<s.CareLimit) field(TEXT("Household needs"),TEXT("Recovery care"),Gold);
                else if(dutyNow.supplier>=0) field(str(dutyNow.label),resident(dutyNow.supplier),Mint);
                else field(TEXT("Household needs"),str(dutyNow.label),Paper);
                field(TEXT("Housing"),str(s.homeStatus(Selected,peer)));
            } else if(!s.controlled[Selected] && !s.controlled[Partner] &&
                      s.canOffer(Selected,Partner,"share-home")){
                note(TEXT("B   Ask both about a household"),Mint);
            }
            field(TEXT("Trust"),number(bond(link.trust+.5)));field(TEXT("Gratitude"),number(bond(link.thanks)));
            field(TEXT("Anger"),number(bond(link.anger)));
            for(auto id:link.evidence) if(auto* fact=s.fact(id)){
                if(fact->kind==SilverShift){
                    field(TEXT("#")+number(id)+TEXT("   Silver shift"),fact->outcome==1?TEXT("Paid one each"):
                          fact->outcome?TEXT("Cancelled"):TEXT("One each due"));
                    continue;
                }
                if(fact->kind==PaidTimber){
                    field(TEXT("#")+number(id)+TEXT("   Timber for currency"),fact->outcome==1?TEXT("Paid"):TEXT("Declined"));
                    continue;
                }
                if(fact->kind==TimberDispute){
                    field(TEXT("#")+number(id)+TEXT("   Late timber"),fact->outcome?TEXT("Repaid"):TEXT("1 stick due"));
                    continue;
                }
                field(TEXT("#")+number(id)+TEXT("   ")+agreement(fact->kind),result(fact->outcome));
            }
        }
    } else if(Page==4){
        for(auto& pact:s.associations) if(pact.signedBy(Selected)){
            field(TEXT("Agreement #")+number(pact.agreement),str(Charter::label(pact.terms)),Mint);
            field(TEXT("Chair"),str(s.settlementName(pact.chair.delegate)),Gold);
            field(TEXT("Partner"),str(s.settlementName(pact.partner.delegate)),Gold);
            note(str(pact.jurisdiction()));
            note(pact.citizen(Selected)?TEXT("Citizenship / signers only"):TEXT("No shared citizenship"));
            if(pact.hall>=0){
                field(TEXT("Hall #")+number(pact.hall+1),s.hallRecognized(pact)?TEXT("Recognized"):TEXT("Inactive"),Gold);
                field(TEXT("Claim cell"),number(pact.region.first)+TEXT(", ")+number(pact.region.second));
            }
        }
        if(auto count=s.silverShiftsPaid(Selected);count) field(TEXT("Silver delivered"),number(count)+TEXT(" each"),Mint);
        if(auto terms=s.treatyText(Selected);!terms.empty()) note(str(terms),Gold);
        for(auto& row:s.introductions) if(row.observer==Selected)
            note(str(s.accountText(row)),row.verified()?Mint:Gold);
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
        if(p.project.claimed()){
            note(str(p.project.plan().label),Mint);
            note(str(p.project.choice));
            field(TEXT("Phase"),str(Construction::sequence[Construction::stage(p.work)].name));
            field(TEXT("Status"),str(s.warning(p)));
        }
        auto room=s.dwellingOccupancy(Selected);
        field(TEXT("Bed with"),resident(home));
        if(s.builtSite(Selected)){
            auto titleParty=[&](int actor,const FString& terms){
                const auto& person=s.people[actor];
                FString value=resident(actor)+terms;
                const auto face=ui.font(Body,true);
                if(ui.measure(FStringView(value),face)<=170) return value;
                const FString suffix=residentSuffix(person)+terms;
                FString nickname=str(person.name);
                value=nickname+TEXT("...")+suffix;
                while(!nickname.IsEmpty() && ui.measure(FStringView(value),face)>170){
                    nickname.LeftChopInline(1);
                    value=nickname+TEXT("...")+suffix;
                }
                return value;
            };
            for(int actor=0;actor<s.size();++actor) if(s.holdsTitle(Selected,actor))
                field(TEXT("Site title"),titleParty(actor,{}));
            auto agreement=s.titles.find(Selected);
            if(agreement!=s.titles.end()){
                auto& title=agreement->second;
                if(s.pendingTitle(title))
                    field(title.replace?TEXT("Transfer to"):TEXT("Share with"),
                        titleParty(title.candidate,FString(TEXT(" until "))+stamp(title.expires)));
                for(auto& grant:title.grants){
                    if(grant.until && grant.until<=s.time) continue;
                    FString terms;
                    if(grant.rights&Clearing::Storm::Pass) terms+=TEXT("Pass ");
                    if(grant.rights&Clearing::Storm::UseSite) terms+=TEXT("Use ");
                    if(grant.rights&Clearing::Storm::Alter) terms+=TEXT("Alter ");
                    if(grant.rights&Clearing::Storm::Extract) terms+=TEXT("Extract ");
                    if(grant.until) terms+=stamp(grant.until);
                    field(resident(grant.recipient),terms);
                }
            }
        }
        if(p.bed>=0 && home!=p.bed) field(TEXT("Promise from"),resident(p.bed));
        field(TEXT("Guest"),resident(room.guest));
        if(room.extra>=0) field(TEXT("Bay guest"),resident(room.extra));
        if(p.guest>=0 && room.guest<0) field(TEXT("Promised to"),resident(p.guest));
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
    bool active=pending && m.busy(Selected);
    FString status;
    if(active && m.Active!=Selected) status=TEXT("Concurrent request");
    else if(active) status=m.Pending.IsValid() && m.Pending.IsReady()?TEXT("Reply ready"):FString::Printf(TEXT("Thinking  %.1fs"),FMath::Max(0.,UIStamp-m.Sent));
    else if(pending) status=TEXT("Queued ...");
    float listTop=contentTop+(pending?24:0);
    if(Page==1) listTop+=54;
    constexpr int rowHeight=22;
    int perPage=FMath::Clamp(int((h-listTop-71)/rowHeight),3,Page==5?16:14);
    int detailPages=FMath::Max(1,FMath::DivideAndRoundUp(rows.Num(),perPage));
    DetailOffset=FMath::Clamp(DetailOffset,0,detailPages-1);
    int start=DetailOffset*perPage,count=FMath::Min(perPage,rows.Num()-start);
    #include "ShelterTitlePanel.inl"
    if(CheckFrame>0 && Page==0 && FParse::Param(FCommandLine::Get(),TEXT("JourneyCheck"))){
        auto visible=[&](const TCHAR* label){
            for(int i=start;i<start+count;++i)
                if(rows[i].name==label && !rows[i].value.IsEmpty()) return true;
            return false;
        };
        if(visible(TEXT("Round trip")) && (p.journey.finished>=0?
            visible(TEXT("Trip duration")) && visible(TEXT("Delivered")):
            visible(TEXT("Time away")) && visible(TEXT("Carrying")) && visible(TEXT(""))))
            JourneyPanelFrame=CheckFrame;
    }
    if(CheckFrame>0 && Page==2 && FParse::Param(FCommandLine::Get(),TEXT("ResourceCheck")) &&
        ResourceReview::pack(s,CheckFrame,Selected,rows,start,count)) ResourcePackFrame=CheckFrame;
    if(CheckFrame==237 && FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))){
        auto visible=[&](const TCHAR* label,const TCHAR* value){
            for(int i=start;i<start+count;++i)
                if(rows[i].name==label && rows[i].value==value) return true;
            return false;
        };
        if(!visible(TEXT("Age"),TEXT("6 y / 37 s")) || !visible(TEXT("Generation"),TEXT("1")) ||
           !visible(TEXT("Birth parents"),TEXT("1 / 2")) || !visible(TEXT("Caregiver"),TEXT("None")) ||
           !visible(TEXT(""),TEXT("Seeking supervision")) || !visible(TEXT(""),TEXT("Needs a safe bed")) ||
           !visible(TEXT(""),TEXT("Waiting for a meal")) || !visible(TEXT(""),TEXT("Waiting for a drink"))){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Inspection failed cohort Body fields"));
        }
    }
    if(CheckFrame==257 && FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))){
        auto visible=[&](const TCHAR* label,const TCHAR* value){
            for(int i=start;i<start+count;++i)
                if(rows[i].name==label && rows[i].value==value) return true;
            return false;
        };
        if(!visible(TEXT("Pregnancy"),TEXT("Stage 3")) || !visible(TEXT("Due"),TEXT("6794 s")) ||
           !visible(TEXT("Population"),TEXT("1 place reserved")) || !visible(TEXT("Work"),TEXT("Light duties")) ||
           !visible(TEXT("Bed"),TEXT("Seeking shelter")) || !visible(TEXT("Care"),TEXT("Seeking support"))){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Inspection failed gestation Body fields"));
        }
    }
    if((CheckFrame==402 || CheckFrame==414 || CheckFrame==426) &&
       FParse::Param(FCommandLine::Get(),TEXT("InspectionCheck"))){
        auto visible=[&](FString label,FString value){
            for(int i=start;i<start+count;++i)
                if(rows[i].name==label && rows[i].value==value) return true;
            return false;
        };
        bool correct=visible(TEXT("Full name"),str(p.fullName())+TEXT(" #")+number(p.id));
        if(Selected==0) correct &= p.surname()=="Alder" && !p.formerName.empty() &&
            visible(TEXT("Previously"),str(p.formerName));
        else correct &= visible(TEXT("Generation"),TEXT("1")) && visible(TEXT("Birth parents"),TEXT("1 / 3")) &&
            visible(TEXT("Age"),Selected==4?TEXT("1 y / 720 s"):TEXT("0 y / 0 s")) &&
            p.carer && visible(TEXT("Caregiver"),resident(p.carer-1)) &&
            (Selected==4?(p.fullName()=="Kit Oak" && p.carer==4 && visible(TEXT("Previously"),TEXT("Pending Name"))):
                          (p.fullName()=="Ari Alder" && p.carer!=4));
        if(!correct){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Inspection failed sibling identity or care fields"));
        }
    }
    float footer=listTop+count*rowHeight+6;
    if(Page==8){
        int visible=0;
        for(auto& record:s.reflections[Selected]) if(!OpinionsOnly || record.delta) ++visible;
        float needed=OpenThought>=0?448.f:42.f+57*FMath::Clamp(visible,1,6);
        footer=FMath::Min(h-70,listTop+needed);
    }
    InspectorHeight=footer-y+42;
    ui.panel(x,y,308,InspectorHeight);
    double chance=s.successChance(Selected);
    portrait(ui,x+11,y+7,34,p);
    FString action=task(p);
    if(p.job.type==77) action=TEXT("Trying ")+str(recipes[p.job.skill].name);
    if(p.job.type==Lesson) action=p.skills[p.job.skill]?TEXT("Teaching"):TEXT("Learning");
    if(p.job.type==Design) action=TEXT("Designing");
    if(p.job.type>=100) action=TEXT("Upgrading home");
    if(p.job.type==80) action=p.simmering?TEXT("Root and pulse stew"):p.cookingOutside()?TEXT("Campfire meal"):TEXT("Cooking");
    if(Storm::masonryJob(p.job.type)) action=str(Storm::masonryAction(p.job.type));
    if(Storm::metalJob(p.job.type)) action=str(Storm::metalAction(p.job.type));
    if(s.trips[Selected].guide>=0) action=s.trips[Selected].guide==Selected?TEXT("Leading"):TEXT("Following guide");
    if(s.talking() && s.participant(Selected)) action=s.exchange?str(s.objective()):TEXT("In discussion");
    ui.text(x+54,y+15,144,str(p.fullName()),Paper,Body,true);
    ui.box(x+54,y+29,6,6,Mint,3);
    ui.text(x+65,y+32,133,action,Muted,Secondary);
    if(Page==0) rows[0].value=action;
    if(ui.over(x+11,y+7,34,34)) ui.hint=chance<0?FString(TEXT("No success roll for this activity")):percent(chance)+TEXT(" chance of success if uninterrupted. Travel and emergencies can interrupt a task.");
    if(ui.button(x+201,y+9,70,Control,Following?TEXT("Detach"):TEXT("Follow"),Following,TEXT("Toggle follow   ·   F"))){Following=!Following;if(Following) ManualCamera=true;}
    if(ui.close(x+274,y+7)) Inspect=Following=false;
    ui.box(x+7,y+71,294,1,Rule);
    for(int j=0;j<4;j++){
        float tx=x+7+74*j;
        bool tabActive=j==3?Page>=3:Page==j;
        if(ui.over(tx,y+43,74,28)) ui.box(tx,y+43,74,28,Hovered,Corner);
        if(tabActive) ui.box(tx,y+70,72,2,Mint);
        ui.text(tx,y+57,j==3?57:74,j==3?TEXT("More"):titles[j],tabActive?Mint:Paper,Body,tabActive,1);
    }
    float arrow=y+(showSections?59:55);
    ui.line(x+282,arrow,x+286,y+57,Mint,1.5f);
    ui.line(x+286,y+57,x+290,arrow,Mint,1.5f);
    if(showSections) for(int j=3;j<9;j++)
        ui.button(x+7+(j%3)*98,y+76+(j/3-1)*28,96,26,titles[j],Page==j);
    if(pending){
        ui.text(x+12,contentTop+10,146,status,Gold,Body,true);
        ui.box(x+161,contentTop+10,130*float(.5+.5*sin(UIStamp*4)),2,Mint);
    }
    if(Page==1){
        ui.text(x+12,listTop-43,284,TEXT("Clothing"),Muted,Body);
        const TCHAR* labels[]={TEXT("Summer"),TEXT("Winter"),TEXT("No clothing")};
        for(int k=0;k<3;++k){
            auto choice=Outfit(k);
            if(ui.button(x+10+97*k,listTop-31,94,Control,labels[k],p.outfit==choice))
                p.outfit=choice;
        }
    }
    if(Page==8){
        #include "ThoughtLog.inl"
        return;
    }
    for(int i=0;i<count;i++){
        auto& row=rows[start+i];
        float cy=listTop+11+i*rowHeight+4*(1-ease(BodySlide));
        if(Page==0 && (row.name==TEXT("Thirst") || row.name==TEXT("Strength") || row.name==TEXT("Decision source")))
            ui.box(x+10,cy-11,288,1,Rule);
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
            if(!joins) ui.text(x+12,cy,64,str(recipe.branch),Muted,10,true);
            if(joins || continues) ui.line(x+80,cy-(joins?13:0),x+80,cy+(continues?13:0),Rule,2);
            ui.line(x+80,cy,x+90,cy,Rule,2);
            ui.box(x+76,cy-4,8,8,row.ink,4);
            ui.text(x+96,cy,114,row.name,row.ink,11);
            ui.text(x+211,cy,85,row.value,row.ink,10,true,2);
        } else if(row.gauge>=0){
            ui.text(x+12,cy,85,row.name,Paper,11);
            ui.meter(x+100,cy-3,148,row.gauge,row.ink);
            ui.text(x+250,cy,46,row.value,row.ink,11,true,2);
        } else if(row.name.IsEmpty()) ui.text(x+12,cy,284,row.value,row.ink,11);
        else {
            ui.text(x+12,cy,112,row.name,Muted,Body);
            ui.text(x+126,cy,170,row.value,row.ink,Body,true,2);
        }
        if(Page==5 && ui.over(x+12,cy-11,284,rowHeight)){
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
    ui.box(x+10,footer-5,288,1,Rule);
    if(ui.button(x+10,footer+3,30,Control,TEXT("<"),false,TEXT("Previous settler   ["))) Selected=cycleResident(s,Selected,-1);
    if(ui.button(x+44,footer+3,30,Control,TEXT(">"),false,TEXT("Next settler   ]"))) Selected=cycleResident(s,Selected,1);
    if(detailPages>1){
        ui.text(x+80,footer+16,60,number(DetailOffset+1)+TEXT(" / ")+number(detailPages),Muted,Body,false,1);
        if(ui.button(x+146,footer+3,74,Control,TEXT("Previous"))) DetailOffset=FMath::Max(0,DetailOffset-1);
        if(ui.button(x+224,footer+3,74,Control,TEXT("Next"))) DetailOffset=(DetailOffset+1)%detailPages;
    } else ui.text(x+82,footer+16,214,FString(titles[Page])+TEXT("   /   Tab for next"),Muted,Secondary,false,2);
    if(!HelpOpen) ui.tooltip();
}
