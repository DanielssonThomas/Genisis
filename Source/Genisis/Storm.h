#pragma once
#include "Watershed.h"
#include "Environment/Climate.h"
#include "Roster.h"
#include "Record.h"
#include "Plans/Camps.h"
#include "Households/Names.h"
#include "Construction/Blueprints.h"
#include <array>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <bitset>
#include <vector>
#include <random>
#include <cmath>
#include <string>
#include <algorithm>

namespace Clearing {
enum Task { Think, Drink, Eat, Rest, Gather, Deliver, Lift, Carry, Build, Sleep, Study, Walk };
struct Person : Life {
    struct TimberJourney {
        int source=-1,started=-1,finished=-1,seconds=0,units=0,delivered=0;
        double metres=0;
        int outbound=-1,inbound=-1;
    } journey;
    bool departed=false;
    enum Cause { Alive, Starvation, Dehydration, Trauma, OldAge };
    int deathCause=Alive,diedAt=-1,rescue=0;
    bool dressed=false;
    ActorSet losses;
    int mourns=0,learnedAt=-1;
    bool pauseDue=false;
    Point pos,site;
    struct PlacedGear { Gear item; Point pos; };
    struct PlacedGoods { Inventory::Batch goods; Point pos; };
    std::vector<PlacedGear> equipment;
    std::vector<PlacedGoods> deposits;
    int nextDepositExpiry=0;
    int mealAgreement=0;
    void scheduleExpiry(int expiry){
        if(expiry && (!nextDepositExpiry || expiry<nextDepositExpiry)) nextDepositExpiry=expiry;
    }
    void expireDeposits(int now){
        if(!nextDepositExpiry || now<nextDepositExpiry || historicalFood) return;
        nextDepositExpiry=0;
        for(auto& d:deposits){
            wastedFood+=d.goods.discardExpired(now);
            if(d.goods.units) scheduleExpiry(d.goods.expiry);
        }
        std::erase_if(deposits,[](const auto& d){return !d.goods.units;});
    }
    int gearCount(Gear item) const {
        return int(gear()==item)+int(std::count_if(equipment.begin(),equipment.end(),
            [item](const PlacedGear& placed){return placed.item==item;}));
    }
    Inventory::Stock rack;
    struct GranaryBin { int owner=-1; Inventory::Batch goods; };
    std::vector<GranaryBin> granary;
    Construction::Project project;
    Wood deliveries[6]={Unsorted,Unsorted,Unsorted,Unsorted,Unsorted,Unsorted};
    bool extending() const {return project.extension.building();}
    bool patching() const {return project.claimed() && work==180 && project.repairCondition()<Construction::Project::braceAt;}
    Point workSite() const {return job.type<0 && (patching()?project.atBay():extending())?project.bay(site):site;}
    Point sleepSite(int resident) const {return resident>=0 && project.extension.guest==resident?project.bay(site):site;}
    int progress() const {return extending()?project.extension.work:work;}
    int stock() const {return extending()?project.extension.wood:wood;}
    const auto& boards() const {return extending()?project.extension.deliveries:deliveries;}
    auto& boards(){return extending()?project.extension.deliveries:deliveries;}
    double wet=0,cold=0;
    Task task=Think;
    int gameReport=-1;
    int helped=-1,helpedAt=0;
    int wood=0,source=-1,partner=-1,bed=-1,until=0,retry=0,memory=0,work=0;
    bool seen=false;
    std::bitset<4> known;
    std::vector<int> discovered;
    std::vector<bool> discoveredMask;
    std::array<std::string,4> landmarks{};
    int guest=-1,priorityUntil=0;
    bool firstUse=false;
    int mealAt=0;
    bool sleptWell=false;
    double taste=0;
    std::string reason;
    std::string last;
};
struct Tree {
    Point pos;
    int stock=6,owner=-1;
    Wood species=Unsorted;
    int ready=0;
    PlantSpecies fruit=PlantSpecies::Unknown;
    Growth crop{};
    bool ripe(int now,int year) const {
        return crop.units>0 && growsIn(plantSpec(fruit).seasonMask,now,year);
    }
    bool bearsFruit() const {return fruit!=PlantSpecies::Unknown;}
    bool standing() const {return stock>0 || fruit==PlantSpecies::Banana;}
    double maturity() const {return unit(double(stock)/timber(species).yield);}
    double scale() const {return .53+.44*maturity();}
};
struct Storm : Watershed, CampCouncil {
    #include "Plans/Camps.inl"
    Kit kit=defaults();
    bool equal=false,legacy=false;
    // External profile namespace. Excluded from deterministic gameplay and replay.
    std::string profileId;
    int revision=0,pathRequests=0;
    std::vector<Agreement> agreements;
    std::mt19937 rng;
    std::mt19937 trialsRng{1731};
    std::vector<Person> people;
    std::vector<Tree> trees=std::vector<Tree>(90);
    std::array<Point,4> resources{{{-16,4},{9,-14},{18,6},{-10,15}}};
    // Resource 2. Existing worlds have renewable loose scree. A finite bank
    // exposes its rock shelves only after the loose stones have been lifted.
    static constexpr int StoneNode=2, ShelfUnits=3, Shelves=3, Loose=4;
    int bankStone=-1;
    int scree=0;
    int looseCount() const {return ecology()?scree:std::max(0,bankStone-Shelves*ShelfUnits);}
    bool needsPick() const {return bankStone>0 && !looseCount();}
    bool canTakeStone(const Person& p) const {
        return bankStone!=0 && (!needsPick() || p.tool || p.skills[StoneAxe]);
    }
    int takeStone(const Person& p){
        if(!canTakeStone(p)) return 0;
        int n=std::min(int(p.spaceLeft()/.6),biome==Ridge?2:1);
        if(bankStone<0) return n;
        n=std::clamp(n,0,needsPick()?bankStone:looseCount());
        if(ecology() && scree) scree-=n;
        bankStone-=n;
        return n;
    }
    int pairs=0;
    std::string feed[6];
    double roll(){return rng()%10000/10000.;}
    // Append-only stand IDs. Dropped stock is indexed as soon as it lands.
    std::map<std::pair<int,int>,std::vector<int>> cells;
    int stockRevision=0;
    #include "Civilization/History.inl"
    #include "Civilization/Supplies.inl"
    static int cell(double value){return int(std::floor(value/26.));}
    void indexStand(int k){
        auto pos=trees[k].pos;
        cells[{cell(pos.x),cell(pos.y)}].push_back(k);
    }
    void rebuild(){
        // Only a new camp can relocate obstructed stands. Historical locations
        // are authoritative even if today's generator would reject them.
        for(int k=0;k<std::min(90,int(trees.size()));++k){
            auto& spot=trees[k].pos;
            if(dryTreeSite(spot)) continue;
            Point origin=spot;
            bool found=false;
            for(int radius=1;radius<=24 && !found;++radius) for(int n=0;n<16;n++){
                double angle=(n+k)*.3926990817;
                Point candidate{origin.x+radius*cos(angle),origin.y+radius*sin(angle)};
                if(!dryTreeSite(candidate) || candidate.distance({})<5) continue;
                bool clear=true;
                for(auto& q:people) if(q.site.distance(candidate)<3 || q.pos.distance(candidate)<1) clear=false;
                for(auto node:resources) if(node.distance(candidate)<2) clear=false;
                for(int j=0;j<std::min(90,int(trees.size()));++j)
                    if(j!=k && trees[j].pos.distance(candidate)<1.6) clear=false;
                if(clear){spot=candidate;found=true;break;}
            }
        }
        rebuildIndices();
    }
    void rebuildIndices(){
        surveys.clear();
        scatterTrunks();
        cells.clear();
        for(int k=0;k<int(trees.size());k++) indexStand(k);
        for(auto& p:people){
            p.discoveredMask.assign(trees.size(),false);
            for(int k:p.discovered) p.discoveredMask[k]=true;
        }
        rebuildRecipients();
    }
    void rebuildRecipients(){
        std::fill(recipients.begin(),recipients.end(),ActorSet{});
        for(int j=0;j<size();j++) if(inbox[j].sender>=0) recipients[inbox[j].sender].add(j);
    }
    void putTimber(Point spot,int units,Wood type){
        while(units>0){
            int stack=std::min(9,units);
            trees.push_back({spot,stack,-1,type,0});
            indexStand(int(trees.size())-1);
            ++stockRevision;
            units-=stack;
        }
    }
    void drop(Person& p){
        putTimber(p.pos,p.load,p.cargo);
        p.cargo=Unsorted;
        p.load=0;
    }
    #include "Environment/Plants.inl"
    #include "Environment/Fishing.inl"
    void generateWoodland(){
        for(auto& tree:trees) tree.pos={roll()*240-120,roll()*240-120};
    }
    // Reference trials rely on the implicit generator. Player setup opts in explicitly.
    Storm(unsigned key=731,bool demo=true,int count=8,Biome choice=Forest,bool same=false,int generator=-1,double woodlandDensity=1):rng(key){
        terrainVersion=generator<0?(demo?1:2):generator;
        if(continental()) sizeChart();
        regionalYields=continental();
        if(ecology()) density=std::clamp(woodlandDensity,.35,1.65);
        seed=key;
        trialsRng.seed(seed+1000);
        equal=same;
        legacy=count==8 && demo && choice==Forest;
        biome=choice==Surprise?Biome(std::mt19937(key+69)()%3):choice;
        resizeRoster(std::clamp(count,1,PublicPopulation));
        start=demo?300:180+int(roll()*420);
        end=start+240;
        generateWoodland();
        if(!legacy){
            resources[3]=biome==Marsh?Point{-7,12}:Point{-10,15};
            resources[2]=biome==Ridge?Point{13,6}:Point{18,6};
            if(biome==Marsh) resources[1]={7,-11};
            for(auto& tree:trees){
                if(!reachable(tree.pos)) tree.pos.y=channel(tree.pos.x)+6;
                if(region(tree.pos)==Forest) tree.stock=9;
            }
        }
        for(int i=0;i<size();i++){
            auto& p=people[i];
            p.pos={double(i%4)*2-3,double(i/4)*3};
            p.site={double(i%4)*7-11,i<4?-6.:9.};
            p.randomize(seed,i,equal);
            founder(p,0);
            if(i>=8){
                p.pos={double(i%6)-3,double(i/6)-2};
                p.site={double(i%6)*7-18,((i/6)%2?-1.:1.)*(15+6*((i-6)/12))};
            }
            if(!legacy && i>=8){
                int cell=i-8;
                p.site={double(cell%6)*6-15,(cell/6)%2?15.+6*(cell/12):-13.-6*(cell/12)};
            }
            if(biome==Marsh && low(p.site)) p.site.x=-4;
            trees[i].pos={p.site.x,p.site.y*3};
            if(i>=8 || !reachable(trees[i].pos) || (!legacy && p.pos.distance(trees[i].pos)>25)){
                trees[i].pos={p.pos.x*5-6,p.pos.y*5};
                if(!reachable(trees[i].pos)) trees[i].pos={-8,3};
                if(i<8) regeneration="Moved a buried stand to the near bank";
            }
            p.styleRoof=p.style%3;
            p.styleTrim=i%3;
            p.styleWall=p.style/3;
            p.styleFloor=i%2;
            if(biome==Ridge) trees[i].stock=4;
            p.social=legacy?roll():p.giving*.47+(std::mt19937(seed+p.id*1109u)()%1000)*.00053;
            p.taste=p.social*.1;
            p.thirst=roll()*.6;
            p.hunger=roll()*.6;
            if(i==0 && terrainVersion>=CampTerrain) placeStaples(p.pos);
            // Validate the final gathering sites against every founder.
            for(auto node:resources) if(p.pos.distance(node)>26 || !reachable(node)){
                regeneration="Starting supplies inaccessible / moved to near bank";
                resources={{{-16,4},{9,-14},{18,6},{-10,15}}};
                break;
            }
        }
        if(ecology()) seedPlants();
        uniqueNames();
        rebuild();
        if(regionalYields){
            placeRegionalYields();
            rebuildIndices();
        }
    }
    bool pendingName(const Person& p) const {
        return p.nameRecord && std::any_of(nameTalks.begin(),nameTalks.end(),[&](const NameTalk& talk){
            return talk.child==p.nameRecord && !talk.agreed();
        });
    }
    void rerollProfile(int i){
        auto& p=people[i];
        const bool keepName=pendingName(p);
        ++p.rolls;
        p.randomize(seed,i,equal,keepName);
        if(!keepName) uniqueNames(i);
        p.social=p.giving;
    }
    void changeName(int i,int direction=1){
        auto& p=people[i];
        if(pendingName(p)) return;
        int n=int(std::size(Identity::men)),index=0;
        while(index<n && p.name!=p.givenName(index)) ++index;
        for(int step=1;step<=n;step++){
            auto candidate=p.givenName((index+direction*step+n)%n);
            if(std::none_of(people.begin(),people.end(),[&](const Person& q){return q.name==candidate;})){
                p.name=candidate;return;
            }
        }
    }
    void uniqueNames(int changed=-1){
        std::set<std::string> used;
        if(changed>=0){
            for(int i=0;i<size();i++) if(i!=changed) used.insert(people[i].name);
            if(used.count(people[changed].name)) changeName(changed);
            return;
        }
        for(bool locked:{true,false}) for(int i=0;i<size();i++) if(people[i].locked==locked){
            if(used.count(people[i].name)) changeName(i);
            used.insert(people[i].name);
        }
    }
    int size() const {return int(people.size());}
    bool ambiguousName(int resident) const {
        auto key=foldedSpeech(people[resident].name);
        for(int i=0;i<size();++i)
            if(i!=resident && member(i) && foldedSpeech(people[i].name)==key) return true;
        return false;
    }
    #include "Reflections.inl"
    #include "Environment/Exposure.inl"
    #include "Households/Membership.inl"
    #include "Households/Names.inl"
    #include "Inventory/Operations.inl"
    #include "Inventory/Carrying.inl"
    #include "Inventory/GearRecord.inl"
    #include "Inventory/Disputes.inl"
    #include "Civilization/Currency.inl"
    #include "Civilization/Payments.inl"
    #include "Inventory/Payments.inl"
    #include "Inventory/Barter.inl"
    #include "Civilization/Bronze.inl"
    #include "Households/Duties.inl"
    #include "Furnishings/Services.inl"
    #include "Furnishings/Entrances.inl"
    #include "Furnishings/Passage.inl"
    #include "Construction/Title.inl"
    #include "Construction/TitleRecord.inl"
    #include "Civilization/Dissent.inl"
    #include "Civilization/Charter.inl"
    #include "Civilization/Survey.inl"
    #include "Community.inl"
    #include "Construction/Hauling.inl"
    #include "Construction/Transport.inl"
    #include "Civilization/Contact.inl"
    #include "Plans/Residence.inl"
    #include "Choices.inl"
    #include "Exchange.inl"
    #include "SpeechFacts.inl"
    #include "Fireside.inl"
    #include "Movement.inl"
    #include "Perception.inl"
    #include "Wildlife.inl"
    #include "Environment/ResourceRegions.inl"
    #include "Construction/Territory.inl"
    #include "Civilization/Association.inl"
    #include "Construction/Incidents.inl"
    #include "Construction/IncidentRecord.inl"
    #include "Construction/TerritoryRecord.inl"
    #include "Environment/GroundSurvey.inl"
    #include "Environment/Gardens.inl"
    #include "WorldStats.inl"
    #include "Construction/Sites.inl"
    #include "Construction/Inventory.inl"
    #include "Construction/Fire.inl"
    #include "Construction/Integrity.inl"
    #include "Construction/Restoration.inl"
    #include "Construction/Work.inl"
    #include "Construction/Masonry.inl"
    #include "Roster/Membership.inl"
    #include "Households/Dependents.inl"
    #include "Households/Gestation.inl"
    #include "Households/Mortality.inl"
    #include "Journal.inl"
    int roofs() const {
        int n=0;
        for(auto& p:people) n+=!p.departed && p.work==180;
        return n;
    }
    void note(int i,std::string msg){
        int topic=Needs;
        if(msg.starts_with("roof") || msg.starts_with("finished")) topic=Shelter;
        if(msg.starts_with("declines")) topic=Refused;
        if(msg.starts_with("left") || msg.starts_with("moves")) topic=Moves;
        if(msg.starts_with("discovered") || msg.starts_with("joint design") || msg=="supervised success") topic=Learning;
        if(msg.find("pole")!=std::string::npos || msg.find("help")!=std::string::npos) topic=Cooperation;
        // Keep the latest life change of each kind beyond the twelve recent entries.
        if(topic==Shelter || topic==Moves || topic==Learning || msg=="pole delivered together"){
            auto& landmark=people[i].landmarks[topic==Shelter?0:topic==Moves?1:topic==Learning?2:3];
            landmark=std::to_string(time)+"s "+msg;
        }
        if(topic!=Needs || msg.starts_with("collapsed") || msg.starts_with("strained"))
            logEvent(i,topic,msg,people[i].partner);
        for(int j=5;j>0;j--) feed[j]=feed[j-1];
        people[i].last=msg;
        if(msg!="drank" && msg!="ate berries" && msg!="picked branch" && msg!="branch delivered") people[i].remember(msg);
        feed[0]=std::to_string(time)+"s   "+people[i].name+" #"+std::to_string(i+1)+"  "+msg;
    }
    void release(int i){
        auto& p=people[i];
        cancelJourney(p);
        if(p.payer) revokeStock(p.payer);
        if(p.source>=0){
            auto& tree=trees[p.source];
            tree.owner=-1;
        }
        // A solo carrier relinquishes its stand at pickup, before the delivery.
        if(p.load) drop(p);
        p.source=-1;
        p.task=Think;
        p.retry=time+60;
        if(p.partner<0) return;
        auto& q=people[p.partner];
        q.partner=p.partner=-1;
        q.task=Think;
        q.bed=-1;
        p.guest=-1;
        p.firstUse=false;
        q.trust*=.6;
        interact(int(&q-people.data()),i,Broken);
        closePromise(i,-2);
        note(i,"promise abandoned");
    }
    static constexpr double sightRange=26;
    bool seesThreat(const Person& p,const Beast& beast) const {
        return !beast.prey() && !nursing(beast) && beast.awayUntil<=time && p.pos.distance(beast.pos)<=8 && sees(p,beast.pos);
    }
    void observe(Person& p){
        if(!adult(p.id-1)) return;
        auto knownBefore=p.known;
        // Opening surveys in historical worlds carry only the four base landmarks.
        if(time>1 && !replayBeforeBronze) for(int k=0;k<int(deposits.size());++k){
            if(!p.knowsSeam(k) && sees(p,deposits[k].pos)) p.discoverSeam(k);
        }
        constexpr double sight=sightRange;
        for(int k=0;k<4;k++) if(sees(p,resources[k])) p.known.set(k);
        auto first=p.discovered.size();
        p.discoveredMask.resize(trees.size());
        for(int x=cell(p.pos.x)-1;x<=cell(p.pos.x)+1;x++)
            for(int y=cell(p.pos.y)-1;y<=cell(p.pos.y)+1;y++){
                auto it=cells.find({x,y});
                if(it==cells.end()) continue;
                for(int k:it->second){
                    if(p.discoveredMask[k]) continue;
                    if(!sees(p,trees[k].pos)) continue;
                    p.discovered.push_back(k);
                    p.discoveredMask[k]=true;
                }
            }
        std::sort(p.discovered.begin()+first,p.discovered.end());
        if(p.seen && fireside && p.task!=Think){
            int actor=int(&p-people.data());
            if((!knownBefore[0] && p.known[0] && p.thirst>.5) ||
               (!knownBefore[1] && p.known[1] && p.hunger>.5) ||
               (!first && !p.discovered.empty() && p.task==Walk && !p.wood))
                signalDecision(actor);
            for(auto& beast:beasts) if(seesThreat(p,beast)) signalDecision(actor);
        }
        p.seen=true;
    }
    int place(int i) const {
        int host=guestPlace(i);
        return host>=0?host:assignedBeds(i).owner;
    }
    bool covered(int i) const {
        int roof=place(i);
        return roof>=0 && people[i].pos.distance(people[roof].sleepSite(i))<(fireside?houseRadius+.2:1.);
    }
    bool canHaul(int i,int j,int id) const {
        auto& p=people[i];
        auto& q=people[j];
        return canWork(i,Lift) && canWork(j,Lift) && i!=j && id>=0 && trees[id].stock>=3 && !flooded(trees[id].pos) && !flooded(p.site) &&
            p.work<180 && p.project.safe() && plannedBeds(i)>=2 &&
            p.wood<=3 && p.guest<0 && p.bed<0 && q.bed<0 && q.work<180 &&
            available(j) && q.task==Think && p.consent && p.pos.distance(q.pos)<=(fireside?3:12);
    }
    void startHaul(int i,int j,bool firstUse){
        auto& p=people[i];
        if(routeTimber()) p.journey=estimateHaul(p,p.source,3);
        auto& q=people[j];
        p.firstUse=firstUse;
        p.obligation=promise(i,j,Ask);
        p.guest=j;
        q.bed=i;
        p.partner=j;
        q.partner=i;
        p.task=q.task=Lift;
        p.until=time+90;
        note(j,"accepts bed for help");
    }
    bool replayBeforeBays=false;
    bool bayPaused(const Person& p) const {
        return p.extending() && (p.patching() || flooded(p.site) || flooded(p.project.bay(p.site)));
    }
    void plan(int i){
        if(!adult(i)) return;
        auto& p=people[i];
        if(fireside && (!controlled[i] || fallback[i]) && !p.load &&
           (!p.known[0] || !p.known[1] || nearestWood(i)<0) && !(p.hunger>=.35 && fishingSite(p)>=0)){
            facing[i]=std::remainder(facing[i]+2.0943951,6.2831853);
            observe(p);
        }

        if(p.load){p.task=Deliver;return;}
        if(p.offer.priced && !p.offer.awaitingReply && p.offer.claimant && !urgent(p) &&
           people[p.offer.claimant-1].job.type==MakeAxe) return;
        if(tryOfflineTreaty(i) || tryOfflineContact(i) || tryOfflineUse(i) || tryOfflineRepayment(i) || tryUnitTrade(i) || tryAxeOrder(i) || tryOfflineTrade(i)) return;
        if(seekCover(i)) return;
        if(planResidence(i)) return;
        if(canWork(i,Build) && fireside && p.work<180 && place(i)<0 && !urgent(p) && !waitingForBay(i)) chooseSite(i);
        if(canWork(i,Build) && canAlterProject(i) && p.patching() && !urgent(p)){
            if(ready(p)){p.task=Build;return;}
            if(study(i,4,nearestWood(i))) return;
        }
        if(p.work==180 && p.guest>=0 && !p.project.extension.side && (time+i)%45==0 &&
           (!controlled[i] || fallback[i]) && startExtension(i)) return;
        if(!p.extending() && !legacy && p.hunger<.68 && p.thirst<.68 && p.tired<.72){
            if(planMasonry(i) || planBronze(i) || pursue(i)) return;
        }
        double best=-100;
        auto score=[&](Task task,double value){
            if(value>best && canWork(i,task)){best=value;p.task=task;}
        };
        if((!fireside || p.thirst>=.35) && (p.known[0] || p.water)) score(Drink,p.thirst*2-p.pos.distance(resources[0])*.005);
        if(!fireside || p.hunger>=.35){
            int stand=nearbyFruit(p);
            int bank=fishingSite(p);
            if(p.known[1] || p.provisions || stand>=0 || bank>=0){
                double distance=p.pos.distance(stand>=0?trees[stand].pos:resources[1]);
                if(bank>=0) distance=p.pos.distance(fishingBank(bank));
                if(regionalYields && p.provisions) distance=0;
                score(Eat,p.taste+p.hunger*2-distance*.005);
            }
        }
        score(Rest,p.tired*2);
        const bool housed=place(i)>=0;
        if(housed) score(Sleep,.35+p.wet+p.tired*2+(!legacy?p.comfort*.22+p.joy-p.crowding:0));
        if(restrictedWork(i)){
            if(best<0) p.task=Rest;
            return;
        }
        if((!p.extending() && housed) || !canAlterProject(i)) return;
        if(p.progress()==180 || bayPaused(p)) score(Rest,.4);
        else if(ready(p)) score(Build,1.4);
        else {
            int id=nearestWood(i);
            if(id>=0 && (!fireside || p.project.claimed() || p.wood || p.work)){
                auto& t=trees[id];
                double cost=p.pos.distance(t.pos)*(1+.4*p.localRain+p.wet*.2)+t.pos.distance(p.site)*(1+mud);
                if(routeTimber()){
                    auto haul=estimateHaul(p,id,haulUnits(p,t));
                    cost=double(haul.seconds)/haul.units;
                }
                score(Gather,1.14+p.cold+.2*p.social-cost*.007+.12*(p.guest>=0)+.1*p.localRain);
            }
            if(fireside && (id<0 || (!p.project.claimed() && !p.wood && !p.work)) && best<.55){
                for(int n=0;n<8;n++){
                    auto target=waypoint(i,(time/8+i+n)%8);
                    if(!reachable(target) || flooded(target)) continue;
                    p.task=Think;
                    if(i==councilFor(i).leader && !controlled[i] && !replayBeforePlans && workParty(i).size()>=2){
                        auto shared=planChoices(i);
                        if(!shared.empty() && commitPlan(i,shared.front()) && scheduled(i)) return;
                    }
                    destination[i]=target;p.task=Walk;break;
                }
            }
            if(p.task!=Gather || id<0) return;
            auto& tree=trees[id];
            if(!reserveDelivery(i,id)){p.task=Think;return;}
            if(p.extending() || time<p.retry || p.social<.35 || tree.stock<3 || p.bed>=0 || p.wood>3 || p.guest>=0) return;
            for(int j=0;j<size();j++){
                if(!member(j)) continue;
                auto& q=people[j];
                if(controlled[j] || !canHaul(i,j,id)) continue;
                note(i,"offers bed for pole haul");
                double willingness=q.assist(i)-q.pos.distance(tree.pos)*.008;
                if(!q.consent || willingness<.55){
                    note(j,"declines");
                    int refusal=promise(i,j,Ask);
                    fact(refusal)->outcome=-1;
                    fact(refusal)->finished=time;
                    continue;
                }
                bool first=false;
                if(willingness<.85){
                    note(j,"asks for first use");
                    if(p.social<.65) continue;
                    first=true;
                }
                startHaul(i,j,first);
                break;
            }
        }
    }
    // Five deterministic cohorts per simulated second, then ordered survival and actions.
    int phaseIndex=0;
    void sense(){
        for(int i=phaseIndex;i<size();i+=5) if(member(i)) observe(people[i]);
        ++phaseIndex;
    }
    // The scheduler supplies only witnesses spared a duplicate call this tick.
    using DeferredWitnesses=DecisionFlags;
    void step(const DeferredWitnesses& deferred={},StandChecks checks=StandChecks::Scheduled){
        // Only a published continuous wait admits a world tick. Strict waits,
        // committed turns, offline rules and old tapes keep atomic resolution.
        const bool localTurn=tactical();
        if(localTurn && !continuousTurnWait()){
            tacticalStep();
            return;
        }
        DecisionFlags reserved;
        if(localTurn){
            reserved[combatant]=true;
            if(rival>=0) reserved[rival]=true;
            if(helper>=0) reserved[helper]=true;
        }
        surveying=checks==StandChecks::Scheduled && fireside && !localTurn && !talking();
        if(surveying) refreshSurveys();
        advanceWorld(deferred,reserved);
        surveying=false;
    }
    void advanceWorld(const DeferredWitnesses& deferred,const DecisionFlags& reserved){
        const bool localTurn=tactical();
        bool discussion=talking();
        if(discussion){
            // During a model wait only the participants yield their movement.
            bool pending=false;
            for(int i=0;i<size();++i) pending|=waiting[i] && boundary(i);
            if(listener<0 || !pending){
                conversationStep();
                advanceMeeting();
                return;
            }
        } else if(!localTurn){
            // A silent final commitment can close the floor between steps.
            if(advanceMeeting() || chanceEncounter()) return;
        }
        if(!localTurn && !time && fireside) for(int c=0;c<campCount();++c)
            if(council(c).leader>=0) organizeSearch(c);
        auto engaged=[&](int i){return discussion && (participant(i) || waiting[i] || (approaching.contains(i)));};
        while(phaseIndex<5) sense();
        phaseIndex=0;
        for(int k=0;k<size();k++) tickStart[k]=people[k].pos;
        advanceWeather();
        if(!treaties.empty()) reviewShifts();
        for(int c=0;c<campCount();++c) expireGrants(c);
        if(!replayBeforeMortality){
            for(int i=0;i<size();++i) if(member(i) && naturalDeath(i)) die(i,Person::OldAge);
            for(int i=0;i<size();++i) if(people[i].deathCause && time%5==0) shareLosses(i);
        }
        reviewFamilies();
        if(controlledBirths) deliverDue();
        stockExposure.assign(size(),0.);
        if(trackSupplies() && time%720==0) closeSupplyDay();
        // Thirty residents can each need one drink per ~90 seconds.
        // Leave headroom for carrying, irrigation and temporary demand spikes.
        if(trackSupplies() && spring.ready && time>=spring.ready){
            auto local=climateAt(resources[0]);
            int refill=fireside?(local.frozen?3:6+int(3*local.rain)):(rain()?9:6);
            if(spring.grow(time,36,10,refill)) ++stockRevision;
        }
        if(fireside) for(int i=0;i<size();++i) if(member(i)) inspectStructure(i);
        growPlants();
        renewFish();
        if(fireside && discussion) reviewWildlife();
        for(int i=0;i<size();i++) {
            if(!member(i)){
                if(!people[i].granary.empty()) ageRack(people[i]);
                continue;
            }
            ageFood(people[i]);
            tendOffer(people[i]);
            people[i].expireDeposits(time);
            auto& foodStore=people[i].rack;
            if(int spoiled=foodStore.spoiledUnits(time)){
                people[i].wastedFood+=spoiled;
                foodStore.takeStock(Good::Food,spoiled);
                if(!foodStore.provisions) foodStore.foodExpiry=0;
                people[i].remember("Discarded spoiled rack food");
            }
            bool home=shelter(i).capacity && people[i].pos.distance(people[i].site)<3;
            if(!adult(i)) people[i].tendStores(time,false);
            else if(trackSupplies()) supplyHome(i,home);
            else people[i].tendStores(time,home && (!ecology() || historicalGardens));
            if(!engaged(i)){
                metabolism(i);
                if(ecology() && adult(i) && !reserved[i] && !people[i].collapse && time%2==0) gatherNearby(i);
            }
        }
        // Both partners must clear emergencies before either advances shared work.
        DecisionFlags deadline(size());
        for(int i=0;i<size();++i) deadline[i]=people[i].rescue==1 && !engaged(i);
        DecisionFlags recovering(size());
        for(int i=0;i<size();i++) recovering[i]=!member(i)||engaged(i)||emergency(i);
        if(localTurn) for(int i=0;i<size();++i){
            if(reserved[i] || (people[i].partner>=0 && reserved[people[i].partner]))
                recovering[i]=true;
        }
        advanceDoors(recovering);
        if(!replayBeforeFire) for(int i=0;i<size();++i)
            if((member(i) || people[i].deathCause) && people[i].project.fire.active()) fireResponse(i,recovering);
        for(int i=0;i<size();++i){
            if(!member(i) || adult(i) || (recovering[i] && !people[i].collapse)) continue;
            reviewDependent(i,recovering);
        }
        if(fireside) advanceTrips(recovering);
        dispatchPlan();
        if(!discussion && !replayBeforeDuties){
            dispatchSupport(recovering);
            dispatchHouseholds(recovering);
        }
        // A rescuer can still intervene on the final second. Resolve the
        // deadline only after all caregiver actions have committed.
        for(int i=0;i<size();++i) if(deadline[i] && member(i) && criticalCondition(i))
            die(i,criticalCondition(i));
        if(!discussion && !replayBeforeNames){
            for(auto& home:agreements) if(home.kind==SharedHome) discussNames(home);
            for(auto& talk:nameTalks) if(talk.child) discussNames(*fact(talk.home),talk.child);
        }
        if(fireside && !discussion){
            wildlifeStep(&recovering);
            if(!localTurn && tactical()){
                resolveStockStrain();
                return;
            }
        }
        if(localTurn){
            if(!encounterIntact()) interruptEncounter();
            else if(helper>=0 && !helperAvailable()){
                helper=-1;
                assistance.clear();
            }
        }
        for(int i=0;i<size();i++){
            auto& p=people[i];
            if(!adult(i) || recovering[i] || p.collapse) continue;
            bool assigned=scheduled(i);
            if(assigned && p.task==Think && !urgent(p)) continue;
            // Metabolism can lower reserves after the scheduler selected the witness.
            bool continuing=deferred[i] && controlled[i] && !waiting[i] && !fallback[i] && !lowReserves(p);
            if(!assigned && !continuing && reconsider(i)){
                if(controlled[i] && !fallback[i]) continue;
                warned[i]=time+30;
                note(i,"low reserves / stopping work");
                release(i);
                p.task=p.tired>=std::max(p.thirst,p.hunger)?Rest:p.thirst>=p.hunger?Drink:Eat;
            }
            bool occupied=live(i);
            if(!controlled[i] && !legacy && p.work>=180 && p.guest>=0 && time%40==0 &&
               p.pos.distance(people[p.guest].pos)<4 && people[p.guest].ties[i].breach &&
               p.forgive>.5) interact(p.guest,i,Sorry);
            if(occupied || mourn(i)) continue;
            if(p.partner>=0 && p.source<0) continue;
            if(!assigned && gardenRoutine(i) && tendGarden(i)) continue;
            if(p.task==Think && controlled[i] && !waiting[i] && !fallback[i] &&
               (boundary(i) || ((discussion || localTurn) && !urgent(p)))) continue;
            if(p.task==Think && (waiting[i] || awaitingAnswer(i)) && !urgent(p)) continue;
            if(p.task==Think){
                if(controlled[i] && urgent(p)){
                    p.task=p.thirst>=.96 && p.thirst>=p.hunger?Drink:p.hunger>=.96?Eat:Rest;
                } else plan(i);
                if(p.job.type<0) switch(p.task){
                    case Drink: p.reason="Thirst / nearest spring"; break;
                    case Eat:
                        if(fishingSite(p)>=0) p.reason="Hunger / shore fishing";
                        else p.reason=nearbyFruit(p)>=0?"Hunger / ripe fruit":"Hunger / berries";
                        break;
                    case Sleep: if(!warming(p)) p.reason="Recover under roof"; break;
                    case Study: break;
                    case Build: p.reason=p.guest>=0?"Finish promised bed":"Finish dry place"; break;
                    case Rest: if(!warming(p)) p.reason="Fatigue"; break;
                    case Walk: if(!returningWithOre(i)) p.reason="Searching for timber"; break;
                    default: p.reason="Need cover / collect wood"; break;
                }
                decision(i,fallback[i]?"Fallback":controlled[i]?"Emergency":"Rules",p.reason);
                if(p.job.type>=0) continue;
            }
            double speed=walkingSpeed(p,p.pos);
            auto arrive=[&](Point goal){return navigate(p,goal,speed);};
            switch(p.task){
            case Walk:
                if(flooded(destination[i]) || arrive(destination[i]) ||
                   (!historicalTreaties && p.knowsSeam(silverSeam()) && destination[i].distance(silverSite())<.01 &&
                    p.pos.distance(silverSite())<=SilverReach)) p.task=Think;
                break;
            case Drink:
                if(trackSupplies()){
                    ++p.supplies.work;
                    if(p.water){
                        p.consumeWater(p.takeStock(Good::Water,1).drinks.first());
                        p.task=Think;
                        note(i,"drank from bucket");
                    }else if(arrive(resources[0])) drinkAtSource(i);
                    break;
                }
                if(p.water){
                    p.takeStock(Good::Water,1);
                    p.thirst=0;
                    p.task=Think;
                    note(i,"drank from bucket");
                } else if(arrive(resources[0])){
                    ++p.riverTrips;
                    p.water=p.skills[Bucket]?2-p.carriedStock(Good::Water):0;
                    p.thirst=0;
                    p.task=Think;
                    note(i,"drank");
                }
                break;
            case Eat:
                if(trackSupplies()) ++p.supplies.work;
                if(p.provisions){
                    bool old=p.stale(time);
                    p.eatStored(time);
                    p.task=Think;
                    note(i,(p.historicalMeals?p.stale(time):old)?"ate stale food / half nourishment":"ate stored food");
                } else if(int bank=fishingSite(p);bank>=0){
                    if(arrive(fishingBank(bank))) castLine(i,bank);
                } else if(int stand=nearbyFruit(p);stand>=0){
                    if(arrive(trees[stand].pos)) gatherNearby(i);
                } else if(arrive(resources[1])){
                    if(ecology()){
                        auto& crop=harvest[Berries];
                        if(waitForSupply(p,Eat,crop.units) || !crop.take(time,productSpec(Berries).interval)){
                            if(p.thirst>.7 && p.known[0] && (replayBeforeMortality || p.hunger<.96 || p.thirst>=p.hunger)){
                                p.task=Drink;
                                p.reason="Thirst / waiting for fruit";
                            }
                            break;
                        }
                        ++stockRevision;
                        if(trackSupplies()) pickBerries(p,crop);
                        else {
                            int stored=p.provisions;
                            if(crop.units || p.historicalFood) p.gatherFood(time,productSpecies(Berries));
                            p.provisions=stored+std::min(crop.units,p.provisions-stored);
                            crop.units-=p.provisions-stored;
                        }
                    }else p.gatherFood(time,productSpecies(Berries));
                    if(!trackSupplies() || p.historicalMeals) p.hunger=0;
                    p.task=Think;
                    note(i,"ate berries");
                }
                break;
            case Rest: recover(i,speed); break;
            case Sleep:
                if(!replayBeforeRestoration && evacuate(i,speed)) break;
                if(place(i)<0){
                    p.task=Think;
                    break;
                }
                if(auto& room=people[place(i)]; usesDoor(i,place(i))?approachingDoor(i,place(i),speed):
                   arrive(room.project.claimed()?room.project.entry(room.sleepSite(i)):room.site)){
                    p.tired=std::max(0.,p.tired-sleepRecovery(i,place(i)));
                    if(p.tired<.16) p.sleptWell=true;
                }
                if(!legacy && p.tired<.16 && !warming(p) && (!p.localRain || p.cold<.3) && time%20==0) p.task=Think;
                if(p.thirst>.72||p.hunger>.75){
                    p.task=p.thirst>.72?Drink:Eat;
                    if(!replayBeforeMortality && rain() && p.thirst>.5 && p.known[0] && !p.provisions &&
                       p.pos.distance(resources[0])<p.pos.distance(resources[1])) p.task=Drink;
                    // Exhaustion can interrupt a trip close to a full berry
                    // stand. Finish the nearer urgent meal before leaving.
                    if(!replayBeforeMortality && p.hunger>.75 && p.hunger>p.thirst &&
                       (p.provisions || (p.known[1] && p.pos.distance(resources[1])<p.pos.distance(resources[0]))))
                        p.task=Eat;
                    p.reason=p.task==Drink?"Thirst interrupted sleep":"Hunger interrupted sleep";
                    decision(i,"Emergency",p.reason);
                }
                break;
            case Gather:
            case Lift:{
                auto& tree=trees[p.source];
                if(!canAlterProject(i)){release(i);break;}
                bool ready=walkHaul(p,tree.pos,speed,p.journey.outbound);
                if(p.partner>=0){
                    auto& q=people[p.partner];
                    if(!navigate(q,tree.pos,speed)||!ready) break;
                    q.task=p.task=Carry;
                    p.load=3;
                } else {
                    if(!ready) break;
                    p.load=haulUnits(p,tree);
                    p.task=Deliver;
                    tree.owner=-1;
                    p.source=-1;
                }
                p.cargo=tree.species;
                extract(tree,p.load,p);
                if(!legacy && haulFailed(i)) break;
                if(p.load==2 && p.stock()<=4 && p.skills[StoneAxe]) stoneJob(i,History::Logs,p.load);
                note(i,p.load==3?"lifted pole":p.load==2?"cut two logs":"picked branch");
                break;
            }
            case Deliver:
            case Carry:{
                if(!canAlterProject(i)){release(i);break;}
                Point pile=p.project.claimed()?p.project.pile(p.site):p.site;
                bool done=walkHaul(p,pile,speed*returnPace(p.partner>=0),p.journey.inbound);
                if(p.partner>=0){
                    auto& q=people[p.partner];
                    if(fireside){
                        if(!navigate(q,p.project.claimed()?p.project.local(p.site,3.8,.85):p.site,speed*.9)) break;
                    } else q.pos=p.pos;
                    if(!done) break;
                    q.task=Think;
                    q.helped=i;
                    q.reason="Earn dry bed";
                    q.helpedAt=time;
                    q.memory++;
                    q.trust=std::min(1.,q.trust+.15);
                    interact(i,p.partner,Kept);
                    closePromise(i,1);
                    p.partner=q.partner=-1;
                    trees[p.source].owner=-1;
                    p.source=-1;
                    pairs++;
                }
                if(done){
                    if(p.journey.started>=0 && p.journey.finished<0){
                        p.journey.finished=time;
                        p.journey.units=p.load;
                        p.journey.delivered=p.load;
                    }
                    for(int n=0;n<p.load;++n) p.boards()[p.stock()+n]=p.cargo;
                    if(p.extending()) p.project.extension.wood+=p.load;
                    else p.wood+=p.load;
                    p.cargo=Unsorted;
                    if(p.project.claimed()){
                        p.project.lastChange=time;
                        ++p.project.trips;
                        if(p.stock()==p.load) logEvent(i,Shelter,"First load stacked beside the entrance");
                    }
                    p.clues.set(Timber);
                    p.memory++;
                    note(i,p.load==3?"pole delivered together":"branch delivered");
                    p.load=0;
                    p.task=Think;
                }
                break;
            }
            case Build:
                if(!canAlterProject(i) || !ready(p)){p.task=Think;break;}
                if(arrive(p.project.claimed()?p.project.entry(p.workSite()):p.site)) advanceBuild(i);
                break;
            default: break;
            }
        }
        resolveStockStrain();
        finishPlan();
        if(history.bronzeAt>=0) reviewAge();
    }
};
}
using Clearing::Storm;
