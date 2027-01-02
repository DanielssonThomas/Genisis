static constexpr int EntranceSchema=49;
static constexpr int JourneySchema=50;
static constexpr int PlantSchema=51;
static constexpr int LotSchema=52;
static constexpr int StoreSchema=53;
static constexpr int ExposureSchema=54;
static constexpr int TastingSchema=55;
static constexpr int CampMealSchema=56;
static constexpr int GardenSchema=57;
static constexpr int PreservationSchema=58;
static constexpr int GranarySchema=59;
static constexpr int AllowanceSchema=60;
static constexpr int YieldSchema=61;
static constexpr int MealSchema=62;
static constexpr int WildlifeSchema=63;
static constexpr int HuntingSchema=64;
static constexpr int FishingSchema=65;
static constexpr int KeeperSchema=66;
static constexpr int KitchenSchema=67;
static constexpr int CoastSchema=68;
static constexpr int CharterSchema=69;
static constexpr int SurveySchema=70;
static constexpr int DissentSchema=71;
static constexpr int TerritorySchema=72;
static constexpr int IncidentSchema=73;
static constexpr int ContactSchema=74;
static constexpr int ResidenceSchema=75;
static constexpr int TreatySchema=76;
static constexpr int AssociationSchema=77;
static constexpr int RoomSchema=78;
static constexpr int FamilySpaceSchema=79;
static constexpr int DoorwaySchema=80;
static constexpr int CurrentSchema=DoorwaySchema;
#include "Storage/PassageRecord.inl"
#include "Storage/AssociationRecord.inl"
#include "Storage/TreatyRecord.inl"
#include "Plans/ResidenceRecord.inl"
static int fishWidth(int schema){return schema<CoastSchema?coastBank:fishCount;}
// Historical count vectors end just before the old Unknown sentinel.
static int foodWidth(int schema){
    if(schema<HuntingSchema) return int(Inventory::FoodGroup::Meat);
    if(schema<FishingSchema) return int(Inventory::FoodGroup::Fish);
    return schema<KitchenSchema?int(Inventory::FoodGroup::Stew):int(Inventory::FoodGroup::Unknown);
}
static void foodCounts(Record& r,Inventory::Portions<Inventory::FoodGroup>& groups,int schema){
    if(schema<KitchenSchema && groups.count[int(Inventory::FoodGroup::Stew)])
        r.data.setstate(std::ios::failbit);
    for(int k=0;k<foodWidth(schema);++k) r(groups.count[k]);
}
static void foodKind(Record& r,Inventory::FoodGroup& group,int schema){
    using Inventory::FoodGroup;
    const int sentinel=foodWidth(schema);
    if(!r.reading && group==FoodGroup::Stew && schema<KitchenSchema){
        r.data.setstate(std::ios::failbit);
        return;
    }
    int value=group==FoodGroup::Unknown?sentinel:int(group);
    r(value);
    if(value<0 || value>sentinel) r.data.setstate(std::ios::failbit);
    else if(r.reading) group=value==sentinel?FoodGroup::Unknown:FoodGroup(value);
}
#include "Storage/ContactRecord.inl"
#include "Storage/GardenRecord.inl"
#include "Storage/WildlifeRecord.inl"
// Replay uses the inventory rules of the recorded schema.
void replayInventory(int schema){
    historicalKitchens=schema<KitchenSchema;
    historicalKeepers=schema<KeeperSchema;
    historicalFishing=schema<FishingSchema;
    historicalContact=schema<ContactSchema;
    historicalResidences=schema<ResidenceSchema;
    historicalTreaties=schema<TreatySchema;
    historicalIncidents=schema<IncidentSchema;
    historicalRooms=schema<RoomSchema;
    historicalFamilySpace=schema<FamilySpaceSchema;
    historicalDoors=schema<DoorwaySchema;
    historicalTerritory=schema<TerritorySchema;
    historicalCoast=schema<CoastSchema;
    historicalHunting=schema<HuntingSchema;
    historicalExposure=schema<ExposureSchema;
    historicalTasting=schema<TastingSchema;
    historicalCampMeal=schema<CampMealSchema;
    historicalGardens=schema<GardenSchema;
    historicalPreservation=schema<PreservationSchema;
    historicalGranaries=schema<GranarySchema;
    for(auto& p:people){
        if(p.historicalStores && schema>=StoreSchema) p.barrel=p.skills[Barrel];
        p.historicalMeals=schema<MealSchema;
        p.historicalStores=schema<StoreSchema;
        p.historicalFood=schema<LotSchema;
        if(p.historicalFood) p.lots.clear();
        else if(p.provisions) p.ensureLots();
    }
}
static constexpr int fixtureCount(int schema){
    return schema<40?Privy:schema<EntranceSchema?WovenFlap:ItemCount;
}
bool validJob(const History::Work& w,bool metal,int schema) const {
    if(w.at==-1) return w.worker==-1 && !w.job && !w.result;
    if(w.at<0 || w.at>time || w.worker<0 || w.worker>=size() || w.result<1) return false;
    auto& p=people[w.worker];
    if(metal && !p.bronzeCourses && w.job!=History::Brace && w.job!=History::Block) return false;
    if(!metal && !p.skills[StoneAxe]) return false;
    if(w.job>=0 && w.job<Construction::Occupied)
        return Construction::sequence[w.job].tool==Construction::Tool::Axe && w.result==1;
    if(metal) return w.result==1 && (w.job==History::Brace || w.job==History::Block ||
        (w.job>=100 && w.job<100+fixtureCount(schema) && kit[w.job-100].wood));
    return (w.job==History::Logs && w.result==2) || (w.job==History::Sticks && w.result<=3) ||
        (w.job==History::Reeds && w.result<=4);
}
void archiveHistory(Record& r,int schema){
    auto& h=history;
    auto work=[&](History::Work& w){r(w.at,w.worker,w.job,w.result);};
    work(h.stone);
    work(h.bronze);
    r(h.bronzeAt);
    r.list(h.discoveries,[&](History::Finding& d){r(d.at,d.worker,d.technique);},TechniqueCount+1);
    r.list(h.batches,[&](History::Batch& b){r(b.at,b.worker);},oreLots);
    r.list(h.setbacks,[&](History::Setback& s){r(s.lostAt,s.capability,s.restoredAt);});
    if(!r.reading || !r.data) return;
    h.stoneAt=h.stone.at;
    auto invalid=[&](){r.data.setstate(std::ios::failbit);};
    if(!validJob(h.stone,false,schema) || !validJob(h.bronze,true,schema)) return invalid();
    int prior=0;
    for(auto& d:h.discoveries){
        if(d.at<prior || d.at>time || d.worker<0 || d.worker>=size() || d.technique<0 ||
           d.technique>TechniqueCount || h.known[d.technique]) return invalid();
        auto& inventor=people[d.worker];
        bool learned=d.technique==TechniqueCount?inventor.metalworking:inventor.skills[d.technique];
        if(!learned) return invalid();
        h.known.set(d.technique);
        prior=d.at;
    }
    prior=0;
    std::vector<int> counts(size());
    for(auto& b:h.batches){
        if(b.at<prior || b.at>time || b.worker<0 || b.worker>=size() ||
           ++counts[b.worker]>people[b.worker].smelts) return invalid();
        prior=b.at;
    }
    if(h.bronzeAt < -1 || h.bronzeAt>time || (h.bronzeAt>=0 &&
       (h.batches.size()<2 || h.batches[1].at>h.bronzeAt || h.bronze.at<0 ||
        h.bronze.at>h.bronzeAt || h.bronzeAt<4*720))) return invalid();
    int last[History::Capabilities]={};
    prior=h.bronzeAt;
    for(auto& s:h.setbacks){
        if(h.bronzeAt<0 || s.capability<0 || s.capability>=History::Capabilities ||
           s.lostAt<prior || s.lostAt>time || last[s.capability]<0 || s.lostAt<last[s.capability] ||
           (s.restoredAt!=-1 && (s.restoredAt<s.lostAt || s.restoredAt>time))) return invalid();
        prior=s.lostAt;
        last[s.capability]=s.restoredAt;
        if(s.restoredAt<0) h.open[s.capability]=int(&s-h.setbacks.data());
    }
}

