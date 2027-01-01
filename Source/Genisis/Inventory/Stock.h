#pragma once
#include "../Environment/Products.h"
#include "../Environment/Game.h"
#include <algorithm>
#include <limits>
#include <vector>

namespace Clearing::Inventory {
enum class Good { Food, Water, Stone, Fibre, Stick, Copper, Tin, Bronze, BronzeAxe, Silver };

// Count only positively identified servings. The difference between the
// physical total and tracked batches is unidentified (including old saves).
enum class FoodGroup { Fruit, Fungi, Roots, Pulses, Meat, Fish, Stew, Unknown };
enum class WaterSource { Treated, Rain, Protected, Contaminated, Unknown };
// Game values per serving, in the same order as FoodGroup. Protein follows
// the #22 representative portions. Energy and fullness are simulation units.
struct ServingValue {
    const char* name;
    int kcal;
    double protein;
    int fullness;
};
inline constexpr ServingValue rootServing{"Roots",116,2,130};
inline constexpr ServingValue pulseServing{"Pulses",170,13,140};
inline constexpr ServingValue portions[]={
    {"Fruit",27,1,125},{"Fungi",12,2,33},rootServing,
    pulseServing,{"Meat",160,20,150},{"Fish",120,18,135},
    {"Root and pulse stew",(rootServing.kcal+pulseServing.kcal)/2,
        (rootServing.protein+pulseServing.protein)/2,(rootServing.fullness+pulseServing.fullness)/2},
    {"Unidentified",0,0,0}
};
inline constexpr bool stewIngredient(FoodGroup group){
    return group==FoodGroup::Roots || group==FoodGroup::Pulses;
}
struct MealRecord {
    FoodGroup group=FoodGroup::Unknown;
    Preparation preparation=Preparation::Unknown;
    bool stale=false,seasoned=false,hot=false;
    bool valid() const {
        if(group==FoodGroup::Stew || preparation==Preparation::Stewed)
            return group==FoodGroup::Stew && preparation==Preparation::Stewed && (!seasoned || hot);
        return group>=FoodGroup::Fruit && group<=FoodGroup::Unknown &&
            (preparation==Preparation::Fresh || preparation==Preparation::Unknown ||
             (preparation==Preparation::WoodlandFood && group==FoodGroup::Fungi) ||
             (preparation==Preparation::FireCooked && (hot || group==FoodGroup::Fungi)) ||
             ((preparation==Preparation::Dried || preparation==Preparation::Smoked) && group==FoodGroup::Fruit)) &&
            (!seasoned || hot || preparation==Preparation::FireCooked);
    }
    int retained() const {
        if(preparation==Preparation::Dried) return 90;
        if(preparation==Preparation::Smoked) return 85;
        if(preparation==Preparation::FireCooked || preparation==Preparation::Stewed) return 95;
        return 100;
    }
    int energy() const {return (portions[int(group)].kcal*retained()+50)/100;}
    double relief() const {
        return portions[int(group)].fullness*retained()*(stale?.5:1.)/10000.;
    }
    int enjoyment() const {
        bool cooked=preparation==Preparation::FireCooked || preparation==Preparation::Stewed;
        int base=hot?12:cooked?6:0;
        return base+(seasoned?5:0)-(stale?5:0);
    }
    const char* method() const {
        if(preparation==Preparation::Dried) return "Dried";
        if(preparation==Preparation::Smoked) return "Smoked";
        if(preparation==Preparation::Stewed) return "Stewed";
        if(preparation==Preparation::FireCooked) return "Cooked";
        return "Plain";
    }
};

template<class Kind> struct Portions {
    int count[int(Kind::Unknown)]{};
    void add(Kind kind,int units=1){
        if(kind!=Kind::Unknown) count[int(kind)]+=units;
    }
    void merge(const Portions& other){
        for(int i=0;i<int(Kind::Unknown);++i) count[i]+=other.count[i];
    }
    bool valid(int total) const {
        for(int n:count){
            if(n<0 || n>total) return false;
            total-=n;
        }
        return total>=0;
    }
    Portions take(int units){
        Portions result;
        for(int i=0;i<int(Kind::Unknown) && units;++i){
            int n=std::min(count[i],units);
            count[i]-=n;
            result.count[i]=n;
            units-=n;
        }
        return result;
    }
    Kind first() const {
        for(int i=0;i<int(Kind::Unknown);++i) if(count[i]) return Kind(i);
        return Kind::Unknown;
    }
};

// Lots are sorted by first expiry. Zero means no recorded expiry.
// Pre-batch inventories retain their group counts and unknown origins.
struct FoodLot {
    int units=0,expiry=0;
    FoodGroup group=FoodGroup::Unknown;
    PlantSpecies plant=PlantSpecies::Unknown;
    int harvested=-1;
    Preparation preparation=Preparation::Unknown;

