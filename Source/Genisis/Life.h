#pragma once
#include "Inventory/Stock.h"
#include "Environment/Garden.h"
#include <bitset>
#include <array>
#include <vector>
#include <random>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>

namespace Clearing {
enum Biome { Forest, Ridge, Marsh, Surprise, Ocean, Coast, Desert, Tropical, Tundra };
enum Climate { Fair, Shower, Gale, Frost };
enum class Outfit { Summer, Winter, Unclothed };
enum Technique { Branches, Rope, Pack, Masonry, Timber, Fire, Meal, StoneAxe, Bucket, Barrel, Farming, Snaring, Defence, Footings, TechniqueCount };
enum Item { Lean, Hut, Cabin, Hearth, Roll, Rack, Mat, Post, Pot, Hanging, Screen, Privy, WovenFlap, PivotDoor, ItemCount };
enum Meeting { Kept, Broken, Gift, Sorry, Invite, Camp, Chat, Ask, Depart, Design, Lesson, SharedHome, TimberDispute, PaidTimber, SilverShift, PoliticalPact };
struct Definition {
    std::string id;
    int wood,stone,fibre,capacity;
    double footprint,protection,comfort;
    std::string tag;
    int fittingSeconds() const {return 12+4*wood;}
};
using Kit=std::array<Definition,ItemCount>;
inline Kit defaults(){
    return {{
        {"lean",6,0,0,2,3.8,.65,.25,"plain"},
        {"hut",3,0,2,2,4,.85,.45,"enclosed"},
        {"cabin",4,4,2,2,4,1,.65,"raised"},
        {"hearth",1,2,0,0,1,.1,.18,"warm"},
        {"roll",0,0,2,1,1,0,.2,"soft"},
        {"rack",2,0,0,0,1,0,.04,"ordered"},
        {"mat",0,0,1,0,1,0,.06,"woven"},
        {"post",1,0,0,0,.4,0,.02,"carved"},
        {"pot",0,1,1,0,.5,0,.03,"flowers"},
        {"hanging",0,0,1,0,1,0,0,"colour"},
        {"screen",2,0,1,0,2,.22,0,"sheltered"},
        {"privy",2,1,0,0,1,0,0,"sanitation"},
        {"flap",0,0,1,0,1,0,0,"woven"},
        {"door",2,0,1,0,1,0,0,"lashed"}
    }};
}
struct Recipe {
    const char* name;
    int prerequisite,sticks,stone,fibre,seconds;
    const char* clue;
    const char* branch;
};
inline constexpr Recipe recipes[]={
    {"Lean-to",-1,0,0,0,0,"Branches interlock under load","Wood"},
    {"Cordage",-1,0,0,1,12,"The strands twist together under tension","Fibre"},
    {"Pack",Rope,0,0,2,20,"Cords hold a loop","Fibre"},
    {"Shaped stone",-1,0,1,0,14,"Flakes leave sharp edges","Stone"},
    {"Joinery",Branches,1,0,0,16,"A notch holds a beam","Wood"},
    {"Fire",Masonry,1,1,0,18,"Striking stone gives sparks","Food"},
    {"Cook",Fire,1,0,0,14,"Heat softens roots","Food"},
    {"Stone axe",Masonry,1,1,1,22,"Cut two logs or up to three sticks","Stone"},
    {"Bucket",Timber,2,0,1,18,"Carry two extra drinks","Wood"},
    {"Barrel",Bucket,3,0,2,30,"Keep five servings for 1800 seconds","Wood"},
    {"Farming",Barrel,1,0,1,25,"Tend peas or taro near home","Food"},
    {"Snares",Rope,1,0,2,18,"A loop tightens on a trail","Hunting"},
    {"Defence",StoneAxe,1,0,0,24,"A sharp edge wards off predators","Hunting"},
    {"Raised design",-1,0,0,0,40,"Stone would lift a frame","Housing"}
};
static_assert(std::size(recipes)==TechniqueCount);
struct Bond {
    double trust=0,thanks=0,anger=0;
    int breach=0,apology=0;
    std::vector<int> evidence;
};
struct Job {
    int type=-1,other=-1,skill=-1,remaining=0;
};
struct Agreement {
    int id,kind,from,to,started,finished=0;
    // 0 pending, 1 honoured, -1 refused, -2 broken
    int outcome=0;
    int care=0; // SharedHome points to an earlier food gift.
    int deliveriesMade=0;
};
struct Identity {
    int id=0,style=0,rolls=0;
    unsigned voiceId=0;
    void assignVoice(unsigned key){
        // Low bits reserve a distinct mix slot for every member of this world.
        voiceId=(key&0xffffffc0u) | (female?32u:0u) | (unsigned(id)&31u);
    }
    std::string name;
    std::string family,formerName;
    std::string surname() const {
        return family.empty()?originalSurname():family;
    }
    std::string fullName() const {return name+" "+surname();}
    std::string originalSurname() const {
        static constexpr const char* families[]={"Isaksson","Berg","Lind","Holt","Vale","Dahl","Stone","Sato",
            "Reyes","Ellis","Brooks","Khan","Lund","Voss","Frost","Tran","Nyberg","Park","Ward","Costa",
            "Silva","Patel","Meyer","Chen","Reed","Kaur","Bennett","Lopez","Andersson","Hayes","Novak","Gray"};
        unsigned key=unsigned(rolls)*7927u+unsigned(id)*17u;
        for(unsigned char c:name) key=key*31u+c;
        return families[(key^(key>>16))%std::size(families)];
    }
    bool female=false,locked=false;
    static constexpr int startingMax=35;
    int strength=20,dexterity=20,stamina=20,skill=20;
    double colour=1,giving=.5,forgive=.5;
    void limitStartingStats(){
        for(int* n:{&strength,&dexterity,&stamina,&skill}) *n=std::clamp(*n,0,startingMax);
    }
    static constexpr const char* women[]={
        "Ada","Agnes","Alma","Amira","Anika","Anna","Aria","Astrid","Ava","Bea","Clara","Cleo",
        "Dara","Dina","Elin","Elsa","Esme","Eva","Faye","Fern","Freya","Greta","Hana","Hazel",
        "Ida","Iris","Isla","Jade","June","Kaia","Lena","Liv","Luna","Mae","Mara","Maya",
        "Mila","Mira","Nia","Nora","Olive","Rosa","Ruth","Saga","Selma","Sofia","Tara","Zara"};
    static constexpr const char* men[]={
        "Adam","Alden","Ali","Aron","Ash","Axel","Ben","Bo","Caleb","Carl","Dante","David",
        "Eli","Emil","Erik","Evan","Felix","Finn","Flint","Gabe","Hugo","Ian","Ivar","Jonas",
        "Kai","Karl","Kit","Lars","Leo","Levi","Liam","Luca","Malik","Mateo","Max","Milo",
        "Nils","Noah","Omar","Oren","Oscar","Otto","Ravi","Reed","Rowan","Theo","Tomas","Victor"};
    static_assert(std::size(women)==std::size(men));
    const char* givenName(int index) const {return (female?women:men)[index%std::size(men)];}
    void randomize(unsigned seed,int index,bool equal,bool keepName=false){
        id=index+1;
        auto draw=[&](unsigned channel){
            std::mt19937 stream(seed+id*73471u+channel*3121u+rolls*7927u);
            return stream()%10000/10000.;
        };
        female=draw(2)<.5;
        if(!keepName) name=givenName(int(draw(1)*std::size(men)));
        assignVoice(seed*2654435761u+rolls*7927u);
        style=int(draw(3)*4)*2+int(female);
        auto initial=[&](unsigned channel){return equal?23:10+int((startingMax-9)*draw(channel));};
        strength=initial(4);
        dexterity=initial(5);
        stamina=initial(6);
        skill=initial(7);
        colour=draw(8)<.5?-1:1;
        giving=draw(9);
        forgive=draw(10);
    }
};
struct Life : Identity, Inventory::Stock {
    long long wastedFood=0;
    // The woodland patch has a single persistent identity in each world.
    bool triedWoodland=false;
    Inventory::FoodLot campInput;
    bool cookingOutside() const {return campInput.units>0;}
    void discardCampInput(){
        wastedFood+=campInput.units;
        campInput={};
    }
    using Good=Inventory::Good;
    Outfit outfit=Outfit::Summer;
    // Implemented by Person once needs and carried stock are available.
    std::vector<Bond> ties{};
    std::bitset<TechniqueCount> skills{1},clues;
    int trials[TechniqueCount]{},failures[TechniqueCount]{},teacher[TechniqueCount]{};
    // Birth links are one-based permanent IDs. Care assignments can change.
    struct FamilyAttempt {
        int at=-1,peer=0,roll=-1,odds=0;
        bool femaleAtAttempt=false,started=false,pending=false,lost=false;
        int shelter=0,helper=0,review=-1,delivered=0;
    } gestation;
    // Derived on clock changes and reload, never an independent save field.
    double familyDemand=1;
    int bornAt=0,generation=0,nameRecord=0;
    std::array<int,2> parents{};
    int carer=0,lastHelper=0,lastCare=-1,unmet=-1;
    int careSeconds=0;
    int injury=0,collapse=0,detours=0,visits=0;
    TimberBatch jobWood;
    Wood cargo=Unsorted;
    int payer=0;
    int house=Lean,host=-1,proposal=-1,trip=0,nextTalk=0,finishedMeal=0;
    int obligation=0,roomTime=0,riverTrips=0,styleRoof=0,styleWall=0,styleFloor=0,styleTrim=0;
    bool pack=false,tool=false,consent=true,localRain=false;
    bool metalworking=false,bronzePot=false;
    std::bitset<2> seams,outerSeams;
    bool knowsSeam(int k) const {return k<2?seams[k]:outerSeams[k-2];}
    void discoverSeam(int k){if(k<2) seams.set(k);else outerSeams.set(k-2);}
    int metalTrials=0,smelts=0,axesMade=0,bronzeCourses=0;
    double mood=.5,comfort=0,protection=0,crowding=0,joy=0;
    std::bitset<ItemCount> furniture;
    Job job;
    std::vector<std::string> story;
    std::string status,goal="Find a dry place",symptom;
    void remember(std::string event){
        if(!story.empty() && story.back()==event) return;
        if(story.size()>=12) story.erase(story.begin());
        story.push_back(event);
    }
    double beauty(const Life& room) const {
        return room.furniture[Hanging]?.18*colour:0;
    }
    double thirst=0,hunger=0,tired=0,social=0,trust=.5;
    int load=0;
    Inventory::Intake intake;
    Inventory::Supplies supplies;
    Inventory::FoodGroup cooking=Inventory::FoodGroup::Unknown;
    int harvestAt=0;
    Garden garden;
    bool historicalMeals=false,seasoning=false,cookingStale=false;
    Preparation cookingMethod=Preparation::Unknown;
    bool simmering=false;
    void consumeFood(Inventory::FoodGroup group,Preparation method=Preparation::Fresh,bool staleServing=false,bool hot=false){
        ++supplies.eaten;
        if(historicalMeals){
            intake.eat(group);
            hunger=staleServing?hunger*.5:0;
            if(hot) mood=std::min(1.,mood+.12);
            return;
        }
        bool seasoned=seasoning && (hot || method==Preparation::FireCooked);
        if(seasoned) seasoning=false;
        const double priorMorale=intake.morale();
        Inventory::MealRecord serving{group,method,staleServing,seasoned,hot};
        intake.record(serving);
        if(group==Inventory::FoodGroup::Unknown) hunger=staleServing?hunger*.5:0;
        else hunger=std::max(staleServing?hunger*.5:0.,hunger-serving.relief());
        mood=std::clamp(mood-priorMorale+intake.morale(),0.,1.);
    }
    void consumeWater(Inventory::WaterSource source){
        intake.drink(source);
        ++supplies.drunk;
        thirst=0;
    }
    bool barrel=false;
    // Older tapes used the skill bit for both knowledge and possession.
    bool historicalStores=false;
    bool hasBarrel() const {return historicalStores?skills[Barrel]:barrel;}
    int barrelRoom() const {return hasBarrel()?std::max(0,5-carriedStock(Good::Food)):0;}
    bool canFillBarrel(int units) const {return units>0 && units<=barrelRoom();}
    bool fillBarrel(Inventory::Batch& servings){
        if(servings.kind!=Good::Food || !canFillBarrel(servings.units) || !validBatch(servings)) return false;
        receiveStock(servings);
        servings={};
        return true;
    }
    int harvestRoom() const {
        if(hasBarrel()) return barrelRoom();
        return !carriedStock(Good::Food) && canStoreFood();
    }
    void gatherFood(int now,PlantSpecies plant=PlantSpecies::Unknown){
        if(!historicalFood){
            if(harvestRoom())
                receiveStock(Inventory::serving(plant==PlantSpecies::Unknown?Inventory::FoodGroup::Unknown:
                    Inventory::FoodGroup::Fruit,now+(hasBarrel()?1800:600),1,plant,plant==PlantSpecies::Unknown?-1:now));
            return;
        }
        if(skills[Barrel]){
            provisions+=std::max(0,5-carriedStock(Good::Food));
            foodExpiry=now+1800;
        } else if(!carriedStock(Good::Food) && spaceLeft()>=.2){
            provisions=1;
            foodExpiry=now+600;
        }
    }
    // Keep the historical pack bit as the single source for a worn pack.
    enum class Gear { Pockets, Basket, Pack };
    bool basket=false,basketLearned=false;
    int basketTrials=0;
    Gear gear() const {return pack?Gear::Pack:basket?Gear::Basket:Gear::Pockets;}
    bool knowsGear(Gear item) const {
        return item==Gear::Pockets || (item==Gear::Basket && basketLearned) ||
               (item==Gear::Pack && skills[Pack]);
    }
    double capacityLitres() const {return pack?15.:basket?9.:4.;}
    bool canCarry(Good kind,int units,bool acceptExcess=false) const {
        if(units<=0) return false;
        if(kind==Good::Water) return skills[Bucket] && units<=2-carriedStock(kind);
        if(kind<Good::Food || kind>Good::Silver ||
           units>std::numeric_limits<int>::max()-carriedStock(kind)) return false;
        return acceptExcess || occupiedSpace(hasBarrel(),kind,units)+.3*hides+.1*bones<=capacityLitres()+1e-9;
    }
    bool canStoreFood() const {return canCarry(Good::Food,1);}
    bool stale(int now) const {return foodExpiry>0 && foodExpiry-now<=120;}
    void eatStored(int now){
        eatFrom(*this,now);
    }
    void eatFrom(Life& donor,int now){
        bool old=donor.stale(now);
        auto batch=donor.takeStock(Good::Food,1);
        if(!batch.units) return;
        auto method=batch.lots.empty()?Preparation::Unknown:batch.lots.front().preparation;
        consumeFood(batch.food.first(),method,old);
    }
    void tendStores(int now,bool home,bool current=false){
        if(int spoiled=spoiledUnits(now)){
            wastedFood+=spoiled;
            takeStock(Good::Food,spoiled);
            remember("Discarded spoiled food");
        }
        if(skills[Farming] && home && now>=harvestAt && water && !provisions){
            if(current){
                if(!canStoreFood() || drinks.first()==Inventory::WaterSource::Contaminated) return;
                // The existing garden yields up to five servings. Harvest
                // pulses alongside roots and rotate single unbarrelled crops.
                int yield=hasBarrel()?barrelRoom():1;
                if(yield<1) return;
                takeStock(Good::Water,1);
                int pulses=yield>1?yield/2:(harvestAt/600)%2;
                int expiry=now+(hasBarrel()?1800:600);
                if(pulses) receiveStock(Inventory::serving(Inventory::FoodGroup::Pulses,expiry,pulses,PlantSpecies::Unknown,now));
                if(yield>pulses) receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,expiry,yield-pulses,PlantSpecies::Unknown,now));
                supplies.grown+=yield;
                ++supplies.work;
            }else{
                takeStock(Good::Water,1);
                if(historicalFood || !hasBarrel()) gatherFood(now);
                else {
                    int units=barrelRoom();
                    if(units>0) receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,now+1800,units,PlantSpecies::Unknown,now));
                }
            }
            harvestAt=now+600;
            remember(current?"Harvested garden servings":"Watered garden and gathered roots");
        }
    }
    // Private field experience. Reports can influence restraint, never practice.
    bool rod=false;
    int casts=0;
    int hides=0,bones=0,huntAttempts=0,huntCatches=0;
    int poorHunts=0,lastHunt=-1;
    int nextStudy=0,slowUntil=0;
    bool divert=false;
    int bankSide=0;
    double spaceLeft() const {
        const double remaining=capacityLitres()-volume();
        return remaining>0 ? remaining+1e-9 : 0.;
    }
    bool overloaded() const {return volume()>capacityLitres()+1e-9;}
    // This text is assembled exclusively from the speaker's own observations.
    std::string brief(const Identity& addressed,const std::string& request) const {
        std::ostringstream s;
        s<<name<<" | "<<goal.substr(0,170)<<" | "<<status.substr(0,100)
         <<" | "<<symptom<<" | "<<(localRain?"raining":"no local rain");
        if(addressed.id!=id && addressed.id>0 && addressed.id<=int(ties.size())){
            auto& link=ties[addressed.id-1];
            s<<" | "<<addressed.name<<" / "<<(link.anger>.15?"wary":link.trust>0?"trusted":"uncertain");
        }
        for(int j=int(story.size())-1;j>=0 && j>=int(story.size())-3;j--) s<<" | "<<story[j].substr(0,72);
        s<<" | "<<request.substr(0,96)<<" | Skills";
        for(int k=0;k<TechniqueCount;k++) if(skills[k]) s<<", "<<recipes[k].name;
        return s.str().substr(0,850);
    }
    double effective() const {
        return std::max(5.,(strength-injury-tired*16-hunger*6-thirst*9)/familyDemand);
    }
    int hands() const {return load==3?2:load;}
    double mass(bool historical=false) const {
        return .7*rod+.3*hides+.1*bones+6.*load+pack*1.2+(historical?0.:basket*.6)+tool*1.4+carriedStock(Good::Stone)*1.5+(historical?0.:dressedStone*3.)+
               .2*(carriedStock(Good::Copper)+carriedStock(Good::Tin)+carriedStock(Good::Bronze)+carriedStock(Good::Silver))+1.55*carriedStock(Good::BronzeAxe)+
               carriedStock(Good::Fibre)*.15+carriedStock(Good::Stick)*.55+
               .25*carriedStock(Good::Food)+.5*carriedStock(Good::Water)+.4*skills[Bucket]+.8*hasBarrel();
    }
    double volume() const {
        return occupiedSpace(hasBarrel())+.9*rod+.3*hides+.1*bones;
    }
    double risk(int units,double slope,bool shared,bool historical=false) const {
        double demand=(mass(historical)-6*load+units*6)*(shared?.55:1.)+std::max(0.,slope)*5;
        double capacity=3+effective()*.26+skill*.045+stamina*.025+tool*2;
        double strain=!historical && overloaded()?.16:0.;
        return std::clamp((demand/capacity-.46)*.65+tired*.13+strain,0.,.94);
    }
    double assist(int other) const {
        auto& link=ties[other];
        return social+trust+giving*.15+link.trust+link.thanks-link.anger-tired;
    }
    bool ready(int k) const {
        auto& r=recipes[k];
        return k!=Footings && (r.prerequisite<0||skills[r.prerequisite]) &&
               hasMaterials(r.sticks,r.stone,r.fibre);
    }
    void consume(int k){
        auto& r=recipes[k];
        if(!ready(k)) return;
        spendMaterials(r.sticks,r.stone,r.fibre);
        trials[k]++;
    }
    void discover(int k,int mentor=-1){
        skills.set(k);
        teacher[k]=mentor;
        remember(std::string("Learned ")+recipes[k].name);
        for(int next=Rope;next<Footings;next++)
            if(recipes[next].prerequisite==k) clues.set(next);
        if(k==StoneAxe) tool=true;
    }
    void completeTrial(int k,int mentor=-1){
        discover(k,mentor);
        if(k==Pack) pack=true;
        if(k==Barrel) barrel=true;
    }
};
}