void archiveCharter(Record& r,Currency& c){
    r(c.exchanges,c.proposedAt,c.issuer,c.name,c.accepted,c.supporters,c.opponents);
}
void archivePayments(Record& r,CampCouncil& board){
    auto& c=board.currency;
    r(c.issued,c.retired,c.reserve,c.sales,c.declines);
    r.list(c.wallets,[&](int& n){r(n);},unsigned(size()));
    r.list(board.receipts,[&](UnitReceipt& a){
        r(a.sequence,a.at,a.action,a.actor,a.peer,a.agreement,a.species);
    },receiptLimit);
}
enum class Layout18 { Construction, Ecology };
static void profile(Record& r,Identity& p){
    r(p.id,p.style,p.rolls,p.name,p.female,p.locked);
    // Previous checkpoints stored floating-point attributes.
    for(int* stat:{&p.strength,&p.dexterity,&p.stamina,&p.skill}){
        double value=*stat;
        r(value);
        if(r.reading && std::isfinite(value)) *stat=int(std::round(std::clamp(value,0.,99.)));
    }
    r(p.colour,p.giving,p.forgive);
}
static void individual(Record& r,Person& p,int schema=CurrentSchema,Layout18 layout=Layout18::Ecology){
    // Older layouts have no offers. Return the goods to a projection only.
    if(!r.reading && schema<25 && p.offer.goods.units){
        auto previous=p;
        previous.returnOffer();
        individual(r,previous,schema,layout);
        return;
    }
    profile(r,p);
    if(schema>=32) r(p.family,p.formerName);
    if(schema>=19 || (schema==18 && layout==Layout18::Construction)){
        auto& a=p.project;
        r(a.design,a.orientation,a.revisit,a.lastChange,a.fitted,a.stone,a.cord,
          a.practice,a.trips,a.defects,a.mending,a.fraction,a.condition,a.risk,
          a.prepare,a.reinforced,a.repaired,a.choice);
    }
    if(schema>=21){
        auto& bay=p.project.extension;
        r(bay.side,bay.work,bay.wood,bay.deliveries,bay.guest);
    }
    if(schema>=23 && p.project.claimed()){
        auto& a=p.project;
        auto& bay=a.extension;
        auto recordRoom=[&](Construction::RoomStructure& room){
            // The footing condition is already in the corresponding room header.
            r(room.moisture,room.mold,room.rot);
            for(auto* part:{&room.supports,&room.walls,&room.roof})
                r(part->condition,part->moisture,part->mold,part->rot);
        };
        if(schema>=28) r(a.repairJob,a.shored,a.braces,bay.shored,bay.braces);
        recordRoom(a);
        if(bay.side){
            r(bay.condition,bay.defects);
            recordRoom(bay);
        }
    }
    if(schema>=19) r(p.cargo,p.deliveries,p.packWood.count,p.jobWood.count,p.project.fittings.count);
    if(schema>=41) r(p.dressedStone,p.project.masonry);
    if(schema>=39) r(p.copper,p.tin,p.bronze,p.bronzeAxes,p.seams,p.metalworking,p.metalTrials,p.smelts,p.axesMade,p.bronzeCourses);
    if(schema>=TreatySchema) r(p.silver);
    r(p.pos.x,p.pos.y,p.site.x,p.site.y,p.wet,p.cold,p.task,p.helped,p.helpedAt,p.wood,
      p.source,p.partner,p.bed,p.until,p.retry,p.memory,p.work,p.seen,p.known,p.discovered,
      p.guest,p.priorityUntil,p.firstUse,p.mealAt,p.taste,p.reason,p.last);
    r(p.thirst,p.hunger,p.tired,p.social,p.trust,p.load,p.slowUntil,p.provisions,p.divert,p.bankSide);
    if(schema>=12){
        r(p.skills,p.clues,p.trials,p.failures,p.teacher,p.water,p.foodExpiry,p.harvestAt);
        if(p.water<0 || p.water>2 || p.foodExpiry<0 || p.harvestAt<0) r.data.setstate(std::ios::failbit);
    } else {
        // Old saves ended immediately after the joint housing design.
        constexpr int oldDesign=7;
        std::bitset<oldDesign+1> learned,observed;
        if(!r.reading) for(int k=0;k<=oldDesign;k++){
            int source=k==oldDesign?int(Footings):k;
            learned[k]=p.skills[source];
            observed[k]=p.clues[source];
        }
        r(learned,observed);
        auto restoreCounts=[&](int* values){
            for(int k=0;k<oldDesign;k++) r(values[k]);
            r(values[Footings]);
        };
        restoreCounts(p.trials);
        restoreCounts(p.failures);
        restoreCounts(p.teacher);
        if(r.reading) for(int k=0;k<=oldDesign;k++){
            int target=k==oldDesign?int(Footings):k;
            p.skills[target]=learned[k];
            p.clues[target]=observed[k];
        }
        if(r.reading) for(int k=StoneAxe;k<Footings;k++)
            p.clues[k]=p.skills[recipes[k].prerequisite];
    }
    if(schema>=31){
        auto& f=p.project.fire;
        r(f.number,f.source,f.phase,f.seconds,f.mainDamage,f.bayDamage);
    }
    if(schema>=29) r(p.careSeconds);
    if(schema>=30){
        auto& today=p.intake;
        auto& day=p.supplies;
        foodCounts(r,p.food,schema);
        r(p.drinks.count);
        foodKind(r,p.cooking,schema);
        foodCounts(r,today.consumed,schema);
        r(today.safeDrinks,today.firstDay,today.missed,
          day.work,day.surplusDays,day.grown,day.collected,day.eaten,day.drunk);
    }
    r(p.stone,p.fibre,p.sticks,p.injury,p.collapse,
      p.detours,p.visits,p.house,p.host,p.proposal,p.trip,p.nextTalk,p.nextStudy,p.obligation,
      p.roomTime,p.riverTrips,p.styleRoof,p.styleWall,p.styleFloor,p.styleTrim,p.pack,p.tool,
      p.consent,p.localRain,p.mood,p.comfort,p.protection,p.crowding,p.joy);
    // A bitset extractor also accepts short fields. Require the exact width
    // so a changed schema header cannot shift a fixture into a job field.
    const int width=fixtureCount(schema);
    if(r.reading){
        std::string bits;
        if(!(r.data>>std::setw(width+1)>>bits) || int(bits.size())!=width ||
           bits.find_first_not_of("01")!=std::string::npos){
            r.data.setstate(std::ios::failbit);
            return;
        }
        p.furniture=std::bitset<ItemCount>(bits);
    }else {
        if(schema<EntranceSchema && (hasEntrance(p) || hasEntranceWork(p))){
            r.data.setstate(std::ios::failbit);
            return;
        }
        r.data<<p.furniture.to_string().substr(ItemCount-width)<<' ';
    }
    r(p.job.type,p.job.other,p.job.skill,p.job.remaining,p.story,p.status,p.goal,p.symptom);
    if(schema>=33) r(p.payer,p.offer.priced);
    if(schema>=26) r(p.rack.stone,p.rack.fibre,p.rack.sticks,p.rack.packWood.count);
    if(schema>=25){
        auto& a=p.offer;
        auto& batch=a.goods;
        r(batch.units);
        if(batch.units){
            if(schema>=30){foodCounts(r,batch.food,schema);r(batch.drinks.count);}
            r(batch.kind,batch.expiry,batch.species.count,a.claimant,a.deadline,a.awaitingReply);
            if(schema>=SurveySchema) r(a.marker);
            r.list(a.permitted,[&](int& actor){r(actor);},r.reading?unsigned(r.actorSlots):RosterReadLimit);
        }
    }
    if(schema<12 && r.reading){
        if(p.job.type==Design) p.job.skill=Footings;
        p.tool=false;
    }
    if(schema>=24) r(p.departed);
    if(schema>=37)
        r(p.deathCause,p.diedAt,p.rescue,p.dressed,p.losses,p.mourns,p.learnedAt,p.pauseDue);
    if(schema>=35)
        r(p.bornAt,p.parents[0],p.parents[1],p.generation,p.carer,p.lastHelper,p.lastCare,p.unmet);
    if(schema>=36){
        auto& f=p.gestation;
        r(f.at,f.peer,f.roll,f.odds,f.femaleAtAttempt,f.started,f.pending,f.lost,f.shelter,f.helper,f.review);
    }
    if(schema>=43) r(p.gestation.delivered,p.nameRecord);
    if(schema>=DissentSchema) r(p.gameReport);
    for(auto& link:p.ties) r(link.trust,link.thanks,link.anger,link.breach,link.apology,link.evidence);
}
void archiveParty(Record& r,CampCouncil& board){
    auto& plan=board.groupPlan;
    r(plan.planner,plan.goal,board.nextParty);
    r.list(plan.members,[&](Assignment& a){
        r(a.actor,a.kind,a.node,a.start,a.priority,a.target.x,a.target.y,a.running,a.paused,a.finished);
    },unsigned(size()));
}
void archiveCamps(Record& r,int schema){
    r.list(otherCouncils,[&](CampCouncil& board){
        r(board.leader,board.government);
        archiveParty(r,board);
        archiveCharter(r,board.currency);
        archivePayments(r,board);
    },2);
    if(!r.data || otherCouncils.empty()) return;
    r(meetingCamp);
    if(r.reading) homeCamp.resize(size());
    r.slots(homeCamp,size());
    if(!r.data || meetingCamp<0 || meetingCamp>=campCount() ||
       std::any_of(homeCamp.begin(),homeCamp.end(),[&](int c){return c<0 || c>=campCount();})){
        r.data.setstate(std::ios::failbit);
        return;
    }
    if(r.reading) history.localBronze.resize(campCount());
    for(int c=0;c<campCount();++c){
        auto& w=history.localBronze[c];
        r(w.at,w.worker,w.job,w.result);
        if(!r.reading) continue;
        auto& first=history.bronze;
        if(!campSize(c) || !validJob(w,true,schema) ||
           (w.at>=0 && (campOf(w.worker)!=c || first.at<0 || w.at<first.at)) ||
           (first.at>=0 && campOf(first.worker)==c &&
            (w.at!=first.at || w.worker!=first.worker || w.job!=first.job || w.result!=first.result))){
            r.data.setstate(std::ios::failbit);
            return;
        }
    }
}
bool validCouncils() const {
    for(int c=0;c<campCount();++c){
        auto& board=council(c);
        if(!validCharter(c) || !validSurvey(c) || !validLimit(c)) return false;
        if(board.leader< -1 || (board.leader>=0 && (!adult(board.leader) || campOf(board.leader)!=c)) ||
           board.nextParty<0 || (board.nextParty>time && board.nextParty-time>60) ||
           !validPlan(board.groupPlan,c)) return false;
    }
    return true;
}
// The preceding aggregate is retained for historical projections. Verify
// every unit and its nutrition against the lot extension on current reads.
void archiveLots(Record& r,Inventory::Lots& lots,const Inventory::ExposureLedger& exposure,int units,int expiry,
                        const Inventory::Portions<Inventory::FoodGroup>& groups,int schema) const {
    using namespace Inventory;
    if(!r.data || !units) return;
    if(schema<LotSchema){
        if(r.reading && groups.valid(units)) lots=legacyLots(units,expiry,groups);
        return;
    }
    Lots convertedLots;
    if(!r.reading && lots.empty()) convertedLots=legacyLots(units,expiry,groups);
    else if(!r.reading && (exposure.rot || exposure.mold)) convertedLots=exposure.view(lots);
    auto& records=convertedLots.empty()?lots:convertedLots;
    Portions<FoodGroup> observed;
    const FoodLot* previous=nullptr;
    r.list(records,[&](FoodLot& lot){
        r(lot.units,lot.expiry);
        foodKind(r,lot.group,schema);
        r(lot.plant,lot.harvested,lot.preparation);
        if(schema>=ExposureSchema) r(lot.rot,lot.mold);
        if(schema>=FishingSchema && lot.group==FoodGroup::Fish){
            r(lot.fish);
            if(lot.fish<0 || lot.fish>=fishWidth(schema) || lot.harvested<0 ||
               lot.expiry<=0 || lot.expiry-lot.harvested>fishKinds[lot.fish].shelfLife ||
               lot.preparation!=Preparation::Fresh) r.data.setstate(std::ios::failbit);
        }
        if(schema>=HuntingSchema && lot.group==FoodGroup::Meat){
            r(lot.game);
            if(lot.game<Hare || lot.game>Fox || lot.harvested<0 || lot.expiry<=0 ||
               lot.expiry-lot.harvested>600 || lot.preparation!=Preparation::Fresh)
                r.data.setstate(std::ios::failbit);
        }
        if(!r.data || lot.rot<0 || lot.mold<0 || lot.rot>100LL*time || lot.mold>100LL*time ||
           (!lot.expiry && (lot.rot || lot.mold)) || lot.units<=0 || lot.units>units || lot.expiry<0 ||
           lot.harvested< -1 || lot.harvested>time || (lot.expiry && lot.harvested>=lot.expiry) ||
           (lot.preparation!=Preparation::Unknown && lot.preparation!=Preparation::Fresh &&
            lot.preparation!=Preparation::WoodlandFood &&
            !(schema>=KitchenSchema && lot.preparation==Preparation::Stewed &&
              lot.group==FoodGroup::Stew && lot.plant==PlantSpecies::Unknown &&
              lot.expiry>0 && lot.harvested>=0) &&
            !(schema>=PreservationSchema && preservedFruit(lot)) &&
            !(schema>=CampMealSchema && lot.preparation==Preparation::FireCooked &&
              lot.group==woodlandRecipe.output && lot.harvested>=0 &&
              lot.plant==PlantSpecies::Embercap && lot.plant==productSpecies(woodlandRecipe.input) &&
              lot.expiry>0 && lot.expiry-lot.harvested<=woodlandRecipe.shelfLife)) ||
           (lot.group==FoodGroup::Stew && lot.preparation!=Preparation::Stewed) ||
           lot.group<FoodGroup::Fruit || lot.group>FoodGroup::Unknown ||
           lot.plant<PlantSpecies::Unknown || lot.plant>=PlantSpecies::Count || (schema<YieldSchema && lot.plant>=PlantSpecies::Apple) ||
           (schema<GardenSchema && lot.plant>=PlantSpecies::Pea && lot.plant<=PlantSpecies::Bean) ||
           (lot.plant!=PlantSpecies::Unknown &&
            !((lot.group==FoodGroup::Fruit && plantSpec(lot.plant).product==Berries) ||
              (lot.group==FoodGroup::Fungi && plantSpec(lot.plant).product==Fungi) ||
              (lot.group==FoodGroup::Pulses && plantSpec(lot.plant).product==CultivatedPulses) ||
              (lot.group==FoodGroup::Roots && plantSpec(lot.plant).product==CultivatedRoots))) ||
           (previous?lot.before(*previous):expiry!=lot.expiry)){
            r.data.setstate(std::ios::failbit);
            return;
        }
        units-=lot.units;
        observed.add(lot.group,lot.units);
        previous=&lot;
    },unsigned(units));
    if(units || !std::equal(std::begin(groups.count),std::end(groups.count),observed.count))
        r.data.setstate(std::ios::failbit);
}
void archive(Record& r,int schema=CurrentSchema,Layout18 layout=Layout18::Ecology,int slotLimit=PublicPopulation){
    r(seed,biome,equal,legacy,regeneration,time,start,end,weather,intensity,mud,pairs,revision,feed,rng,trialsRng);
    // Only catalogue rows are editable. Fixed entrance bills come from defaults().
    const int definitions=std::min(fixtureCount(schema),int(WovenFlap));
    for(int k=0;k<definitions;++k){
        auto& d=kit[k];
        r(d.id,d.wood,d.stone,d.fibre,d.capacity,d.footprint,d.protection,d.comfort,d.tag);
    }
    for(auto& site:resources) r(site.x,site.y);
    if(schema>=FishingSchema){
        for(int k=0;k<fishWidth(schema);++k){
            auto& stock=shoals[k];
            const auto& type=fishKinds[k];
            r(stock.units,stock.ready);
            if(stock.units<0 || stock.units>type.capacity || stock.ready<0 ||
               (stock.units<type.capacity)!=bool(stock.ready) || stock.ready>1LL*time+type.interval)
                r.data.setstate(std::ios::failbit);
        }
    }
    if(schema>=30) r(spring.units,spring.ready,springWaste,coverage.eligible,coverage.covered,coverage.streak,coverage.repeatedMiss);
    if(schema>=16) r(bankStone);
    if(schema>=17) r(terrainVersion);
    else if(r.reading) terrainVersion=0;
    const int maxTerrain=schema>=59?ContinentalTerrain:schema>=45?CampTerrain:(schema>=18?2:1);
    if(!r.data || (schema<17 && terrainVersion==CampTerrain) ||
       (schema>=17 && (terrainVersion<0 || terrainVersion>maxTerrain)) ||
       (schema==18 && layout==Layout18::Construction && ecology())){
        r.data.setstate(std::ios::failbit);
        return;
    }
    if(schema>=18 && ecology()){
        r(density,scree);
        for(auto& c:harvest) r(c.units,c.ready);
        for(auto& location:patches) r(location.x,location.y);
        for(auto& id:plantIds){
            if(schema>=PlantSchema) r(id);
            else if(r.reading) id=PlantSpecies::Unknown;
        }
    }
    r.list(trees,[&](Tree& t){
        r(t.pos.x,t.pos.y,t.stock,t.owner);
        if(schema>=19 || (schema==18 && ecology())) r(t.species,t.ready);
    });
    r.list(agreements,[&](Agreement& a){
        r(a.id,a.kind,a.from,a.to,a.started,a.finished,a.outcome);
        if(schema>=22) r(a.care);
        if(schema>=27 && a.kind==SharedHome) r(a.deliveriesMade);
    });
    if(schema>=32) r.list(nameTalks,[&](NameTalk& talk){
        r(talk.home,talk.child,talk.turns,talk.last,talk.declined,talk.automatic);
        for(auto& offer:talk.offers) r(offer.first,offer.second);
    },RosterReadLimit*2);
    // The slot count bounds every actor dimension, including relationship
    // rows. Never allocate a nested row from an independent length.
    int count=size();
    r(count);
    if(!r.data || count<1 || count>(schema<24?LegacySlots:slotLimit) ||
       (!r.reading && schema<24 && !publicRoster())){
        r.data.setstate(std::ios::failbit);
        return;
    }
    int width=schema<24?LegacySlots:count;
    if(r.reading) resizeRoster(count);
    r.actorSlots=schema<24?0:count;
    for(auto& p:people){
        if(schema<24) p.ties.resize(width);
        individual(r,p,schema,layout);
        // The opening roster already exists at tick one, matching intake.
        if(schema<35 && r.reading) founder(p,time>1?time:0);
        p.ties.resize(count);
        if(!r.data) return;
    }
    if(schema<12 && r.reading) for(auto& p:people) if(p.provisions) p.foodExpiry=time+600;
    if(schema>=2){
        r(decisions,modelDecisions);
        for(int i=0;i<size();i++){
            auto& offer=inbox[i];
            r(sourceLabel[i],publicReason[i],offer.sender,offer.expires,offer.choice.action,offer.choice.target);
        }
        r.list(events,[&](Event& e){r(e.at,e.actor,e.other,e.topic,e.count,e.location.x,e.location.y,e.text);});
    }
    if(schema>=13){
        usage.archive(r,width);
        for(auto& p:people) r(p.sleptWell);
    }
    if(!r.reading && schema>=WildlifeSchema) prepareWildlife();
    if(schema>=12) wildRecord(r,schema,width);
    if(schema>=WildlifeSchema && r.data) recordAnimalFamilies(r);
    if(schema>=14) r.slots(stimulusUntil,width);
    if(schema>=15) for(auto& p:people){
        r(p.outfit);
        if(p.outfit<Outfit::Summer || p.outfit>Outfit::Unclothed) r.data.setstate(std::ios::failbit);
    }
    if(schema>=11) for(int i=0;i<size();i++){
        auto& crowd=crowds[i];
        r(crowd.goal.x,crowd.goal.y,crowd.best,crowd.blocked,crowd.pass);
    }
    if(schema>=10){
        r(exchange,subject,guideNode,accepted);
        for(int i=0;i<size();++i) r(trips[i].guide,trips[i].kind,trips[i].node,trips[i].deadline);
    }
    if(schema>=9) for(int i=0;i<size();++i)
        r.list(reflections[i],[&](Reflection& entry){
            r(entry.at,entry.other,entry.delta,entry.line,entry.action,entry.thought,entry.cause);
        });
    if(schema>=8){
        r(leader,extraReplies,government);
        for(int k=0;k<size();k++) r(workPlan[k],ballots[k]);
    }
    if(schema>=7){
        r(visitors,approaching,noticed);
        for(int i=0;i<size();i++) r(facing[i]);
    }
    if(schema>=6){
        r(finishedSpeaking);
        for(auto& actor:people) r(actor.voiceId);
    } else if(r.reading){
        for(auto& actor:people) actor.assignVoice(seed*2654435761u);
    }
    if(schema>=4){
        r(fireside,session,turn,turns,initiator,listener,third,hold);
        for(int i=0;i<size();i++) r(warned[i],cooldown[i],intentUntil[i],destination[i].x,destination[i].y);
        r.list(transcript,[&](Line& line){r(line.at,line.session,line.actor,line.other,line.tone,line.choice,line.words);if(schema>=5) r(line.replyTo);
            if(schema>=8) r(line.proposal,line.ballot);
            if(schema>=7) r(line.audience);
            else if(r.reading && line.session==session)
                for(int i=0;i<size();i++) if(participant(i)) line.audience.add(i);});
    }
    if(schema>=3){
        r(lastAgreement,phaseIndex);
        for(auto& d:digest) r(d.day,d.counts);
        for(auto& p:people) for(auto& landmark:p.landmarks) r(landmark);
    } else if(r.reading){
        lastAgreement=int(agreements.size());
        for(auto& e:events) if(e.at>=0 && e.topic>=0 && e.topic<8) countReport(e.at,e.topic,e.count);
        trimReports();
    }
    if(schema>=42) archiveHistory(r,schema);
    if(schema>=44) archiveCharter(r,currency);
    if(schema>=45) archivePayments(r,*this);
    if(schema>=46) archiveCamps(r,schema);
    if(schema>=39) r(deposits[0].units,deposits[1].units,freshBatches);
    if(schema>=20) archiveParty(r,*this);
    if(schema>=47) recordGear(r,schema);
    if(schema>=48) archiveTitles(r);
    if(schema>=JourneySchema) for(auto& actor:people){
        auto& j=actor.journey;
        r(j.source,j.started,j.finished,j.seconds,j.units,j.delivered,j.metres,j.outbound,j.inbound);
    }
    for(auto& actor:people){
        if(!r.data) return;
        if(schema>=KitchenSchema){
            r(actor.bronzePot,actor.simmering);
            if(actor.bronzePot && !actor.metalworking) r.data.setstate(std::ios::failbit);
        }else if(actor.bronzePot || actor.simmering) r.data.setstate(std::ios::failbit);
        if(schema>=FishingSchema){
            r(actor.rod,actor.casts);
            if(actor.casts<0 || actor.casts>castingLimit || (!actor.rod && actor.casts))
                r.data.setstate(std::ios::failbit);
        }
        if(schema>=HuntingSchema){
            r(actor.hides,actor.bones,actor.huntAttempts,actor.huntCatches,actor.poorHunts,actor.lastHunt);
            if(actor.hides<0 || actor.bones<0 || actor.huntAttempts<0 || actor.huntCatches<0 ||
               actor.hides>3LL*nextAnimal || actor.bones>5LL*nextAnimal ||
               actor.huntAttempts>std::numeric_limits<int>::max()-2 ||
               actor.huntCatches>actor.huntAttempts || actor.poorHunts<0 || actor.poorHunts>5 ||
               actor.lastHunt< -1 || actor.lastHunt>time) r.data.setstate(std::ios::failbit);
        }
        if(schema>=MealSchema){
            auto& today=actor.intake;
            r(actor.seasoning,actor.cookingMethod,actor.cookingStale,today.kcal);
            r.list(today.recent,[&](Inventory::MealRecord& meal){
                foodKind(r,meal.group,schema);
                r(meal.preparation,meal.stale,meal.seasoned,meal.hot);
                if(schema<KitchenSchema && meal.preparation==Preparation::Stewed)
                    r.data.setstate(std::ios::failbit);
            },Inventory::Intake::historySize);
            if(!r.data) return;
            Inventory::MealRecord pending{actor.cooking,actor.cookingMethod,false,false,true};
            if((actor.cookingMethod!=Preparation::Unknown || actor.cookingStale) &&
               (actor.job.type!=80 || actor.cookingOutside() || !pending.valid())){
                r.data.setstate(std::ios::failbit);
                return;
            }
            if((schema<KitchenSchema && actor.cookingMethod==Preparation::Stewed) ||
               (actor.simmering && (actor.job.type!=80 || actor.job.skill!=Meal || !actor.skills[Meal] ||
                 actor.cookingOutside() || actor.cookingMethod!=Preparation::Unknown || actor.cookingStale ||
                 actor.cooking!=Inventory::FoodGroup::Unknown || !actor.metalworking)))
                r.data.setstate(std::ios::failbit);
            if(!today.validMeals()) r.data.setstate(std::ios::failbit);
        }
        if(schema>=TastingSchema) r(actor.triedWoodland);
        if(schema>=CampMealSchema){
            auto& lot=actor.campInput;
            r(lot.units);
            if(lot.units){
                r(lot.expiry,lot.plant,lot.harvested,lot.rot,lot.mold);
                if(preservationJob(actor.job.type)){
                    if(schema<PreservationSchema) r.data.setstate(std::ios::failbit);
                    else {foodKind(r,lot.group,schema);r(lot.preparation);}
                }else if(r.reading){
                    lot.group=woodlandRecipe.output;
                    lot.preparation=productSpec(woodlandRecipe.input).preparation;
                }
            }
        }
        else if(actor.cookingOutside()) r.data.setstate(std::ios::failbit);
        if(schema>=GardenSchema) recordGarden(r,actor,time);
        if(schema>=ExposureSchema){
            r(actor.wastedFood);
            if(actor.wastedFood<0 || actor.wastedFood>1LL*time*std::numeric_limits<int>::max()){
                r.data.setstate(std::ios::failbit);
                return;
            }
        }
        if(schema>=StoreSchema){
            auto& rack=actor.rack;
            r(actor.barrel,actor.mealAgreement,rack.provisions,rack.foodExpiry);
            foodCounts(r,rack.food,schema);
            if(!r.data || (actor.barrel && !actor.skills[Barrel]) || actor.mealAgreement<0 ||
               rack.provisions<0 || rack.provisions>rackCapacity || (!rack.provisions && rack.foodExpiry)){
                r.data.setstate(std::ios::failbit);
                return;
            }
            if(rack.provisions) archiveLots(r,rack.lots,rack.exposure,rack.provisions,rack.foodExpiry,rack.food,schema);
        }else if(r.reading) actor.barrel=actor.skills[Barrel];
        if(schema>=GranarySchema){
            std::set<int> owners;
            r.list(actor.granary,[&](Person::GranaryBin& bin){
                auto& b=bin.goods;
                r(bin.owner,b.units,b.expiry);
                foodCounts(r,b.food,schema);
                if(!r.data || bin.owner<0 || bin.owner>=size() || bin.owner==actor.id-1 ||
                   !owners.insert(bin.owner).second || b.units<1 || b.units>rackCapacity ||
                   b.expiry<0 || !b.food.valid(b.units)){
                    r.data.setstate(std::ios::failbit);
                    return;
                }
                archiveLots(r,b.lots,b.exposure,b.units,b.expiry,b.food,schema);
            },rackCapacity);
        }else if(!actor.granary.empty()) r.data.setstate(std::ios::failbit);
        archiveLots(r,actor.lots,actor.exposure,actor.provisions,actor.foodExpiry,actor.food,schema);
        auto recordBatch=[&](Inventory::Batch& b){
            if(b.kind==Good::Food) archiveLots(r,b.lots,b.exposure,b.units,b.expiry,b.food,schema);
        };
        recordBatch(actor.offer.goods);
        for(auto& d:actor.deposits){
            recordBatch(d.goods);
            if(r.reading) actor.scheduleExpiry(d.goods.expiry);
        }
    }
    if(schema>=AllowanceSchema){
        auto& a=allowance;
        r(a.limit,a.day,a.last);
        long long calls=0,denied=0;
        r.list(a.camps,[&](Allowance::Counts& row){
            r(row.calls,row.deferred);
            if(!r.data || row.calls<0 || row.deferred<0 || row.deferred>=1000000000000000LL){
                r.data.setstate(std::ios::failbit);
                return;
            }
            calls+=row.calls;
            denied+=row.deferred;
        },unsigned(campCount()));
        if(!r.data || a.limit<0 || a.day< -1 || a.day>time/720 || a.last< -1 || a.last>=size() ||
           (a.day==-1?(!a.camps.empty() || a.last!=-1):
            (int(a.camps.size())!=campCount() || !calls || calls>a.limit || (denied && calls<a.limit) || a.last<0)))
            r.data.setstate(std::ios::failbit);
    }
    if(schema>=YieldSchema && continental()) r(regionalYields);
    else if(r.reading) regionalYields=false;
    if(regionalYields){
        if(trees.size()<90 || (!r.reading && deposits.size()!=4)){r.data.setstate(std::ios::failbit);return;}
        for(auto& site:orchard){
            auto& t=trees[site.stand];
            r(t.fruit,t.crop.units,t.crop.ready);
            if(t.fruit!=site.fruit){
                r.data.setstate(std::ios::failbit);
                return;
            }
        }
        if(r.reading) deposits.resize(4);
        for(int k=2;k<4;++k){
            auto& seam=deposits[k];
            seam.kind=outcrops[k-2].ore;
            r(seam.pos.x,seam.pos.y,seam.units);
        }
        for(auto& p:people) r(p.outerSeams);
    }
    if(schema>=CharterSchema) for(int c=0;c<campCount();++c){
        auto& law=council(c).charter;
        r(law.duties,law.firstDuty,law.form,law.yes,law.enrolled,law.question,law.unanimous,law.pause,law.work,law.stock);
        r.list(law.officers,[&](int& slot){r(slot);},3);
        r(law.dispute,law.target);
        if(schema>=DissentSchema){
            auto& limit=council(c).gameLimit;
            r(limit.yes,limit.voters,limit.until,limit.workVotes,limit.witnesses,limit.duration);
        }
        if(schema>=SurveySchema){
            r(law.workUntil,law.stockUntil);
            auto& board=council(c);
            auto& book=board.trailSurvey;
            r(board.groupPlan.civic,book.yes,book.voters,book.limit,book.until,book.stockYes,book.allowance,
              book.reserved,book.used,book.markers.count,book.installed,book.workVotes,book.stockVotes);
        }else if(r.reading && (law.work || law.stock)){
            if(time>std::numeric_limits<int>::max()-Charter::term){r.data.setstate(std::ios::failbit);return;}
            if(law.work) law.workUntil=time+Charter::term;
            if(law.stock) law.stockUntil=time+Charter::term;
        }
    }
    if(schema>=TerritorySchema && r.data) archiveTerritory(r);
    if(schema>=IncidentSchema && r.data) archiveIncidents(r);
    if(schema>=ContactSchema && r.data) archiveContacts(r);
    if(schema>=ResidenceSchema && r.data) archiveResidences(r);
    if(schema>=TreatySchema && r.data) archiveTreaties(r);
    if(schema>=AssociationSchema && r.data) archiveAssociations(r);
    if(schema>=RoomSchema && r.data) for(auto& actor:people){
        auto& project=actor.project;
        r(project.spacious,project.extension.spacious);
    }
    if(schema>=DoorwaySchema && r.data) archivePassages(r);
}
std::string snapshot(int schema=CurrentSchema){
    if(schema<DoorwaySchema && std::any_of(passages.begin(),passages.end(),[](auto& d){return d.moving();})) return {};
    if(schema<AssociationSchema && (!associations.empty() ||
       std::any_of(agreements.begin(),agreements.end(),[](auto& a){return a.kind==PoliticalPact;}))) return {};
    if(schema<ContactSchema && !introductions.empty()) return {};
    if(schema<ResidenceSchema && !residences.empty()) return {};
    if(schema<TreatySchema && continental() && std::any_of(people.begin(),people.end(),[](auto& p){
        return p.site.distance({})>800;
    })) return {};
    if(schema<TreatySchema && (!treaties.empty() ||
       std::any_of(agreements.begin(),agreements.end(),[](auto& a){return a.kind==SilverShift;}) || silverLeft!=SilverReserve ||
       std::any_of(people.begin(),people.end(),[](auto& p){
           return p.job.type==MineSilver || p.silver || p.offer.goods.kind==Good::Silver ||
               std::any_of(p.deposits.begin(),p.deposits.end(),[](auto& d){return d.goods.kind==Good::Silver;});
       }) ||
       std::any_of(inbox.begin(),inbox.end(),[](auto& offer){return treatyAction(offer.choice.action);}))) return {};
    if((regionalYields && schema<YieldSchema) || (continental() && schema<59) || (schema<46 && campCount()>1)) return {};
    if(schema<DissentSchema){
        for(auto& p:people) if(p.gameReport>=0) return {};
        for(int c=0;c<campCount();++c) if(council(c).gameLimit.voters) return {};
    }
    if(schema<SurveySchema){
        for(int c=0;c<campCount();++c) if(council(c).groupPlan.civic) return {};
        for(auto& actor:people) if(actor.offer.marker) return {};
    }
    Record out;
    out.data<<"Genisis 2 "<<schema<<" 0 0 ";
    archive(out,schema,Layout18::Ecology,RosterReadLimit);
    if(!out.data) return {};
    return out.data.str()+" EndOfCamp";
}
// Check cross-references only after all indices are known to be safe.
bool validWork(int i,int schema) {
    auto& p=people[i];
    auto& job=p.job;
    if(!validHearthFire(p)) return false;
    if(p.partner==i || p.guest==i || p.bed==i || job.other==i) return false;
    if(p.collapse<0 || p.collapse>18 || (p.collapse>0 && p.task!=Rest)) return false;
    if(p.careSeconds<0 || p.careSeconds>CareLimit || p.careSeconds+p.collapse>18 || (!p.collapse && p.careSeconds)) return false;
    if(p.project.claimed()){
        if(p.wood<Construction::used(p.work) || (p.task==Build && !ready(p))) return false;
    }else{
        if(p.work<180 && p.work>0 && p.wood!=6) return false;
        if(p.task==Build && (p.wood!=6 || p.work>=180)) return false;
    }
    if(p.wood<0 || p.wood>6 || p.sticks<0 || p.fibre<0 || p.stone<0 || p.provisions<0) return false;
    auto& bay=p.project.extension;
    if(bay.side && (p.work!=180 || !p.project.claimed() || (p.house!=Hut && p.house!=Cabin) ||
       p.project.plan().room!=p.house || !p.furniture[Roll] ||
       bay.wood<Construction::used(bay.work) || p.load>6-bay.wood)) return false;
    if(!bay.side && (bay.work || bay.wood || bay.guest>=0)) return false;
    if(bay.guest>=0 && (bay.guest==i || p.guest==bay.guest || bay.work!=180 || people[bay.guest].bed!=i)) return false;
    if(p.task==Gather && (p.stock()>=6 || p.progress()==180)) return false;
    if(p.task==Deliver && p.stock()>=6) return false;
    if(p.guest>=0 && people[p.guest].bed!=i) return false;
    if(p.bed>=0 && !hosts(p.bed,i)) return false;
    if(p.task==Study && (p.trip<2 || p.trip>4)) return false;
    bool joint=p.task==Lift || p.task==Carry;
    if(joint!=(p.partner>=0)) return false;
    if(joint){
        auto& q=people[p.partner];
        if(q.partner!=i || q.task!=p.task || (p.source>=0)==(q.source>=0)) return false;
        if(p.source>=0 && (p.wood>3 || p.work==180 || p.guest!=p.partner || q.bed!=i || !p.obligation ||
            (p.task==Lift && trees[p.source].stock<3))) return false;
    }
    const bool solo=p.task==Gather || (p.task==Study && p.trip==4);
    if((p.source>=0)!=(solo || (joint && p.guest==p.partner))) return false;
    if(solo && trees[p.source].stock<=0) return false;
    int expected=p.task==Deliver?1:p.task==Carry && p.source>=0?3:0;
    if(p.task==Deliver && (p.skills[StoneAxe] || (p.project.claimed() && p.project.trips>=3)) && p.stock()<=4 && p.load==2) expected=2;
    if(p.load!=expected) return false;
    if(p.obligation){
        auto* a=fact(p.obligation);
        if(!a || a->outcome || a->from==a->to || (a->from!=i && a->to!=i)) return false;
        if(a->kind==Ask){
            if(a->from!=i || (joint && a->to!=p.partner)) return false;
        } else if(job.other<0 || a->kind!=job.type ||
                  (a->from==i?a->to:a->from)!=job.other) return false;
    }
    const auto& input=p.campInput;
    if(input.units<0 || input.units>1) return false;
    if(auto recipe=preservationJob(job.type)){
        return schema>=PreservationSchema && fireside && adult(i) && job.other==-1 && job.skill==Meal &&
            job.remaining>0 && job.remaining<=recipe->seconds && p.skills[Meal] && (!recipe->fuel || p.skills[Fire]) &&
            p.task==Think && !p.load && p.source<0 && p.partner<0 && !p.collapse && !p.obligation &&
            input.units==1 && freshFruit(input) && p.cooking==Inventory::FoodGroup::Unknown && input.expiry>time &&
            input.harvested<=time && input.rot>=0 && input.mold>=0 &&
            input.rot<=100LL*time && input.mold<=100LL*time;
    }
    if(p.cookingOutside() && (schema<CampMealSchema || !fireside || job.type!=80 ||
       job.other!=-1 || p.task!=Think || !p.skills[Meal] || !p.skills[Fire] || !p.triedWoodland ||
       job.remaining>woodlandRecipe.seconds || input.plant!=PlantSpecies::Embercap ||
       p.cooking!=Inventory::FoodGroup::Fungi || input.expiry<=time || input.harvested<0 ||
       input.harvested>time || input.rot<0 || input.mold || input.rot>100LL*(time-input.harvested) ||
       input.plant!=productSpecies(woodlandRecipe.input) ||
       input.expiry!=1LL*input.harvested+woodlandRecipe.shelfLife-input.rot/100)) return false;
    if(job.type==-1) return job.other==-1 && !job.remaining && job.skill==-1;
    if(job.remaining<=0 || p.partner>=0 || p.source>=0 || p.load || p.collapse || p.task==Study) return false;
    if(job.other>=0){
        auto& q=people[job.other];
        return (job.type==Lesson || job.type==Design) && p.obligation &&
            q.obligation==p.obligation && q.job.type==job.type && q.job.other==i &&
            q.job.remaining==job.remaining && q.job.skill==job.skill &&
            (job.type==Design?job.skill==Footings:job.skill>=Branches && job.skill<Footings);
    }
    if(job.type==77) return job.skill>=Rope && job.skill<Footings && job.remaining<=recipes[job.skill].seconds;
    // recordGear validates the trial count, prerequisite and remaining time.
    if(job.type==WeaveBasket) return schema>=47;
    if(job.type==79) return job.skill==0 && job.remaining<=4;
    if(masonryJob(job.type)) return p.task==Think && !job.skill && job.remaining<=masonrySeconds(job.type) &&
        adult(i) && !restrictedWork(i) && !p.payer && !p.obligation;
    if(job.type==MineSilver) return schema>=TreatySchema && validSilverWork(i);
    if(metalJob(job.type)) return p.task==Think &&
        (!job.skill || (regionalYields && job.skill==1 && job.type<=MineTin && p.outerSeams[job.type-MineCopper])) &&
        job.remaining<=metalSeconds(job.type) &&
        adult(i) && !restrictedWork(i) && !p.payer && !p.obligation;
    if(job.type==MakeAxe) return p.payer && p.task==Think && job.skill==StoneAxe &&
        p.skills[StoneAxe] && job.remaining<=recipes[StoneAxe].seconds;
    if(job.type==80) return job.skill==Meal && job.remaining<=hearthSeconds;
    return job.type>100 && job.type<100+fixtureCount(schema) && job.skill==0;
}
bool restore(const std::string& raw,int* savedSchema=nullptr){
    return loadRoster(raw,savedSchema,PublicPopulation);
}
bool restoreRoster(const std::string& raw,int* savedSchema=nullptr){
    return loadRoster(raw,savedSchema,RosterReadLimit);
}
bool loadRoster(const std::string& raw,int* savedSchema,int slotLimit,bool tape=false){
    Record in(raw);
    std::string title;
    int version=0;
    in(title,version);
    if(title!="Genisis" || version<1 || version>2) return false;
    int schema=1;
    if(version==2){
        int optimized=0,graph=0;
        in(schema,optimized,graph);
        if((schema<1 || schema>CurrentSchema) || optimized || graph) return false;
    }
    if(!in.data || !raw.ends_with(" EndOfCamp")) return false;
    const auto body=in.data.tellg();
    Storm next;
    const bool first=readCamp(in,next,schema,Layout18::Ecology,slotLimit);
    if(schema==18){
        // Both writers can encode generation one. Only a unique, complete,
        // validated interpretation is allowed to replace a running world.
        in.data.clear();
        in.data.seekg(body);
        Storm other;
        const bool second=readCamp(in,other,schema,Layout18::Construction,slotLimit);
        if(first==second) return false;
        if(second) next=std::move(other);
    }else if(!first) return false;
    // Tape playback needs the original 24-tick counter until its final frame.
    if(schema<28 && !tape) next.migrateRepairs();
    next.historicalKitchens=tape && schema<KitchenSchema;
    next.historicalKeepers=tape && schema<KeeperSchema;
    next.historicalFishing=tape && schema<FishingSchema;
    next.historicalContact=tape && schema<ContactSchema;
    next.historicalResidences=tape && schema<ResidenceSchema;
    next.historicalTreaties=tape && schema<TreatySchema;
    next.historicalIncidents=tape && schema<IncidentSchema;
    next.historicalRooms=tape && schema<RoomSchema;
    next.historicalFamilySpace=tape && schema<FamilySpaceSchema;
    next.historicalDoors=tape && schema<DoorwaySchema;
    if(!tape && schema<DoorwaySchema) next.migrateSleepers();
    next.historicalTerritory=tape && schema<TerritorySchema;
    next.historicalCoast=tape && schema<CoastSchema;
    next.historicalHunting=tape && schema<HuntingSchema;
    if(schema<WildlifeSchema){
        next.historicalWildlife=tape;
        if(!tape) next.seedWildlife();
    }
    // The opening roster is present when tick 1 starts. Later, an old save
    // has no reliable evidence for a partial day. Never invent prior intake.
    if(schema<30 && next.time>1)
        for(auto& p:next.people) p.intake.firstDay=next.time/720+(next.time%720!=0);
    next.refreshDemand();
    next.rebuildIndices();
    if(encounterGeneration==~0ULL) return false;
    next.encounterGeneration=encounterGeneration+1;
    *this=std::move(next);
    if(savedSchema) *savedSchema=schema;
    return true;
}
static bool readCamp(Record& in,Storm& next,int schema,Layout18 layout,int slotLimit){
    next.archive(in,schema,layout,slotLimit);
    std::string trailer;
    if(!(in.data>>trailer) || trailer!="EndOfCamp" || !in.data.eof()) return false;
    auto& evidence=next.coverage;
    if(next.spring.units<0 || next.spring.units>36 || next.spring.ready<0 ||
       (next.spring.units<36 && !next.spring.ready) ||
       evidence.eligible<0 || evidence.eligible>next.size() || evidence.covered<0 ||
       evidence.covered>evidence.eligible || evidence.streak<0 || evidence.streak>next.time/720) return false;
    if(next.ecology()){
        if(next.scree<0 || next.scree>Loose || next.scree>next.bankStone ||
            next.bankStone-next.scree>Shelves*ShelfUnits) return false;
        if(!(next.density>=.35 && next.density<=1.65)) return false;
        for(int k=0;k<ProductCount;++k){
            auto& crop=next.harvest[k];
            auto id=next.productSpecies(k);
            if(id<PlantSpecies::Unknown || id>=PlantSpecies::Apple) return false;
            if(id!=PlantSpecies::Unknown && plantSpec(id).product!=k) return false;
            if(crop.units<0 || crop.units>next.productSpec(k).capacity || crop.ready<0) return false;
        }
        for(auto q:next.patches) if(!next.dryTreeSite(q)) return false;
    }
    if(next.bankStone < -1 || next.bankStone > Shelves*ShelfUnits+Loose) return false;
    if(next.regionalYields && !next.validYields()) return false;
    if(!next.validBronze(schema)) return false;
    for(int c=0;c<next.campCount();++c) if(!next.validCurrency(c)) return false;
    if(schema<12 && next.fireside) next.stockWilds();
    if(!in.data || (!next.population() && std::none_of(next.people.begin(),next.people.end(),[](auto& p){return p.deathCause;})) || (slotLimit==PublicPopulation && !next.publicRoster()) || next.trees.size()<90 ||
       next.biome>Marsh || next.weather>Frost) return false;
    auto valid=[&](int j){return j>=-1 && j<next.size();};
    if(next.time<0 || next.phaseIndex<0 || next.phaseIndex>5 || next.events.size()>960) return false;
    for(int i=0;i<next.size();++i) for(auto& entry:next.reflections[i]){
        if(!valid(entry.other) || entry.line<0 || entry.line>int(next.transcript.size()) ||
           entry.at<0 || entry.at>next.time || entry.delta < -200 || entry.delta>200 ||
           (entry.delta && entry.other<0) || entry.thought.size()>1440 || entry.cause.size()>1440) return false;
        if(entry.line && !next.transcript[entry.line-1].audience.contains(i)) return false;
    }
    if(next.campCount()>1 && next.talking() && next.listener<0){
        if(!next.fireside || next.session!=next.meetingCamp+1 ||
           next.turns>next.campSize(next.meetingCamp)) return false;
        for(int i=0;i<next.size();++i)
            if(next.finishedSpeaking.contains(i) && next.campOf(i)!=next.meetingCamp) return false;
    }
    for(auto& p:next.people) if(p.gameReport< -1 || p.gameReport>next.time) return false;
    if(!next.validCouncils() || next.extraReplies<0 || next.extraReplies>2) return false;
    for(int k=0;k<next.size();k++) if((next.workPlan[k] && !next.adult(k)) || next.workPlan[k]<0 || next.workPlan[k]>4 ||
        next.ballots[k]<0 || next.ballots[k]>3*next.size() ||
        (next.ballots[k] && (!next.adult(k) || !next.adult((next.ballots[k]-1)%next.size()) || !next.sameCamp(k,(next.ballots[k]-1)%next.size())))) return false;
    if(schema<8 && next.listener<0 && next.turns) next.finishedSpeaking=0;
    if(next.talking() && ((next.initiator>=0 && !next.adult(next.initiator)) ||
       (next.listener>=0 && !next.adult(next.listener)) || (next.third>=0 && !next.adult(next.third)))) return false;
    if(!valid(next.third)||!valid(next.initiator)||!valid(next.listener)||next.hold<0||next.hold>24||
       next.turn<0||next.turn>int(next.transcript.size())||next.turns<0||next.turns>std::max(60,2*next.size()) ||
       (next.talking() && next.third>=0 && (next.listener<0 || next.initiator<0 ||
         !next.hears(next.initiator,next.third) || !next.hears(next.listener,next.third))) ||
       (next.talking() && next.turn>0 && next.transcript.empty()) ||
       (next.hold && next.transcript.empty()) ||
       (next.talking() && next.listener>=0 && (next.initiator<0 || next.initiator==next.listener ||
        !next.hears(next.initiator,next.listener)))) return false;
    for(auto& line:next.transcript) if(line.actor<0||!valid(line.actor)||!valid(line.other)||line.words.size()>1440) return false;
    for(int n=0;n<int(next.transcript.size());n++){
        auto& line=next.transcript[n];
        if(line.proposal<0 || line.proposal>4 || line.ballot<0 || line.ballot>3*next.size()) return false;
        if(next.campCount()>1 && line.session>0 && line.session<=next.campCount()){
            if(next.campOf(line.actor)!=line.session-1 ||
               (line.other>=0 && !next.sameCamp(line.actor,line.other)) ||
               (line.ballot && !next.sameCamp(line.actor,(line.ballot-1)%next.size()))) return false;
            for(int i=0;i<next.size();++i)
                if(line.audience.contains(i) && !next.sameCamp(i,line.actor)) return false;
        }
        if(line.replyTo<0 || line.replyTo>n || (line.replyTo && next.transcript[line.replyTo-1].session!=line.session)) return false;
    }
    for(auto point:next.destination) if(!std::isfinite(point.x)||!std::isfinite(point.y)||!next.withinMap(point)) return false;
    if(next.exchange<FreeChat || next.exchange>EscortOffer || next.subject<0 || next.subject>4 ||
       (next.exchange && (!next.turns || next.listener<0 || next.subject<1 || next.transcript.empty() ||
        (next.subject==4 && next.exchange!=Order)))) return false;
    for(int k=0;k<next.size();++k){
        auto& crowd=next.crowds[k];
        if(!std::isfinite(crowd.goal.x) || !std::isfinite(crowd.goal.y) || !std::isfinite(crowd.best) ||
            crowd.pass<0 || crowd.pass>6 || crowd.blocked<0 || crowd.blocked>=4) return false;
        auto trip=next.trips[k];
        if(!valid(trip.guide) || (trip.guide>=0 && (!next.adult(k) || !next.adult(trip.guide)))) return false;
        if(trip.guide>=0 && (next.trips[trip.guide].guide!=trip.guide || trip.kind<1 || trip.kind>3 ||
            trip.node<0 || trip.node>=int(next.trees.size()) || (trip.kind!=1 && trip.node!=trip.kind-2))) return false;
    }
    if(schema<10 && next.listener>=0 && next.turns){
        next.hold=0;
        next.closeChat("Resumed work after an earlier conversation");
    }
    if(next.listener>=0 && next.turns && (next.turn>chatBudget ||
        (next.turn==chatBudget && next.addressed()<0))){
        next.hold=0;
        next.closeChat("Resumed tasks after a long discussion");
    }
    if(next.turns && !next.hold && next.speaker()<0) return false;
    std::set<unsigned> identities;
    for(auto& actor:next.people) if(!identities.insert(actor.voiceId).second) return false;
    int previous=0;
    for(auto& a:next.agreements){
        if(a.id<=previous || a.id>next.lastAgreement) return false;
        previous=a.id;
    }
    if(next.modelDecisions<0 || next.decisions<next.modelDecisions) return false;
    for(auto& e:next.events) if(e.at<0 || e.at>next.time || e.actor<0 || !valid(e.actor) ||
        !valid(e.other) || e.topic<Shelter || e.topic>Strategy || e.count<1 ||
        !std::isfinite(e.location.x) || !std::isfinite(e.location.y)) return false;
    const auto latestKind=schema>=AssociationSchema?PoliticalPact:schema>=TreatySchema?SilverShift:schema>=45?PaidTimber:
        schema>=34?TimberDispute:schema>=22?SharedHome:Lesson;
    for(auto& evt:next.agreements) if(evt.kind<Kept || evt.kind>latestKind || evt.outcome< -2 || evt.outcome>1 ||
       evt.from<0 || evt.to<0 || !valid(evt.from) || !valid(evt.to)) return false;
    if(schema>=45){
        for(auto& deal:next.agreements) if(deal.kind==PaidTimber && !next.sameCamp(deal.from,deal.to)) return false;
        for(int c=0;c<next.campCount();++c) if(!next.validPayments(c)) return false;
    }
    if(schema>=34 && !next.validDisputes()) return false;
    if(!next.validAssociations()) return false;
    if(!next.validSilver(schema)) return false;
    if(schema>=22 && !next.validHouseholds()) return false;
    if(schema>=32 && !next.validNames()) return false;
    for(int i=0;i<next.size();i++){
        auto& p=next.people[i];
        if(!next.validJourney(p)) return false;
        auto& a=p.project;
        auto& bay=a.extension;
        if((a.spacious && !a.claimed()) || (bay.spacious && !bay.side)) return false;
        if(!valid(bay.guest) || bay.side< -1 || bay.side>1 || bay.work<0 || bay.work>180 ||
           bay.wood<0 || bay.wood>6) return false;
        if(schema>=28 && !a.validRepair(p.work)) return false;
        if(p.dressedStone<0 || p.dressedStone>1) return false;
        if(a.masonry || masonryJob(p.job.type)){
            if(schema<41 || !p.skills[Masonry] || !a.claimed() || p.work!=180) return false;
            if(masonryJob(p.job.type) && (a.masonry || (p.job.type==FitMasonry)!=bool(p.dressedStone))) return false;
        }
        if(!a.validSections() || !bay.validSections() || bay.defects<0 || bay.defects>3 ||
           bay.defects>a.defects || (a.claimed() && p.work==180 && (schema<28?a.weakest():a.condition)<=0)) return false;
        if(a.design< -1 || a.design>=Construction::Designs || a.orientation<0 || a.orientation>3 ||
           a.condition<=0 || a.condition>1 || a.risk<0 || a.risk>1 || a.fraction<0 || a.fraction>=1 ||
           a.defects<0 || a.defects>(bay.side?6:3) || a.practice<0 || a.trips<0 || a.mending<0 || a.mending>=Construction::Project::restoreTicks ||
           a.fitted<0 || a.fitted>64 || a.cord<0 || a.cord>64 || a.stone<0 || a.stone>64 || a.choice.size()>256 ||
           !std::isfinite(p.site.x) || !std::isfinite(p.site.y) ||
           (schema>=TreatySchema && next.continental() ? !next.withinMap(p.site) : p.site.distance({})>800)) return false;
        auto& pending=next.inbox[i];
        if(!valid(pending.sender) || pending.sender==i ||
           (pending.sender>=0 && (!next.adult(i) || !next.adult(pending.sender))) || pending.choice.action.size()>64 ||
           (schema<22 && pending.choice.action=="share-home") ||
           (schema<27 && pending.choice.action.starts_with("home-")) ||
           (schema<TreatySchema && treatyAction(pending.choice.action)) ||
           (pending.sender>=0 && pending.choice.target!=i+1)) return false;
        if(!next.validMortality(i)) return false;
        if(p.departed && (p.partner>=0 || p.bed>=0 || p.guest>=0 || bay.guest>=0 || p.obligation ||
           p.job.type>=0 || p.source>=0 || p.load)) return false;
        auto& day=p.supplies;
        if(!p.food.valid(p.provisions) || !p.drinks.valid(p.water) ||
           p.cooking<Inventory::FoodGroup::Fruit || p.cooking>Inventory::FoodGroup::Unknown ||
           (p.cooking!=Inventory::FoodGroup::Unknown && p.job.type!=80) ||
           p.intake.firstDay<0 || p.intake.firstDay>next.time/720+1 ||
           !p.intake.consumed.valid(10000) || p.intake.safeDrinks<0 || p.intake.safeDrinks>10000 ||
           day.work<0 || day.surplusDays<0 || day.grown<0 || day.collected<0 || day.eaten<0 || day.drunk<0) return false;
        if(p.bornAt>next.time || p.bornAt< -46*yearSeconds || p.lastCare< -1 || p.lastCare>next.time ||
           p.carer<0 || p.carer>next.size() || p.lastHelper<0 || p.lastHelper>next.size() || p.unmet< -1 || p.unmet>15) return false;
        for(int volunteer:{p.carer,p.lastHelper})
            if(volunteer && (volunteer==p.id || next.ageSeconds(volunteer-1)<18*yearSeconds)) return false;
        int parentA=p.parents[0],parentB=p.parents[1];
        if(parentA || parentB){
            if(parentA<=0 || parentB<=0 || parentA==parentB || parentA>i || parentB>i) return false;
            auto& first=next.people[parentA-1];
            auto& second=next.people[parentB-1];
            if(p.bornAt<0 || (p.lastCare>=0 && p.lastCare<p.bornAt) ||
               p.generation!=1+std::max(first.generation,second.generation) ||
               1LL*p.bornAt-std::max(first.bornAt,second.bornAt)<18*yearSeconds) return false;
        }else if(p.generation || (!next.adult(i) && !p.departed)) return false;
        if(!p.departed && !next.adult(i) && (p.job.type>=0 || p.partner>=0 || p.source>=0 ||
           p.load || p.obligation || (p.task!=Think && p.task!=Rest && p.task!=Sleep && p.task!=Walk))) return false;
        if(p.id!=i+1 || p.style<0 || p.style>7 || p.task<Think || p.task>Walk || p.work<0 || p.work>180 || p.house<Lean || p.house>Cabin ||
           !valid(p.partner)||!valid(p.guest)||!valid(p.bed)||!valid(p.job.other)||
           p.source< -1 || p.source>=int(next.trees.size()) || p.obligation<0 ||
           (p.obligation && !next.fact(p.obligation)) || p.story.size()>12) return false;
        for(auto& link:p.ties){
            if((link.breach && !next.fact(link.breach)) || (link.apology && !next.fact(link.apology)) || link.evidence.size()>4) return false;
            for(int id:link.evidence) if(!next.fact(id)) return false;
        }
        if(!std::isfinite(p.pos.x) || !std::isfinite(p.pos.y) || !next.validPlacement(p.pos)) return false;
        if(p.trip<0||p.trip>4 || (p.trip==4 && p.task==Study && p.source<0)) return false;
        if(p.job.other>=0 && (p.obligation<=0 || next.people[p.job.other].job.other!=i)) return false;
        if(p.job.type==MakeAxe && (schema<38 || !p.ready(StoneAxe))) return false;
        if(p.job.type>=100+fixtureCount(schema) || p.job.skill< -1 || (p.job.type!=MineSilver && p.job.skill>=TechniqueCount)) return false;
        if(!next.validEntrance(p)) return false;
        int committed=p.job.type>=100?next.kit[p.job.type-100].wood:0;
        if(p.cargo<Oak || p.cargo>Unsorted || (!p.load && p.cargo!=Unsorted) ||
           !p.packWood.valid(p.sticks) || !p.jobWood.valid(committed) || !a.fittings.valid(a.fitted)) return false;
        for(int j=0;j<6;++j){
            Wood board=bay.deliveries[j];
            if(board<Oak || board>Unsorted || (j>=bay.wood && board!=Unsorted)) return false;
            Wood type=p.deliveries[j];
            if(type<Oak || type>Unsorted || (j>=p.wood && type!=Unsorted)) return false;
        }
        if(p.partner>=0 && next.people[p.partner].partner!=i) return false;
        if(p.source>=0 && next.trees[p.source].owner!=i) return false;
        for(int k:p.discovered) if(k<0 || k>=int(next.trees.size())) return false;
    }
    for(auto& t:next.trees) if(!valid(t.owner) || t.stock<0 || t.stock>9 || !std::isfinite(t.pos.x) ||
        !std::isfinite(t.pos.y) || !next.validPlacement(t.pos)) return false;
    for(int k=0;k<int(next.trees.size());k++){
        auto& t=next.trees[k];
        if(t.species<Oak || t.species>Unsorted || t.ready<0 ||
           (next.ecology() && (k<90 || schema==18) && t.species==Unsorted) ||
           (k>=90 && t.ready)) return false;
        int owner=next.trees[k].owner;
        if(owner>=0 && next.people[owner].source!=k) return false;
    }
    if(next.quarryId<0 || (next.hunting() && (next.beasts[next.adversary].id!=next.quarryId ||
       !next.beasts[next.adversary].living() || next.beasts[next.adversary].keeper>=0))) return false;
    if(next.tactical() && (!next.adult(next.combatant) || (next.helper>=0 && !next.adult(next.helper)) ||
       (next.rival>=0 && !next.adult(next.rival)))) return false;
    if(!next.validFamilies() || !next.validOffers()) return false;
    for(int i=0;i<next.size();++i){
        auto& owner=next.people[i];
        if(!owner.mealAgreement) continue;
        auto* home=next.fact(owner.mealAgreement);
        if(!home || home->kind!=SharedHome || (home->from!=i && home->to!=i)) return false;
    }
    if(!next.validPassages()) return false;
    for(int i=0;i<next.size();i++) if(!next.validWork(i,schema) || !validRack(next.people[i])) return false;
    return true;
}
