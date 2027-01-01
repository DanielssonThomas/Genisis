// Included by Wildlife. The animal roster stays bounded, even across many
// generations. A slot may be recycled after death. Kin always refer to IDs.
static constexpr int animalLimit=128;
static constexpr int goneForever=2147483647;
static constexpr int animalReviewSeconds=60;
bool historicalWildlife=false;
int nextAnimal=1;
using RangeKey=std::array<int,3>;
static RangeKey animalRange(int kind,Point pos){
    return {kind,resourceCell(pos.x),resourceCell(pos.y)};
}
struct RangeBalance {
    int founders=0,births=0,arrivals=0,departures=0,harvested=0,natural=0;
    int captured=0,released=0,captive=0;
    long long living() const {return 1LL*founders+births+arrivals-departures-harvested-natural;}
    long long wild() const {return living()-captive;}
};
std::map<RangeKey,RangeBalance> ranges;

AnimalStage animalStage(const Beast& b) const {
    if(!b.id) return AnimalStage::Adult;
    auto age=1LL*time-b.born;
    auto& type=niches[b.kind];
    return age<type.care?AnimalStage::Nursing:age<type.maturity?AnimalStage::Juvenile:AnimalStage::Adult;
}
bool nursing(const Beast& b) const {return b.dam && animalStage(b)==AnimalStage::Nursing;}
const Beast* animalById(int id) const {
    for(auto& b:beasts) if(b.id==id) return &b;
    return nullptr;
}
bool accompanied(const Person& p,const Beast& b) const {
    if(!b.female || !b.living() || b.keeper>=0 || !sees(p,b.pos)) return false;
    for(auto& young:beasts)
        if(young.dam==b.id && young.living() && young.keeper<0 && nursing(young) &&
           young.pos.distance(b.pos)<=4 && sees(p,young.pos)) return true;
    return false;
}

void seedWildlife(){
    ranges.clear();
    nextAnimal=1;
    int ordinal[Fox+1]{};
    for(auto& b:beasts){
        if(b.kind<Hare || b.kind>Fox) continue; // An invalid input is rejected by wildRecord.
        b.id=nextAnimal++;
        b.female=(ordinal[b.kind]++%2)==0;
        auto& type=niches[b.kind];
        b.born=time-type.maturity-int((seed+137u*b.id)%unsigned(type.maturity));
        auto& area=ranges[animalRange(b.kind,b.pos)];
        ++area.founders;
        if(b.keeper>=0) ++area.captive;
        // Pre-tactical records could retain a past deadline after the
        // animal returned. A still outstanding defeat has already paid out.
        if(b.awayUntil>time || b.activity=="Gone"){
            b.legacyAway=b.awayUntil;
            b.loss=AnimalLoss::Harvest;
            b.awayUntil=goneForever;
            ++area.harvested;
        }else b.awayUntil=0;
    }
}
// Historical tapes own the old movement and return rules until their last frame.
void finishWildlifeReplay(){
    if(!historicalWildlife) return;
    historicalWildlife=false;
    seedWildlife();
}
// Curated scenarios can replace the opening roster before play or recording.
void prepareWildlife(){
    if(!historicalWildlife && (beasts.empty()?nextAnimal!=1:!beasts.front().id)) seedWildlife();
}

void moveAnimal(Beast& b,Point next){
    auto from=animalRange(b.kind,b.pos),to=animalRange(b.kind,next);
    if(!historicalWildlife && b.id && from!=to){
        auto& origin=ranges[from];
        auto& arrivalRange=ranges[to];
        ++origin.departures;
        ++arrivalRange.arrivals;
        if(b.keeper>=0){--origin.captive;++arrivalRange.captive;}
    }
    b.pos=next;
}
void transferAnimal(Beast& b,int keeper){
    if(!b.living() || keeper==b.keeper) return;
    if(b.keeper>=0) --herd[b.keeper];
    if(keeper>=0) ++herd[keeper];
    if(!historicalWildlife){
        auto& area=ranges[animalRange(b.kind,b.pos)];
        if(b.keeper>=0){++area.released;--area.captive;}
        if(keeper>=0){++area.captured;++area.captive;}
        b.mate=b.due=0;
        b.dispersing=false;
    }
    if(b.keeper<0 || keeper<0) b.fedAt=0;
    b.keeper=keeper;
    if(!historicalWildlife || keeper>=0) b.activity=keeper<0?"Roaming":"Tamed";
}
void loseAnimal(Beast& b,AnimalLoss why){
    if(!b.living()) return;
    auto& area=ranges[animalRange(b.kind,b.pos)];
    if(why==AnimalLoss::Harvest) ++area.harvested;
    else ++area.natural;
    if(b.keeper>=0){--herd[b.keeper];--area.captive;b.keeper=-1;}
    b.fedAt=0;
    b.loss=why;
    b.awayUntil=goneForever;
    b.mate=b.due=0;
    b.dispersing=false;
    b.activity="Gone";
}

