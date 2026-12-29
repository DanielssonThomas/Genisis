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
    if(land.stone>.53){
        // A saddle has higher shoulders across a lower travel corridor.
        for(Point axis:std::array<Point,2>{{{24,0},{0,24}}}){
            double shoulder=std::min(relief(pos.x+axis.x,pos.y+axis.y),relief(pos.x-axis.x,pos.y-axis.y));
            if(shoulder>relief(pos.x,pos.y)+12) return ResourceRegion::Pass;
        }
    }
    if(land.moisture<.27 && land.canopy<.12) return ResourceRegion::Desert;
    if(fabs(pos.y-channel(pos.x))<48 || land.canopy<.4) return ResourceRegion::Valley;
    return ResourceRegion::Woodland;
}
ResourceRegion resourceRegion(Point pos) const {
    return resourceRegion(pos,assessGround(pos));
}
// Simulation survey only. Never send an entire chunk's inventory to a resident.
ResourceChunk resourceChunk(int x,int y) const {
    ResourceChunk result;
    Point centre{(x+.5)*chunkMetres,(y+.5)*chunkMetres};
    double nearest=1.e9;
    bool pass=false;
    for(int dx=4;dx<chunkMetres;dx+=8){
        double east=double(x)*chunkMetres+dx;
        if(inResourceChunk({east,channel(east)},x,y)) ++result.riverBanks;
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
    }
    for(int k=0;k<int(beasts.size());++k){
        auto& animal=beasts[k];
        if(time<animal.awayUntil || animal.keeper>=0 || !inResourceChunk(animal.pos,x,y)) continue;
        result.animals.push_back(k);
    }
    result.wildlife=int(result.animals.size());
    for(int k=0;k<int(deposits.size());++k) if(inResourceChunk(deposits[k].pos,x,y)){
        result.veins.push_back(k);
        result.minerals+=deposits[k].units;
    }
    return result;
}
std::vector<Vein> knownDeposits(int actor,int x,int y) const {
    std::vector<Vein> known;
    if(!member(actor) || replayBeforeBronze) return known;
    for(int k=0;k<int(deposits.size());++k)
        if(people[actor].seams[k] && inResourceChunk(deposits[k].pos,x,y))
            known.push_back(deposits[k]);
    return known;
}