    long long rot=0,mold=0;
    int game=-1,fish=-1;
    int fraction() const {return int((rot+mold)%100);}

    bool before(const FoodLot& other) const {
        return expiry && (!other.expiry || expiry<other.expiry || (expiry==other.expiry && fraction()>other.fraction()));
    }
    const char* name() const {
        if(plant!=PlantSpecies::Unknown) return plantSpec(plant).name;
        if(game>=0 && game<int(std::size(gameProducts))) return gameProducts[game].meat;
        if(fish>=0 && fish<int(std::size(fishKinds))) return fishKinds[fish].name;
        return portions[int(group)].name;
    }
};
using Lots=std::vector<FoodLot>;

// Accumulate additional shelf life lost in hundredths of a second. Baseline
// aging is already represented by the absolute deadline. Both histories
// travel with a split. Drying stops mold growth without reversing damage.
struct StorageClimate {
    double air=0,damp=0;
    int rotRate() const {return int(std::clamp((air-22.)*15.,0.,100.));}
    int moldRate() const {return int(std::clamp((damp-.6)*250.,0.,100.)+.5);}
};
// Identical conditions shift every deadline by the same exact amount.
// Only the first lot needs projection until a split, merge or deadline.
struct ExposureLedger {
    long long rot=0,mold=0;
    void apply(FoodLot& lot) const {
        if(!lot.expiry) return;
        auto loss=(lot.fraction()+rot+mold)/100;
        lot.rot+=rot;
        lot.mold+=mold;
        lot.expiry=int(std::max(1LL+lot.harvested,lot.expiry-loss));
    }
    size_t settle(Lots& lots){
        if(!rot && !mold) return 0;
        for(auto& lot:lots) apply(lot);
        *this={};
        return lots.size();
    }
    Lots view(const Lots& lots) const {
        Lots result=lots;
        for(auto& lot:result) apply(lot);
        return result;
    }
    size_t advance(Lots& lots,int& earliest,int now,StorageClimate climate){
        if(lots.empty() || !earliest) return 0;
        if(earliest<=now) return settle(lots);
        rot+=climate.rotRate();
        mold+=climate.moldRate();
        auto first=lots.front();
        apply(first);
        earliest=first.expiry;
        return earliest<=now?settle(lots):0;
    }
};

inline Lots legacyLots(int units,int expiry,Portions<FoodGroup> groups){
    Lots lots;
    for(int i=0;i<int(FoodGroup::Unknown);++i){
        int n=groups.count[i];
        if(n) lots.push_back({n,expiry,FoodGroup(i)});
        units-=n;
    }
    if(units>0) lots.push_back({units,expiry});
    return lots;
}

// Move the first servings due to spoil. A split changes only the quantity.
inline Lots splitLots(Lots& source,int units,Portions<FoodGroup>& groups){
    Lots result;
    auto it=source.begin();
    while(units && it!=source.end()){
        auto lot=*it;
        lot.units=std::min(lot.units,units);
        result.push_back(lot);
        groups.add(lot.group,lot.units);
        units-=lot.units;
        it->units-=lot.units;
        if(!it->units) ++it;
    }
    source.erase(source.begin(),it);
    return result;
}

// An offer is one physical batch still carried by its contributor. The free
// pack counters exclude it, even while no recipient has claimed it.
struct Batch {
    Good kind=Good::Food;
    int units=0,expiry=0;
    TimberBatch species;
    Portions<FoodGroup> food;
    Portions<WaterSource> drinks;
    Lots lots;
    ExposureLedger exposure;