// The same habitat score as placement sets the breeding ceiling in a 64 m
// cell. Near a managed food patch the actual standing yield limits nursery
// places. Elsewhere vegetation is represented by ground cover.
int nurseryCapacity(int kind,Point pos) const {
    auto& type=niches[kind];
    int places=2+int(type.places*affinity(kind,assessGround(pos)));
    if(ecology() && productSite(type.forage).distance(pos)<16)
        places=std::min(places,2+std::min(harvest[type.forage].units,productSpec(type.forage).capacity));
    return places;
}
void disperse(Beast& b){
    auto key=animalRange(b.kind,b.pos);
    for(int n=0;n<12;++n){
        double angle=(b.id+n)*2.39996;
        Point goal{b.pos.x+chunkMetres*cos(angle),b.pos.y+chunkMetres*sin(angle)};
        if(!dryTreeSite(goal) || animalRange(b.kind,goal)==key) continue;
        auto it=ranges.find(animalRange(b.kind,goal));
        if(it!=ranges.end() && it->second.wild()>=nurseryCapacity(b.kind,goal)) continue;
        b.dispersing=true;
        b.rangeGoal=goal;
        return;
    }
}
void breed(Beast& mother){
    const auto& type=niches[mother.kind];
    if(!mother.female || mother.due || !growsIn(type.seasons,time,yearSeconds) ||
       mother.hunger>.6 || mother.thirst>.75 ||
       ranges[animalRange(mother.kind,mother.pos)].wild()>=nurseryCapacity(mother.kind,mother.pos)) return;
    for(auto& father:beasts){
        if(father.kind!=mother.kind || father.female || !father.living() || father.keeper>=0 ||
           father.opponent>=0 || animalStage(father)!=AnimalStage::Adult || father.hunger>.6 ||
           father.pos.distance(mother.pos)>chunkMetres || mother.sire==father.id || father.dam==mother.id ||
           (mother.dam && (mother.dam==father.dam || mother.sire==father.sire))) continue;
        mother.mate=father.id;
        mother.due=time+type.gestation;
        return;
    }
}
void deliverLitter(Beast& mother){
    const auto& type=niches[mother.kind];
    auto& area=ranges[animalRange(mother.kind,mother.pos)];
    const int room=nurseryCapacity(mother.kind,mother.pos)-int(area.wild());
    int sire=mother.mate;
    mother.mate=mother.due=0;
    if(mother.hunger>.75 || mother.thirst>.85) return;
    for(int k=0;k<std::min(room,type.litter);++k){
        auto free=std::find_if(beasts.begin(),beasts.end(),[](auto& b){return !b.living();});
        if(free==beasts.end() && int(beasts.size())>=animalLimit) break;
        Beast young{mother.pos,mother.kind};
        young.id=nextAnimal++;
        young.female=(young.id%2)==1;
        young.dam=mother.id;
        young.sire=sire;
        young.born=time;
        young.activity="Following";
        Point beside=followPoint(young,mother);
        if(animalRange(mother.kind,beside)==animalRange(mother.kind,mother.pos)) young.pos=beside;
        if(free==beasts.end()) beasts.push_back(young);
        else *free=young;
        ++area.births;
    }
}
Point followPoint(const Beast& young,const Beast& mother) const {
    double angle=young.id*2.39996;
    Point offset{mother.pos.x+1.25*cos(angle),mother.pos.y+1.25*sin(angle)};
    return dryTreeSite(offset)?offset:mother.pos;
}
void reviewWildlife(){
    static_assert((yearSeconds/4)%animalReviewSeconds==0);
    static_assert([]{
        for(auto& n:niches) if(!n.seasons || n.seasons>allSeasons || n.litter<1 ||
            n.gestation<=0 || n.care<=0 || n.maturity<=n.care || n.lifespan<=2*n.maturity ||
            n.gestation%animalReviewSeconds || n.care%animalReviewSeconds ||
            n.maturity%animalReviewSeconds || n.forage<0 || n.forage>=ProductCount) return false;
        return true;
    }());
    if(historicalWildlife) return;
    prepareWildlife();
    if(time<=0 || time%animalReviewSeconds) return;
    // No lifecycle work on ordinary movement ticks. Keep the roster stable
    // through deliveries and settle losses before admitting new litters.
    for(auto& b:beasts){
        if(!b.living()) continue;
        const auto& type=niches[b.kind];
        const auto age=1LL*time-b.born;
        // Queue the destination even during a local wait. The encounter
        // keeps the animal in place and owns its outcome until resolution.
        if(b.keeper<0 && age==type.maturity) disperse(b);
        if(b.opponent>=0) continue;
        if(age>=type.lifespan){loseAnimal(b,AnimalLoss::Age);continue;}
        if(b.keeper>=0) continue;
        if(b.dispersing && age>=type.maturity+360) b.dispersing=false;
        if(!nursing(b)) continue;
        auto* dam=animalById(b.dam);
        if(!dam || !dam->living() || dam->keeper>=0 || dam->pos.distance(b.pos)>12)
            loseAnimal(b,AnimalLoss::Orphaned);
        else if(dam->hunger>.8 || ranges[animalRange(b.kind,b.pos)].wild()>nurseryCapacity(b.kind,b.pos))
            loseAnimal(b,AnimalLoss::Scarcity);
    }
    const auto count=beasts.size();
    for(size_t k=0;k<count;++k){
        auto& b=beasts[k];
        if(!b.living() || b.keeper>=0 || b.opponent>=0 || animalStage(b)!=AnimalStage::Adult) continue;
        if(b.due && b.due<=time){
            beasts.reserve(animalLimit);
            deliverLitter(beasts[k]);
        }else if(time%(yearSeconds/4)==animalReviewSeconds) breed(b);
    }
}
