// Reserve one earliest-expiring serving. The deadline continues to run
// during work and only the unspent part earns a one-time extension.
struct FruitRecipe {
    int job;
    const char* action;
    Preparation result;
    int seconds,fuel,bonusPercent;
};
static constexpr FruitRecipe fruitRecipes[]={
    {89,"dry-fruit",Preparation::Dried,18,0,50},
    {90,"smoke-fruit",Preparation::Smoked,12,1,100}
};
bool historicalPreservation=false;
static const FruitRecipe* preservationJob(int kind){
    for(auto& recipe:fruitRecipes) if(recipe.job==kind) return &recipe;
    return nullptr;
}
static const FruitRecipe* preservationChoice(const std::string& action){
    for(auto& recipe:fruitRecipes) if(recipe.action==action) return &recipe;
    return nullptr;
}
static bool fruitLot(const Inventory::FoodLot& lot){
    return lot.group==Inventory::FoodGroup::Fruit && lot.harvested>=0 && lot.expiry>lot.harvested &&
        lot.plant>PlantSpecies::Unknown && lot.plant<PlantSpecies::Count && plantSpec(lot.plant).product==Berries;
}
static bool freshFruit(const Inventory::FoodLot& lot){
    return lot.preparation==Preparation::Fresh && fruitLot(lot);
}
static bool preservedFruit(const Inventory::FoodLot& lot){
    return (lot.preparation==Preparation::Dried || lot.preparation==Preparation::Smoked) && fruitLot(lot);
}
bool preservationWeather(const Person& p,const FruitRecipe& recipe) const {
    if(flooded(p.pos)) return false;
    if(recipe.fuel) return !windy() && !flooded({}) && p.pos.distance({})<=1.55;
    auto local=climateAt(p.pos);
    return local.rain==0 && local.air>=10 && !local.frozen && !rain() && !windy();
}
bool canPreserve(int i,const FruitRecipe& recipe) const {
    auto& p=people[i];
    if(historicalPreservation || !fireside || p.historicalFood || p.provisions<2 || !p.skills[Meal] ||
       (recipe.fuel && (!p.skills[Fire] || p.sticks<recipe.fuel)) || p.obligation ||
       p.lots.empty() || !freshFruit(p.lots.front()) || p.foodExpiry-time<=recipe.seconds ||
       !available(i) || !canWork(i,Study) || !adult(i) || restrictedWork(i) ||
       p.load || p.collapse || p.task!=Think || p.source>=0 || p.partner>=0 || !preservationWeather(p,recipe)) return false;
    return true;
}
bool startPreservation(int i,const FruitRecipe& recipe){
    if(!canPreserve(i,recipe)) return false;
    auto& p=people[i];
    auto batch=p.takeStock(Good::Food,1);
    if(recipe.fuel) p.spendSticks(recipe.fuel);
    p.campInput=batch.lots.front();
    p.job={recipe.job,-1,Meal,recipe.seconds};
    p.task=Think;
    p.reason=recipe.fuel?"Smoke surplus fruit at camp":"Dry surplus fruit in clear air";
    ++stockRevision;
    note(i,p.reason);
    return true;
}
bool planSurplus(int i){
    auto& p=people[i];
    if(historicalPreservation || p.provisions<2 || p.foodExpiry-time>120) return false;
    for(auto& recipe:fruitRecipes) if(startPreservation(i,recipe)) return true;
    return false;
}
bool workAtPreservation(int i,const FruitRecipe& recipe){
    auto& p=people[i];
    if(time<p.campInput.expiry && preservationWeather(p,recipe)) return true;
    cancelJob(i);
    return false;
}
void finishPreservation(int i,const FruitRecipe& recipe){
    auto& p=people[i];
    auto lot=p.campInput;
    if(!p.canStoreFood()){
        p.discardCampInput();
        note(i,"lost preserved serving / no space");
        return;
    }
    const auto bonus=(lot.expiry-time)*1LL*recipe.bonusPercent/100;
    lot.expiry+=int(std::min<long long>(bonus,std::numeric_limits<int>::max()-lot.expiry));
    lot.preparation=recipe.result;
    auto batch=Inventory::serving(lot.group,lot.expiry,1,lot.plant,lot.harvested,lot.preparation);
    batch.lots.front()=lot;
    p.campInput={};
    p.receiveStock(batch);
    ++stockRevision;
    note(i,std::string(recipe.action)+" / one serving / deadline "+std::to_string(lot.expiry));
}

// A masonry-lined storage recess shares its rack's capacity and custody.
// A shaded bed tracks the daily mean, with little of the daytime peak.
double cellarTemperature(const Person& p,const LocalClimate& local) const {
    // installed checks structural safety, active fire, completion and flooding.
    if(historicalPreservation || !p.project.masonry || !p.project.claimed() || !installed(p,Rack) ||
       p.project.roof.condition<.9 || p.project.moisture>.6 || p.project.walls.moisture>.6 ||
       p.project.moldLevel()>.6) return local.air;
    auto soil=assessGround(p.site);
    if(soil.drainage<.5 || soil.flood>=.4 || local.moisture(soil)>.6) return local.air;
    double bed=climateBalance.mean+local.season.warming*(1-.35*soil.moisture)-soil.elevation*.08;
    return std::min(local.air,bed);
}
