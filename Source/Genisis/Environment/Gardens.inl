// Included by Storm. The garden occupies a fixed patch near the home until
// harvest. Its clock runs without a camera or a per-frame growth update.
bool historicalGardens=false;
bool fitsCrop(Crop crop,const GroundSurvey& plot) const {
    using Soil=GroundAssessment::SoilType;
    const auto& g=plot.land;
    const auto soil=g.soilType();
    int season=seasonIndex(time,yearSeconds);
    if(crop==Crop::Empty || g.temperature<=0 || g.slope>.38 || soil==Soil::Gravel) return false;
    if(!(plantSpec(Garden{crop}.mainCrop()).seasonMask & (1<<season))) return false;
    switch(crop){
        case Crop::Peas:
            return (soil==Soil::Loam || soil==Soil::SandyLoam) && g.fertility>=.18 &&
                g.drainage>=.28 && plot.water>=.08 && plot.water<.72 && g.temperature<31;
        case Crop::Taro:
            return (soil==Soil::Silt || soil==Soil::Loam) && g.fertility>=.06 &&
                g.drainage<.55 && plot.water>=.65 && g.temperature>=7;
        default:return false;
    }
}
bool cropFits(Crop crop,Point at) const {
    auto plot=surveyGround(at,-1);
    return plot && reachable(at) && fitsCrop(crop,*plot);
}
Garden chooseGarden(const Person& p) const {
    for(Point delta:std::array<Point,4>{{{2,0},{-2,0},{0,2},{0,-2}}}){
        Point at{p.site.x+delta.x,p.site.y+delta.y};
        auto plot=surveyGround(at,-1);
        if(!plot || !reachable(at)) continue;
        bool occupied=false;
        for(const auto& resident:people){
            const auto& bed=resident.garden;
            if(bed.crop!=Crop::Empty && at.distance({bed.x,bed.y})<1){occupied=true;break;}
        }
        if(occupied) continue;
        for(auto kind:{Crop::Peas,Crop::Taro}) if(fitsCrop(kind,*plot)){
            Garden bed{kind,at.x,at.y};
            bed.practice=p.garden.practice;
            bed.tool=p.sticks>0;
            bed.required=(bed.tool?3:7)-std::min(2,bed.practice/2);
            return bed;
        }
    }
    return {};
}
// Preview the same work at the decision boundary and when advancing the clock.
Garden gardenWork(int i) const {
    const auto& p=people[i];
    if(!p.skills[Farming] || !ecology() || historicalGardens || p.collapse ||
       time<p.harvestAt || p.pos.distance(p.site)>=3 || !permits(i,i,UseSite|Alter|Extract)) return {};
    const auto& bed=p.garden;
    if(bed.crop==Crop::Empty){
        if(!p.water || p.drinks.first()==Inventory::WaterSource::Contaminated || p.provisions>2) return {};
        return chooseGarden(p);
    }
    if(bed.ripeAt && (time<bed.ripeAt || p.provisions || !p.harvestRoom())) return {};
    return bed;
}
bool gardenRoutine(int i) const {
    const auto& p=people[i];
    return p.skills[Farming] && p.task==Think && !urgent(p) && !waiting[i] &&
        !awaitingAnswer(i) && !(p.partner>=0 && p.source<0) && shelter(i).capacity;
}
bool tendGarden(int i){
    auto& p=people[i];
    auto& bed=p.garden;
    auto work=gardenWork(i);
    if(work.crop==Crop::Empty) return false;
    if(bed.crop==Crop::Empty){
        bed=work;
        if(bed.tool) p.spendSticks(1);
        p.takeStock(Inventory::Good::Water,1);
        p.remember(std::string("Watered ")+bed.name());
    }
    Point at{bed.x,bed.y};
    if(p.site.distance(at)>2.01 || (!bed.ripeAt && !cropFits(bed.crop,at))){
        p.remember(std::string(bed.name())+" failed in local conditions");
        bed.clear();
        p.harvestAt=time+120;
        return false;
    }
    if(!bed.ripeAt){
        ++p.supplies.work;
        if(++bed.labor==bed.required){
            bed.ripeAt=time+plantSpec(bed.mainCrop()).interval;
            bed.practice=std::min(10,bed.practice+1);
            p.remember(std::string("Planted ")+bed.name());
        }
        return true;
    }
    auto pulse=bed.crop==Crop::Peas?bed.mainCrop():bed.companion();
    auto root=bed.crop==Crop::Peas?bed.companion():bed.mainCrop();
    const int yield=std::min(p.harvestRoom(),plantSpec(pulse).yield+plantSpec(root).yield);
    if(!yield) return false;
    int expiry=time+(p.hasBarrel()?1800:600);
    int beans=bed.crop==Crop::Peas?(yield+1)/2:yield/2;
    if(beans) p.receiveStock(Inventory::serving(Inventory::FoodGroup::Pulses,expiry,beans,pulse,time));
    if(yield>beans) p.receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,expiry,yield-beans,root,time));
    ++p.supplies.work;
    p.supplies.grown+=yield;
    p.remember(std::string("Harvested ")+bed.name()+" x "+std::to_string(yield));
    bed.clear();
    p.harvestAt=time+540;
    return true;
}