    Batch split(int count){
        if(count<=0 || count>units) return {};
        Batch part{kind,count,expiry};
        if(kind==Good::Food && !lots.empty()){
            exposure.settle(lots);
            part.lots=splitLots(lots,count,part.food);
            food={};
            for(auto& lot:lots) food.add(lot.group,lot.units);
            if(!lots.empty()) expiry=lots.front().expiry;
        }else part.food=food.take(count);
        part.species=species.take(count);
        part.drinks=drinks.take(count);
        units-=count;
        return part;
    }
    int discardExpired(int now){
        if(!expiry || expiry>now) return 0;
        int original=units;
        if(lots.empty()) units=0;
        else {
            int expired=0;
            for(auto& lot:lots){
                if(!lot.expiry || lot.expiry>now) break;
                expired+=lot.units;
            }
            if(expired) split(expired);
        }
        return original-units;
    }
};
inline Batch serving(FoodGroup group,int expiry,int count=1,PlantSpecies plant=PlantSpecies::Unknown,
                     int harvested=-1,Preparation preparation=Preparation::Fresh){
    Batch batch{Good::Food,count,expiry};
    batch.food.add(group,count);
    batch.lots.push_back({count,expiry,group,plant,harvested,harvested<0?Preparation::Unknown:preparation});
    return batch;
}
inline Batch drink(WaterSource source,int count=1){
    Batch batch{Good::Water,count};
    batch.drinks.add(source,count);
    return batch;
}
struct Offer {
    Batch goods;
    std::vector<int> permitted;
    int claimant=0,deadline=0;
    bool awaitingReply=false,priced=false,marker=false;
    bool permits(int actor) const {
        return std::find(permitted.begin(),permitted.end(),actor)!=permitted.end();
    }
    bool fresh(int now) const {return deadline>now && (!goods.expiry || goods.expiry>now);}
};

struct Intake {
    Portions<FoodGroup> consumed;
    int safeDrinks=0,firstDay=0;
    bool missed=false;
    int kcal=0;
    static constexpr unsigned historySize=4;
    std::vector<MealRecord> recent;
    void eat(FoodGroup group){consumed.add(group);}
    void record(MealRecord meal){
        eat(meal.group);
        kcal+=meal.energy();
        if(recent.size()==historySize) recent.erase(recent.begin());
        recent.push_back(meal);
    }
    double morale() const {return recent.empty()?0.:recent.back().enjoyment()/100.;}
    bool validMeals() const {
        if(kcal<0 || !consumed.valid(10000) || recent.size()>historySize) return false;
        auto remaining=consumed;
        int extra=kcal;
        for(auto& meal:recent){
            if(!meal.valid()) return false;
            extra-=meal.energy();
            if(meal.group!=FoodGroup::Unknown && --remaining.count[int(meal.group)]<0) return false;
        }
        // Older saves can have counts with no energy evidence.
        int maximum=0;
        for(int i=0;i<int(FoodGroup::Unknown);++i)
            maximum+=remaining.count[i]*portions[i].kcal;
        return extra>=0 && extra<=maximum;
    }
    void drink(WaterSource source){
        if(source!=WaterSource::Contaminated && source!=WaterSource::Unknown) ++safeDrinks;
    }
    // A stew serving counts once for energy and half against each
    // ingredient's daily protein target. Stew is not a third variety.
    double grams(FoodGroup group) const {
        if(group==FoodGroup::Unknown) return 0.;
        double servings=consumed.count[int(group)];
        if(stewIngredient(group)) servings+=.5*consumed.count[int(FoodGroup::Stew)];
        return servings*portions[int(group)].protein;
    }
    double protein() const {
        double total=0;
        for(int i=0;i<int(FoodGroup::Stew);++i) total+=grams(FoodGroup(i));
        return total;
    }
    bool varied() const {
        int groups=0;
        bool substantial=false;
        for(int i=0;i<int(FoodGroup::Stew);++i){
            double amount=grams(FoodGroup(i));
            if(amount>0) ++groups;
            if(amount>=8) substantial=true;
        }
        return groups>=2 && substantial;
    }
};
struct Supplies {
    int work=0,surplusDays=0;
    int grown=0,collected=0,eaten=0,drunk=0;
};
struct DailyCoverage {
    int eligible=0,covered=0,streak=0;
    bool repeatedMiss=false;
};

struct Stock {
    int copper=0,tin=0,bronze=0,bronzeAxes=0,silver=0;
    int dressedStone=0;
    int stone=0,fibre=0,sticks=0,water=0,provisions=0,foodExpiry=0;
    TimberBatch packWood;
    Portions<FoodGroup> food;
    Portions<WaterSource> drinks;
    Offer offer;
    Lots lots;
    ExposureLedger exposure;
    bool historicalFood=false;

    void ensureLots(){
        if(lots.empty() && provisions) lots=legacyLots(provisions,foodExpiry,food);
    }
    int spoiledUnits(int now) const {
        if(!foodExpiry || foodExpiry>now) return 0;
        if(lots.empty()) return provisions;
        int spoiled=0;
        for(auto& lot:lots){
            if(!lot.expiry || lot.expiry>now) break;
            spoiled+=lot.units;
        }
        return spoiled;
    }

