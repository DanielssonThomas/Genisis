// The Cook trial owns the prerequisite and fuel cost. A cook reserves
// a single harvest at the patch and carries it straight to the public fire.
struct CampRecipe {
    Technique technique;
    Product input;
    Inventory::FoodGroup output;
    int seconds,shelfLife;
    Preparation result;
};
static constexpr CampRecipe woodlandRecipe{Meal,Fungi,Inventory::FoodGroup::Fungi,9,180,Preparation::FireCooked};
bool historicalCampMeal=false;
bool startWoodlandMeal(int i){
    auto& p=people[i];
    auto& recipe=woodlandRecipe;
    int kind=recipe.input;
    auto& technique=recipes[recipe.technique];
    if(productSpecies(kind)!=PlantSpecies::Embercap || !fireside || windy() ||
       !available(i) || !canWork(i,Study) || !p.skills[recipe.technique] ||
       !p.skills[Fire] || !p.ready(recipe.technique) || !p.triedWoodland || p.obligation ||
       p.pos.distance(productSite(kind))>1.8 || p.thirst>=.8 ||
       p.hunger>=.96 || p.tired>=.92 || !reachable({}) || flooded({}) ||
       !harvest[kind].take(time,productSpec(kind).interval)) return false;
    p.spendMaterials(technique.sticks,technique.stone,technique.fibre);
    p.campInput={1,time+recipe.shelfLife,recipe.output,productSpecies(kind),time,productSpec(kind).preparation};
    p.cooking=recipe.output;
    p.job={80,-1,recipe.technique,recipe.seconds};
    p.task=Think;
    p.reason="Take woodland harvest to campfire";
    note(i,"gathered one cap / committed fuel for campfire");
    return true;
}
bool workAtCampfire(int i){
    auto& p=people[i];
    if(time>=p.campInput.expiry || windy() || flooded({}) || !reachable({})){
        cancelJob(i);
        return false;
    }
    if(p.pos.distance({})<=1.55) return true;
    double angle=i*2.39996;
    navigate(p,{1.15*cos(angle),1.15*sin(angle)},1.1);
    return false;
}
void serveWoodland(int i){
    auto& p=people[i];
    auto& recipe=woodlandRecipe;
    const auto& input=p.campInput;
    auto batch=Inventory::serving(recipe.output,input.expiry,1,input.plant,input.harvested,recipe.result);
    batch.lots.front().rot=input.rot;
    p.cooking=Inventory::FoodGroup::Unknown;
    if(!p.canStoreFood()){
        p.discardCampInput();
        note(i,"lost campfire serving / no space");
        return;
    }
    p.campInput={};
    p.receiveStock(batch);
    ++stockRevision;
    note(i,"finished one fire-cooked woodland serving");
}
