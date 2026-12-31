// Included by Storm. Spatial views are disposable. Journal owns the stocks,
// moving animals and each resident's discoveries, including exhausted veins.
enum class ResourceRegion { Pass, Valley, Desert, Swamp, Woodland };
static constexpr int chunkMetres=64;
static int resourceCell(double metres){return int(std::floor(metres/chunkMetres));}
static bool inResourceChunk(Point pos,int x,int y){
    return resourceCell(pos.x)==x && resourceCell(pos.y)==y;
}

struct ResourceChunk {
    ResourceRegion region=ResourceRegion::Woodland;
    Point approach{};
    int forage=0,wildlife=0,minerals=0;
    int fertileSites=0,rockFaces=0;
    int riverBanks=0,springUnits=0,timberUnits=0,stoneUnits=0;
    bool traversable=false;
    std::vector<int> plants,animals,stands,veins;
    bool operator==(const ResourceChunk& other) const {
        return traversable==other.traversable && region==other.region && approach.x==other.approach.x && approach.y==other.approach.y &&
            fertileSites==other.fertileSites && rockFaces==other.rockFaces &&
            forage==other.forage && wildlife==other.wildlife && minerals==other.minerals &&
            riverBanks==other.riverBanks && springUnits==other.springUnits &&
            timberUnits==other.timberUnits && stoneUnits==other.stoneUnits &&
            plants==other.plants && animals==other.animals && stands==other.stands && veins==other.veins;
    }
};
static const char* landscape(ResourceRegion area){
    switch(area){
        case ResourceRegion::Pass:return "mountain pass";
        case ResourceRegion::Valley:return "valley";
        case ResourceRegion::Desert:return "desert";
        case ResourceRegion::Swamp:return "swamp";
        default:return "woodland";
    }
}
ResourceRegion resourceRegion(Point pos,const GroundAssessment& land) const {
    if(land.moisture>.67 || land.flood>.62) return ResourceRegion::Swamp;
    // Both corridors have higher ground on opposite sides. Rocky ones are passes.
    for(Point axis:std::array<Point,2>{{{24,0},{0,24}}}){
        double shoulder=std::min(relief(pos.x+axis.x,pos.y+axis.y),relief(pos.x-axis.x,pos.y-axis.y));
        if(shoulder>relief(pos.x,pos.y)+12)
            return land.stone>.53?ResourceRegion::Pass:ResourceRegion::Valley;
    }
    if(land.moisture<.27 && land.canopy<.12) return ResourceRegion::Desert;
    return ResourceRegion::Woodland;
}
ResourceRegion resourceRegion(Point pos) const {
    return resourceRegion(pos,assessGround(pos));
}
bool knowsSeam(const Person& actor,int k) const {
    return !replayBeforeBronze && actor.knowsSeam(k) && sees(actor,deposits[k].pos);
}
// Simulation survey only. Never send an entire chunk's inventory to a resident.
ResourceChunk resourceChunk(int x,int y,const Person* actor=nullptr) const {
    ResourceChunk result;
    // Check the nearest corner before evaluating the unbounded river function.
    Point corner{(x+(x<0?1.:0.))*chunkMetres,(y+(y<0?1.:0.))*chunkMetres};
    if(!withinMap(corner)) return result;
    if(continental() && (x< -mapRadius()/chunkMetres || y< -mapRadius()/chunkMetres)) return result;
    if(actor && replayBeforeBronze) return result;
    for(int k=0;k<int(deposits.size());++k) if(inResourceChunk(deposits[k].pos,x,y)){
        if(actor && !knowsSeam(*actor,k)) continue;
        result.veins.push_back(k);
        result.minerals+=deposits[k].units;
    }
    // Inspection needs only personal discoveries. Skip the terrain and wildlife survey.
    if(actor) return result;
    Point centre{(x+.5)*chunkMetres,(y+.5)*chunkMetres};
    double nearest=1.e9;
    bool pass=false;
    for(int dx=4;dx<chunkMetres;dx+=8){
        double east=double(x)*chunkMetres+dx;
        Point bank{east,channel(east)};
        if(withinMap(bank) && inResourceChunk(bank,x,y) &&
           (!continental() || (east>=Terrain::source && east<Terrain::mouth))) ++result.riverBanks;
        if(continental() && east>=Terrain::source && east<Terrain::confluence &&
           inResourceChunk({east,terrain().tributary(east)},x,y)) ++result.riverBanks;
        for(int dy=4;dy<chunkMetres;dy+=8){
            Point sample{east,double(y)*chunkMetres+dy};
            if(!reachable(sample)) continue;
            const auto soil=assessGround(sample);
            if(soil.planting>.5) ++result.fertileSites;
            if(soil.stone>.58) ++result.rockFaces;
            bool saddle=soil.stone>.53 && resourceRegion(sample,soil)==ResourceRegion::Pass;
            if(pass && !saddle) continue;
            if(saddle==pass && sample.distance(centre)>=nearest) continue;
            pass=saddle;
            nearest=sample.distance(centre);
            result.approach=sample;
        }
    }
    if(nearest==1.e9) return result;
    result.traversable=true;
    result.region=resourceRegion(result.approach);
    if(inResourceChunk(resources[0],x,y)) result.springUnits=trackSupplies()?spring.units:-1;
    if(inResourceChunk(resources[2],x,y)) result.stoneUnits=bankStone;
    for(int k=0;k<ProductCount;++k) if(inResourceChunk(productSite(k),x,y)){
        if(!ecology() && k>=Herbs) continue;
        result.plants.push_back(k);
        if(k!=Reeds){
            if(ecology()) result.forage+=harvest[k].units;
            else result.forage=-1; // Historical unlimited gathering.
        }
    }
    for(int k=0;k<int(trees.size());++k) if(inResourceChunk(trees[k].pos,x,y)){
        result.stands.push_back(k);
        result.timberUnits+=trees[k].stock;
        if(trees[k].ripe(time,yearSeconds)) result.forage+=trees[k].crop.units;
    }
    for(int k=0;k<int(beasts.size());++k){
        auto& animal=beasts[k];
        if(time<animal.awayUntil || animal.keeper>=0 || !inResourceChunk(animal.pos,x,y)) continue;
        result.animals.push_back(k);
    }
    result.wildlife=int(result.animals.size());
    return result;
}
std::vector<Vein> knownDeposits(int actor,int x,int y) const {
    std::vector<Vein> known;
    if(!member(actor)) return known;
    for(int k:resourceChunk(x,y,&people[actor]).veins) known.push_back(deposits[k]);
    return known;
}