    int availableStock(Good kind) const {
        switch(kind){
            case Good::Food: return provisions;
            case Good::Water: return water;
            case Good::Stone: return stone;
            case Good::Fibre: return fibre;
            case Good::Stick: return sticks;
            case Good::Copper: return copper;
            case Good::Tin: return tin;
            case Good::Bronze: return bronze;
            case Good::BronzeAxe: return bronzeAxes;
            case Good::Silver: return silver;
        }
        return 0;
    }
    int carriedStock(Good kind) const {
        return availableStock(kind)+(offer.goods.kind==kind?offer.goods.units:0);
    }
    bool validBatch(const Batch& batch) const {
        if(batch.kind<Good::Food || batch.kind>Good::Silver || batch.units<=0) return false;
        if(batch.expiry<0 || (batch.kind!=Good::Food && batch.expiry)) return false;
        if(!batch.species.valid(batch.kind==Good::Stick?batch.units:0)) return false;
        if(!batch.food.valid(batch.kind==Good::Food?batch.units:0) ||
           !batch.drinks.valid(batch.kind==Good::Water?batch.units:0)) return false;
        int freeUnits=availableStock(batch.kind);
        int limit=batch.kind==Good::Water?2:std::numeric_limits<int>::max();
        return freeUnits>=0 && batch.units<=limit-freeUnits;
    }
    double occupiedSpace(bool barrel,Good incoming=Good::Food,int units=0) const {
        auto count=[&](Good kind){return carriedStock(kind)+(incoming==kind?units:0);};
        // Water stays in the bucket. Five servings fit in a separate barrel.
        return dressedStone*1.2+count(Good::Stone)*.6+count(Good::Fibre)*.6+count(Good::Stick)*.9+
               .2*std::max(0,count(Good::Food)-(barrel?5:0))+
               .12*(count(Good::Copper)+count(Good::Tin)+count(Good::Bronze)+count(Good::Silver))+.7*count(Good::BronzeAxe);
    }
    TimberBatch spendSticks(int units,Wood preferred=Unsorted){
        if(units<=0 || units>sticks) return {};
        sticks-=units;
        return packWood.take(units,preferred);
    }
    bool hasMaterials(int wood,int rock,int cord) const {
        return wood>=0 && rock>=0 && cord>=0 && sticks>=wood && stone>=rock && fibre>=cord;
    }
    TimberBatch spendMaterials(int wood,int rock,int cord,Wood preferred=Unsorted){
        if(!hasMaterials(wood,rock,cord)) return {};
        stone-=rock;
        fibre-=cord;
        return spendSticks(wood,preferred);
    }
    // Callers check the source quantity and the receiver's capacity before
    // moving anything. The batch carries the existing pack's provenance.
    Batch takeStock(Good kind,int units){
        if(units<=0 || units>availableStock(kind)) return {};
        Batch batch{kind,units};
        switch(kind){
            case Good::Food:
                batch.expiry=foodExpiry;
                if(historicalFood) batch.food=food.take(units);
                else {
                    ensureLots();
                    exposure.settle(lots);
                    batch.lots=splitLots(lots,units,batch.food);
                    for(int i=0;i<int(FoodGroup::Unknown);++i) food.count[i]-=batch.food.count[i];
                    if(!lots.empty()) foodExpiry=lots.front().expiry;
                }
                provisions-=units;
                break;
            case Good::Water:
                batch.drinks=drinks.take(units);
                water-=units;
                break;
            case Good::Stone: stone-=units;break;
            case Good::Fibre: fibre-=units;break;
            case Good::Stick: batch.species=spendSticks(units);break;
            case Good::Copper: copper-=units;break;
            case Good::Tin: tin-=units;break;
            case Good::Bronze: bronze-=units;break;
            case Good::BronzeAxe: bronzeAxes-=units;break;
            case Good::Silver: silver-=units;break;
        }
        return batch;
    }
    void receiveStock(const Batch& batch){
        switch(batch.kind){
            case Good::Food:
                if(historicalFood){
                    if(!provisions || (batch.expiry && batch.expiry<foodExpiry)) foodExpiry=batch.expiry;
                }else {
                    ensureLots();
                    exposure.settle(lots);
                    auto prior=lots.size();
                    if(batch.lots.empty()){
                        auto old=legacyLots(batch.units,batch.expiry,batch.food);
                        lots.insert(lots.end(),old.begin(),old.end());
                    }else {
                        lots.insert(lots.end(),batch.lots.begin(),batch.lots.end());
                        for(auto it=lots.begin()+prior;it!=lots.end();++it) batch.exposure.apply(*it);
                    }
                    std::inplace_merge(lots.begin(),lots.begin()+prior,lots.end(),[](const FoodLot& a,const FoodLot& b){return a.before(b);});
                    foodExpiry=lots.front().expiry;
                }
                food.merge(batch.food);
                provisions+=batch.units;
                break;
            case Good::Water:
                drinks.merge(batch.drinks);
                water+=batch.units;
                break;
            case Good::Stone: stone+=batch.units;break;
            case Good::Fibre: fibre+=batch.units;break;
            case Good::Stick:
                sticks+=batch.units;
                packWood.merge(batch.species);
                break;
            case Good::Copper: copper+=batch.units;break;
            case Good::Tin: tin+=batch.units;break;
            case Good::Bronze: bronze+=batch.units;break;
            case Good::BronzeAxe: bronzeAxes+=batch.units;break;
            case Good::Silver: silver+=batch.units;break;
        }
    }
    void returnOffer(){
        receiveStock(offer.goods);
        offer={};
    }
};
}
