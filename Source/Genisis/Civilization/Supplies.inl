// Included by Storm. Only the current ecology uses finite drinking water
// and portion-aware harvesting. Historic recordings keep their original draws.
bool replayBeforeNutrition=false;
bool springWaste=false;
Growth spring{36,0};
Inventory::DailyCoverage coverage;
bool trackSupplies() const {return ecology() && !replayBeforeNutrition;}
Inventory::WaterSource springSource() const {
    return springWaste || flooded(resources[0])?
        Inventory::WaterSource::Contaminated:Inventory::WaterSource::Protected;
}
bool treatWater(int i){
    auto& p=people[i];
    if((!replayBeforeFire && p.collapse) || !p.water || !p.sticks || !p.skills[Fire] || !installed(p,Hearth) || !atFitting(p)) return false;
    auto& dirty=p.drinks.count[int(Inventory::WaterSource::Contaminated)];
    if(!dirty) return false;
    p.spendSticks(1);
    --dirty;
    p.drinks.add(Inventory::WaterSource::Treated);
    note(i,"boiled one drink");
    igniteRack(i,Blaze::Boiling);
    return true;
}
void closeSupplyDay(){
    // Each discharge lasts until the next daily round. Test the spring
    // even if today's drinks all came from rain or stored water.
    const bool exposed=springWaste;
    if(!replayBeforeSanitation){
        springWaste=false;
        for(int i=0;i<size();++i){
            if(member(i) && people[i].intake.consumed.first()!=Inventory::FoodGroup::Unknown)
                usePrivy(i);
        }
    }
    int streak=coverage.streak;
    coverage={};
    for(int i=0;i<size();++i){
        auto& p=people[i];
        auto& today=p.intake;
        bool eligible=member(i) && today.firstDay<time/720;
        bool covered=eligible && today.safeDrinks && today.varied() && p.hunger<.96 && p.thirst<.96;
        coverage.eligible+=eligible;
        coverage.covered+=covered;
        coverage.repeatedMiss|=eligible && !covered && today.missed;
        today.missed=eligible && !covered;
        today.consumed={};
        today.kcal=0;
        today.recent.clear();
        today.safeDrinks=0;
        auto& day=p.supplies;
        if(covered && day.grown>day.eaten && day.collected>day.drunk &&
           p.provisions && p.water && p.drinks.first()!=Inventory::WaterSource::Contaminated) ++day.surplusDays;
        else day.surplusDays=0;
        day.grown=day.eaten=day.collected=day.drunk=0;
    }
    const bool separated=replayBeforeSanitation || (!exposed && !springWaste);
    if(separated && coverage.eligible && !coverage.repeatedMiss && 10*coverage.covered>=9*coverage.eligible)
        coverage.streak=streak+1;
    reviewAge();
}

void supplyHome(int i,bool home){
    auto& p=people[i];
    // Bucket owners at home collect one drink per minute in clean rain.
    if(home && rain() && time%60==0 && p.skills[Bucket] && p.canCarry(Good::Water,1)){
        p.receiveStock(Inventory::drink(Inventory::WaterSource::Rain));
        ++p.supplies.collected;
        ++p.supplies.work;
    }
    if(home && p.drinks.count[int(Inventory::WaterSource::Contaminated)]) treatWater(i);
    p.tendStores(time,historicalGardens && home,true);
}

// Share each new batch by current need among those actually at the source.
// Keep the original iteration order when supply covers every waiting actor.
bool waitForSupply(const Person& actor,Task need,int units) const {
    if(replayBeforeMortality || units>=size()) return false;
    int ahead=0;
    int node=need==Drink?0:1;
    auto demand=[need](const Person& q){return need==Drink?q.thirst:q.hunger;};
    for(auto& q:people){
        if(!member(q.id-1) || q.task!=need || q.collapse || (need==Drink?q.water:q.provisions) ||
           q.pos.distance(resources[node])>resourceReach()) continue;
        if(demand(q)>demand(actor) || (demand(q)==demand(actor) && q.id<actor.id)) ++ahead;
    }
    return ahead>=units;
}
void drinkAtSource(int i){
    auto& p=people[i];
    auto source=springSource();
    if(waitForSupply(p,Drink,spring.units)) return;
    if(!spring.take(time,10)) return;
    ++p.riverTrips;
    ++p.supplies.collected;
    p.consumeWater(source);
    if(p.skills[Bucket]){
        // Give each neighbour already waiting at the source a drink before
        // using spare units to fill a bucket. No second stock ledger.
        int spare=spring.units;
        if(spare<size()+2) for(int j=0;j<size();++j){
            auto& neighbour=people[j];
            if(j!=i && member(j) && neighbour.task==Drink && !neighbour.water &&
               neighbour.pos.distance(resources[0])<2) --spare;
        }
        int extra=std::min(spare,2-p.carriedStock(Good::Water));
        if(extra>0){
            spring.take(time,10,extra);
            p.receiveStock(Inventory::drink(source,extra));
            p.supplies.collected+=extra;
        }
    }
    ++stockRevision;
    p.task=Think;
    note(i,source==Inventory::WaterSource::Contaminated?"drank unsafe spring water":"drank");
}

void pickBerries(Person& p,Growth& crop){
    using Inventory::FoodGroup;
    p.consumeFood(FoodGroup::Fruit);
    int room=p.harvestRoom();
    int stored=std::min({room,crop.units,productSpec(Berries).yield-1});
    if(stored>0){
        auto fruit=Inventory::serving(FoodGroup::Fruit,time+(p.hasBarrel()?1800:600),stored,productSpecies(Berries),time);
        if(p.hasBarrel()){
            if(!p.fillBarrel(fruit)) return;
        }else p.receiveStock(fruit);
        crop.take(time,productSpec(Berries).interval,stored);
    }
}
