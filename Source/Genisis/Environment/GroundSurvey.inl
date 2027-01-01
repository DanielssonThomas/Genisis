// Included by Storm. Surveys are transient, read-only views of explored plots.
enum class GroundLayer { Off, Fertility, Moisture, Temperature, Biome, Resources, Territory, Building };
static GroundLayer nextLayer(GroundLayer layer){
    return layer==GroundLayer::Building?GroundLayer::Off:GroundLayer(int(layer)+1);
}
static const char* layerName(GroundLayer layer){
    switch(layer){
        case GroundLayer::Fertility:return "Fertility";
        case GroundLayer::Moisture:return "Moisture";
        case GroundLayer::Temperature:return "Temperature";
        case GroundLayer::Biome:return "Biome";
        case GroundLayer::Resources:return "Resources";
        case GroundLayer::Territory:return "Territory";
        case GroundLayer::Building:return "Foundation";
        default:return "Off";
    }
}
struct GroundSurvey {
    GroundAssessment land;
    double water;
    Biome biome;
    int ore=-1;
    const char* biomeName() const {
        switch(biome){
            case Ocean:return "Ocean";
            case Coast:return "Coast";
            case Desert:return "Desert";
            case Tropical:return "Tropical";
            case Tundra:return "Tundra";
            default:break;
        }
        return biome==Forest?"Forest":biome==Ridge?"Ridge":"Marsh";
    }
    std::string label(GroundLayer layer) const {
        auto pct=[](double n){return std::to_string(int(std::round(n*100)))+"%";};
        switch(layer){
            case GroundLayer::Fertility:return pct(land.fertility);
            case GroundLayer::Moisture:return pct(water);
            case GroundLayer::Temperature:return std::to_string(int(std::round(land.temperature)))+" C";
            case GroundLayer::Biome:return biomeName();
            case GroundLayer::Resources:return ore<0?land.geology():std::to_string(ore)+" ore";
            case GroundLayer::Building:return land.restriction()?land.restriction():pct(land.footing(true));
            default:return {};
        }
    }
};
std::optional<GroundSurvey> surveyGround(Point spot,int actor) const {
    if(!ecology() || !withinMap(spot) || (fireside && !revealed(spot))) return {};
    auto land=assessGround(spot);
    auto climate=climateAt(spot);
    land.temperature=climate.air;
    GroundSurvey result{land,climate.moisture(land),region(spot)};
    if(member(actor)) for(int k=0;k<int(deposits.size());++k){
        const auto& seam=deposits[k];
        if(seam.pos.distance(spot)<=2 && knowsSeam(people[actor],k)) result.ore=seam.units;
    }
    return result;
}
