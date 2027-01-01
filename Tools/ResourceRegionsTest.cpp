#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <set>

#include <cstdio>
#include <map>

using namespace Clearing;

using Region=Storm::ResourceRegion;
using Distances=std::array<int,3>;
static bool distinct(const std::map<Region,Distances>& access){
    std::set<Distances> profiles;
    for(auto region:{Region::Pass,Region::Valley,Region::Desert,Region::Swamp}){
        auto it=access.find(region);
        if(it==access.end()) return false;
        profiles.insert(it->second);
    }
    return profiles.size()==4;
}

static bool lowGround(const Storm& world,Point pos){
    for(Point axis:std::array<Point,2>{{{24,0},{0,24}}}){
        double shoulder=std::min(world.relief(pos.x+axis.x,pos.y+axis.y),
                                 world.relief(pos.x-axis.x,pos.y-axis.y));
        if(shoulder>world.relief(pos.x,pos.y)+12) return true;
    }
    return false;
}

static void survey(const Storm& world){
    const auto camp=world.people[0].pos;
    std::map<Region,Point> approaches;
    std::vector<Point> food,animals,ore;
    std::set<int> forage,wildlife,minerals;
    int seenAnimals=0,seenOre=0,seenFood=0,seenBanks=0;
    for(int y=-8;y<=7;++y) for(int x=-8;x<=7;++x){
        auto chunk=world.resourceChunk(x,y);
        assert(chunk==world.resourceChunk(x,y));
        assert(chunk.traversable && world.reachable(chunk.approach));
        assert(world.inResourceChunk(chunk.approach,x,y));
        assert(world.resourceRegion(chunk.approach)==chunk.region);
        auto it=approaches.find(chunk.region);
        if(it==approaches.end() || camp.distance(chunk.approach)<camp.distance(it->second))
            approaches[chunk.region]=chunk.approach;
        for(int k:chunk.plants)
            if(k!=Reeds && world.harvest[k].units>0) food.push_back(world.productSite(k));
        for(int k:chunk.animals) animals.push_back(world.beasts[k].pos);
        for(int k:chunk.veins) if(world.deposits[k].units>0) ore.push_back(world.deposits[k].pos);
        forage.insert(chunk.forage);
        wildlife.insert(chunk.wildlife);
        minerals.insert(chunk.minerals);
        seenAnimals+=chunk.wildlife;
        seenOre+=chunk.minerals;
        seenFood+=chunk.forage;
        seenBanks+=chunk.riverBanks;
    }
    // Straight-line metres from the closest approach to real, stocked sites.
    std::map<Region,Distances> access;
    for(auto [region,pos]:approaches){
        Storm scout=world;
        scout.people[0].pos=pos;
        std::string local=std::string("Local terrain: ")+world.landscape(region);
        assert(scout.viewData(0).find(local)!=std::string::npos);
        auto nearest=[&](const std::vector<Point>& sites){
            double distance=2000;
            for(Point site:sites) if(world.reachable(site)) distance=std::min(distance,pos.distance(site));
            assert(distance<2000);
            return int(std::round(distance));
        };
        auto& metres=access[region];
        metres={nearest(food),nearest(animals),nearest(ore)};
        std::fprintf(stderr,"%s (%.0f,%.0f) metres from camp %.0f, forage %d, wildlife %d, ore %d\n",
                     world.landscape(region),pos.x,pos.y,camp.distance(pos),metres[0],metres[1],metres[2]);
    }
    assert(distinct(access));
    for(auto& entry:access) entry.second={10,10,10};
    access[Region::Woodland]={1,2,3};
    assert(!distinct(access));
    assert(lowGround(world,approaches.at(Region::Pass)));
    assert(lowGround(world,approaches.at(Region::Valley)));
    assert(forage.size()>1 && wildlife.size()>1 && minerals.size()>1);
    assert(seenAnimals>0 && seenBanks>0);
    assert(seenOre==world.deposits[0].units+world.deposits[1].units);
    assert(seenFood==world.harvest[Berries].units+world.harvest[Herbs].units+world.harvest[Fungi].units);
}

static void checkSeam(const Storm& world){
    auto visible=world.knownDeposits(0,0,0);
    assert(visible.size()==1 && visible.front().kind==Inventory::Good::Copper);
    assert(visible.front().units==0);
    assert(world.knownDeposits(1,0,0).empty());
    assert(world.knownDeposits(0,-1,0).empty());
    assert(world.resourceChunk(0,0).minerals==0);
    assert(world.resourceChunk(-1,0).minerals==world.deposits[1].units);
}

static bool offersTin(const Storm& world,int actor){
    for(auto& choice:world.menu(actor)) if(choice.action=="mine-tin") return true;
    return false;
}

static int remoteTin(const Storm& world){
    auto known=world.knownDeposits(0,-1,0);
    return known.empty()?-1:known.front().units;
}

static void checkPrivateMining(){
    Storm world(97,false,8);
    world.settle();
    world.turns=0;
    Storm loaded;
    assert(loaded.restore(world.snapshot(38)));
    assert(loaded.deposits[1].units==world.deposits[1].units);
    assert(loaded.people[0].seams.none() && loaded.knownDeposits(0,-1,0).empty());

    world.time=2;
    auto& seam=world.deposits[1];
    // Account for earlier extraction in other packs. Mine the final unit through the job.
    for(int i=3;seam.units>1;++i){
        assert(i<world.size());
        int count=std::min(3,seam.units-1);
        world.people[i].receiveStock({seam.kind,count});
        seam.units-=count;
    }
    for(int i:{0,1,2}){
        auto& p=world.people[i];
        p.hunger=p.thirst=p.tired=0;
        p.discover(Pack);
        p.discover(StoneAxe);
        p.pos=i==2?Point{-350,-350}:seam.pos;
        world.observe(p);
        assert(world.boundary(i) && world.metalWorker(i));
        assert(p.seams[1]==(i!=2) && offersTin(world,i)==(i!=2));
    }
    auto visible=world.knownDeposits(0,-1,0);
    assert(visible.size()==1 && visible.front().units==1);
    world.people[0].pos={-350,-350};
    world.observe(world.people[0]);
    assert(!world.sees(world.people[0],seam.pos));
    int remembered=remoteTin(world);
    assert(world.knownDeposits(0,-1,0).empty());
    bool offered=offersTin(world,0);
    assert(world.mineOre(1,1));
    for(int tick=0;tick<Storm::metalSeconds(Storm::MineTin);++tick)
        assert(world.advanceMetal(1));
    assert(world.people[1].job.type<0 && world.people[1].tin==1 && seam.units==0);
    world.time=90;
    world.growPlants();
    assert(world.resourceChunk(-1,0).minerals==0);
    assert(loaded.restore(world.snapshot()));
    assert(loaded.snapshot()==world.snapshot());
    bool privateStock=true;
    for(Storm* state:{&world,&loaded}){
        auto& scout=state->people[0];
        assert(scout.seams[1] && !state->sees(scout,state->deposits[1].pos));
        assert(state->people[1].tin==1 && state->deposits[1].units==0);
        auto mined=state->knownDeposits(1,-1,0);
        assert(mined.size()==1 && mined.front().units==0 && !offersTin(*state,1));
        assert(!state->people[2].seams[1] && state->knownDeposits(2,-1,0).empty());
        assert(state->boundary(2) && state->metalWorker(2) && !offersTin(*state,2));
        int remote=remoteTin(*state);
        std::fprintf(stderr,"%s distant tin units %d -> %d, mine-tin offered %d -> %d\n",
                     state==&world?"after mining":"after reload",remembered,remote,offered,offersTin(*state,0));
        assert(state->knownDeposits(0,-1,0).empty());
        if(remote!=remembered) privateStock=false;
        scout.pos=state->deposits[1].pos;
        state->observe(scout);
        assert(state->sees(scout,state->deposits[1].pos));
        auto revisited=state->knownDeposits(0,-1,0);
        assert(revisited.size()==1 && revisited.front().units==0 && !offersTin(*state,0));
    }
    assert(privateStock && "Distant mining changed the discoverer's observed quantity");
}

static void checkOpeningRegions(unsigned seed){
    std::fprintf(stderr,"Generation 3 resource survey, seed %u\n",seed);
    Storm camp(seed,false,8,Forest,false,3);
    camp.settle();
    assert(camp.terrainVersion==3);
    const auto opening=camp.snapshot();
    survey(camp);
    assert(camp.snapshot()==opening);

    Storm loaded;
    assert(loaded.restore(opening));
    assert(loaded.seed==seed && loaded.terrainVersion==3);
    survey(loaded);
    assert(loaded.snapshot()==opening);

    // The full survey must not grant a resident remote access to a seam.
    auto& scout=loaded.people[0];
    const auto& tin=loaded.deposits[1];
    const int x=Storm::resourceCell(tin.pos.x),y=Storm::resourceCell(tin.pos.y);
    assert(!scout.seams[1] && loaded.knownDeposits(0,x,y).empty());
    loaded.time=2; // The opening survey records landmarks only.
    scout.pos=tin.pos;
    loaded.observe(scout);
    auto visible=loaded.knownDeposits(0,x,y);
    assert(visible.size()==1 && visible.front().kind==tin.kind && visible.front().units==tin.units);
    scout.pos={-350,-350};
    loaded.observe(scout);
    assert(scout.seams[1] && !loaded.sees(scout,tin.pos));
    assert(loaded.knownDeposits(0,x,y).empty());
}

static void checkHaulChoice(){
    Storm world(731,false,8,Forest,false,3);
    world.settle(2);
    auto& p=world.people[0];
    p.pos=p.site={-14,-12};
    world.facing[0]=3.14159265359;
    p.discovered.clear();
    p.discoveredMask.assign(world.trees.size(),false);
    for(int k:{0,1}){
        world.trees[k].pos={-24.-2*k,-12.+2*k};
        world.trees[k].stock=k+1;
    }
    assert(world.nearestWood(0)==-1);
    p.discovered={0,1};
    p.discoveredMask[0]=p.discoveredMask[1]=true;
    p.skills.reset(StoneAxe);
    assert(world.nearestWood(0)==0);
    p.discover(StoneAxe);
    assert(world.haulUnits(p,world.trees[1])==2);
    assert(world.nearestWood(0)==1 && "Two logs in one round trip beat two shorter walks");
    p.wood=5;
    assert(world.nearestWood(0)==0);
    world.facing[0]=0;
    int remembered=world.knownNode(0,1);
    assert(remembered==0 && !world.visibleStock(p,0));
    world.trees[0].stock=0;
    assert(world.knownNode(0,1)==remembered);
}

static int tripsForTwoLogs(bool axe){
    Storm world(1,false,1,Forest,false,3);
    world.settle();
    world.turns=0;
    world.beasts.clear();
    auto& p=world.people[0];
    p.thirst=p.hunger=p.tired=0;
    if(axe) p.discover(StoneAxe);
    else p.skills.reset(StoneAxe);
    auto& stand=world.trees[0];
    for(auto& tree:world.trees) tree.pos={36,40};
    world.woodland.clear();
    stand={{10,0},2,-1,Oak,0};
    p.pos={1,1};
    world.facing[0]=0;
    p.discovered={0};
    p.discoveredMask[0]=true;
    world.observe(p);
    while(p.wood<2){
        world.facing[0]=atan2(stand.pos.y-p.pos.y,stand.pos.x-p.pos.x);
        assert(world.reserveDelivery(0,0));
        p.task=Gather;
        int started=world.time;
        while(p.journey.finished<0 && world.time-started<150) world.step();
        assert(p.journey.delivered==(axe?2:1));
    }
    assert(!stand.stock);
    return p.project.trips;
}

static void checkValleyWalk(){
    Storm world(731,false,8,Forest,false,3);
    world.settle(2);
    auto& p=world.people[0];
    Point origin{-112,177},goal{5,185},valley{-53.5,166};
    world.resources[0]=valley;
    p.known.reset();
    p.pos=origin;
    auto climb=world.timberLeg(p,origin,goal,1.);
    assert(climb.via==-1 && climb.seconds<200);
    assert(world.resourceRegion(valley)==Region::Valley);
    p.pos=valley;
    world.observe(p);
    p.pos=origin;
    auto descent=world.timberLeg(p,origin,goal,1.);
    assert(descent.via==0 && descent.metres>climb.metres && descent.seconds<climb.seconds);
    world.people[1].known.reset();
    assert(world.timberLeg(world.people[1],origin,goal,1.).via==-1);
    auto elapsed=[&](Storm::TimberLeg route){
        p.pos=origin;
        p.task=Gather;
        world.crowds[0]={};
        for(int tick=1;tick<=300;++tick){
            world.time=tick;
            world.tickStart[0]=p.pos;
            if(world.walkHaul(p,goal,world.walkingSpeed(p,p.pos),route.via)) return tick;
        }
        return -1;
    };
    int uphill=elapsed(climb),throughValley=elapsed(descent);
    std::fprintf(stderr,"Timber climb %.1fm %ds, valley %.1fm %ds\n",climb.metres,uphill,descent.metres,throughValley);
    assert(throughValley>0 && throughValley<uphill);
}
static void groundLayers(Storm& world){
    using Layer=Storm::GroundLayer;
    world.explored.reset();
    assert(!world.surveyGround({},0));
    world.explored.set();
    auto seam=world.deposits[0].pos;
    world.people[0].pos=seam;
    world.people[0].seams.reset();
    world.people[1].seams.set();
    auto before=world.snapshot();
    assert(world.surveyGround(seam,0)->ore==-1);
    assert(world.snapshot()==before);
    world.people[0].seams.set(0);
    assert(world.surveyGround(seam,0)->ore==world.deposits[0].units);
    world.people[0].pos={-400,-400};
    assert(world.surveyGround(seam,0)->ore==-1);
    before=world.snapshot();
    double wet=0,dry=1;
    bool blocked=false;
    for(int x=-100;x<=100;x+=4){
        for(double y:{world.channel(x),-70.}){
            Point pos{double(x),y};
            auto g=world.assessGround(pos);
            auto local=world.climateAt(pos);
            auto sample=world.surveyGround(pos,0);
            assert(sample && sample->land.temperature==local.air);
            assert(sample->water==local.moisture(g) && sample->land.fertility==g.fertility);
            assert(sample->land.drainage==g.drainage && sample->land.soilType()==g.soilType());
            assert(sample->biome==world.region(pos) && sample->land.suitability==g.suitability);
            assert(bool(sample->land.restriction())==!g.supports(true));
            blocked|=!g.supports(true);
            wet=std::max(wet,sample->water);
            dry=std::min(dry,sample->water);
            auto layer=Layer::Off;
            for(int j=0;j<7;++j){
                layer=Storm::nextLayer(layer);
                assert(layer!=Layer::Off && (layer==Layer::Territory?!world.regionClaim(Storm::resourceCell(pos.x),Storm::resourceCell(pos.y)).status().empty():!sample->label(layer).empty()));
            }
            assert(Storm::nextLayer(layer)==Layer::Off);
        }
    }
    assert(blocked && wet-dry>.3 && world.snapshot()==before);
}
static void compareTransport(){
    Storm world(731,false,8,Forest,false,3);
    world.settle(2);
    auto& p=world.people[0];
    Point origin{-112,155},goal{5,163};
    p.known.reset();
    const auto saved=world.snapshot();
    Storm::HaulAccess access;
    auto quote=[&](int load){return world.compareHaul(p,origin,goal,load,access);};
    assert(!quote(12).cart.units);
    access.wheel=access.cart=true;
    assert(!quote(12).cart.units);
    access.draftHorse=true;
    access.wheel=false;
    assert(!quote(12).cart.units);
    access.wheel=true;
    access.cart=false;
    assert(!quote(12).cart.units);
    access.cart=true;
    assert(!quote(0).walk.units);
    auto trail=quote(12);
    auto empty=world.timberLeg(p,origin,goal,1.);
    auto loaded=world.timberLeg(p,goal,origin,world.returnPace(false));
    assert(trail.walk.seconds==12*(std::ceil(empty.seconds)+std::ceil(loaded.seconds)));
    assert(trail.walk.trips==12 && trail.cart.trips==2 && quote(7).cart.trips==2);
    assert(trail.cart.units==12 && trail.cart.trips<trail.walk.trips && trail.useCart);
    assert(!quote(1).useCart);
    access.road=true;
    auto road=quote(12);
    assert(road.cart.seconds<trail.cart.seconds && road.cart.upkeep>trail.cart.upkeep);
    assert(!quote(1).useCart && road.useCart);
    // Same displacement and equipment on the steep climb from checkValleyWalk.
    auto climb=world.compareHaul(p,{-112,177},{5,185},12,access);
    assert(climb.walk.units==12 && !climb.cart.units);
    assert(!world.compareHaul(p,origin,{501,185},12,access).cart.units);
    assert(world.snapshot()==saved);
    std::fprintf(stderr,"12 units: walk %d trips %llds, cart %d trips %llds + %llds upkeep, road %llds + %llds upkeep\n",
        trail.walk.trips,trail.walk.seconds,trail.cart.trips,trail.cart.seconds,trail.cart.upkeep,
        road.cart.seconds,road.cart.upkeep);
}
static void testOrchard(Storm world,int stand){
    auto& tree=world.trees[stand];
    auto& spec=plantSpec(tree.fruit);
    int ripe=-1;
    for(int q=0;q<4;++q){
        world.time=5+q*Storm::yearSeconds/4;
        tree.crop={0,1};
        world.growPlants();
        bool eligible=(spec.seasonMask&(1<<q))!=0;
        assert(tree.crop.units==(eligible?spec.flush:0));
        if(!eligible){
            auto& scout=world.people[0];
            scout.pos=tree.pos;
            world.observe(scout);
            tree.crop={spec.capacity,0};
            world.gatherNearby(0);
            assert(tree.crop.units==spec.capacity && scout.lots.empty());
        }
        if(eligible) ripe=world.time;
    }
    assert(ripe>=0);
    world.time=ripe;
    tree.crop={spec.capacity,0};
    auto& actor=world.people[0];
    actor.pos=tree.pos;
    actor.hunger=.2;
    assert(!world.people[1].discoveredMask[stand] || world.people[1].pos.distance(tree.pos)<Storm::sightRange);
    world.observe(actor);
    int stock=tree.stock;
    assert(actor.discoveredMask[stand]);
    if(tree.fruit==PlantSpecies::Mango){
        // A visible local meal must outrank rest even far from camp.
        auto scout=world;
        auto& hungry=scout.people[0];
        hungry.hunger=.93;
        hungry.tired=hungry.thirst=0;
        hungry.known.reset(1);
        assert(scout.nearbyFruit(hungry)==stand);
        scout.plan(0);
        assert(hungry.task==Eat);
    }
    world.gatherNearby(0);
    assert(tree.stock==stock && tree.crop.units==spec.capacity-1);
    assert(actor.lots.size()==1 && actor.lots.front().plant==tree.fruit);
    Storm loaded;
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    if(tree.fruit==PlantSpecies::Banana){
        assert(!tree.stock && tree.standing());
        return;
    }
    world.extract(tree,tree.stock,actor);
    assert(!tree.crop.units && !tree.crop.ready);
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    for(int dt=5;dt<=Storm::yearSeconds;dt+=5){
        loaded.time=ripe+dt;
        loaded.growPlants();
        assert(!loaded.trees[stand].crop.units);
    }
}

static void checkRegionalSeeds(){
    for(unsigned key=1;key<=32;++key) for(auto zone:{Forest,Ridge,Marsh}){
        Storm s(key,false,8,zone,false,Storm::ContinentalTerrain);
        s.settle();
        if(!s.regionalYields || !s.validYields()){
            std::fprintf(stderr,"Incomplete regional placement seed %u biome %d\n",key,int(zone));
            assert(false);
        }
        for(auto& site:Storm::outcrops){
            bool present=false;
            for(auto& b:s.beasts) if(s.region(b.pos)==site.zone && b.kind==site.animal) present=true;
            assert(present);
        }
        Storm loaded;
        assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    }
}

static void checkRegionalYields(){
    checkRegionalSeeds();
    Storm world(731,false,8,Forest,false,Storm::ContinentalTerrain);
    world.settle();
    for(auto name:{"Apple","Plum","Coconut","Banana","Mango"}){
        bool registered=false;
        for(auto& plant:plantKinds) registered|=std::string(plant.name)==name;
        assert(registered && "Missing named fruit in the shared catalogue");
    }
    for(auto climate:{Forest,Tropical,Tundra}){
        bool fauna=false,ore=false;
        for(auto& animal:world.beasts) fauna|=world.region(animal.pos)==climate;
        for(auto& vein:world.deposits) ore|=world.region(vein.pos)==climate && vein.units>0;
        assert(fauna && ore);
    }
    std::set<PlantSpecies> named;
    for(int stand=0;stand<90;++stand){
        auto& tree=world.trees[stand];
        if(tree.fruit==PlantSpecies::Unknown) continue;
        assert(world.dryTreeSite(tree.pos));
        auto climate=world.region(tree.pos);
        assert(climate==(tree.fruit>=PlantSpecies::Coconut?Tropical:Forest));
        if(tree.fruit==PlantSpecies::Plum) assert(tree.pos.distance(world.people[0].pos)<32);
        auto chunk=world.resourceChunk(Storm::resourceCell(tree.pos.x),Storm::resourceCell(tree.pos.y));
        assert(std::count(chunk.stands.begin(),chunk.stands.end(),stand)==1);
        assert(chunk.forage>=tree.crop.units);
        assert(named.insert(tree.fruit).second);
        testOrchard(world,stand);
    }
    assert(named.size()==5);
    for(int index:{2,3}){
        auto& vein=world.deposits[index];
        assert(world.region(vein.pos)==(index==2?Tropical:Tundra));
        assert(vein.kind==(index==2?Inventory::Good::Copper:Inventory::Good::Tin));
        auto& actor=world.people[0];
        actor.pos=vein.pos;
        world.time=2;
        world.observe(actor);
        assert(world.knowsSeam(actor,index) && !world.knowsSeam(world.people[1],index));
        actor.tool=true;
        actor.hunger=actor.thirst=actor.tired=0;
        world.turns=0;
        int before=vein.units;
        assert(world.mineOre(0,index));
        Storm pending;
        assert(pending.restore(world.snapshot()));
        for(int t=0;t<3;++t){
            assert(world.advanceMetal(0));
            assert(pending.advanceMetal(0));
        }
        assert(vein.units==before-1 && actor.carriedStock(vein.kind)==1);
        assert(pending.snapshot()==world.snapshot());
        assert(pending.restore(world.snapshot()));
    }
}
int main(){
    checkHaulChoice();
    assert(tripsForTwoLogs(false)==2);
    assert(tripsForTwoLogs(true)==1);
    checkValleyWalk();
    compareTransport();
    Storm world(97,false,2);
    world.settle();
    for(int edge:{-9,8}){
        assert(world.resourceChunk(edge,0)==Storm::ResourceChunk{});
        assert(world.resourceChunk(0,edge)==Storm::ResourceChunk{});
    }
    auto before=world.snapshot();
    survey(world);
    assert(world.snapshot()==before);

    // Keep every unit in the ledger. A save with missing copper must fail.
    world.deposits[0].units=0;
    world.people[0].seams.reset();
    world.people[0].seams.set(0);
    world.people[1].seams.reset();
    assert(!world.sees(world.people[0],world.deposits[0].pos));
    assert(world.knownDeposits(0,0,0).empty());
    world.people[0].pos=world.deposits[0].pos;
    world.observe(world.people[0]);
    assert(world.sees(world.people[0],world.deposits[0].pos));
    checkSeam(world);
    Storm loaded;
    assert(!loaded.restore(world.snapshot()));

    Storm camp(97,false,30);
    camp.settle();
    camp.time=2;
    auto& seam=camp.deposits[0];
    camp.people[0].seams.reset();
    camp.people[0].tool=true;
    camp.people[0].pos={-350,-350};
    camp.observe(camp.people[0]);
    assert(camp.knownDeposits(0,0,0).empty());
    assert(!camp.metalInputs(camp.people[0],Storm::MineCopper));
    camp.people[0].pos=seam.pos;
    camp.observe(camp.people[0]);
    assert(camp.people[0].seams[0]);
    assert(camp.metalInputs(camp.people[0],Storm::MineCopper));
    auto discovered=camp.knownDeposits(0,0,0);
    assert(discovered.size()==1 && discovered.front().units==seam.units);
    for(auto& person:camp.people){
        int count=std::min(seam.units,4);
        person.receiveStock({seam.kind,count});
        seam.units-=count;
    }
    camp.people[0].seams.reset(1);
    camp.people[1].seams.reset();
    checkSeam(camp);
    assert(loaded.restore(camp.snapshot()));
    assert(loaded.deposits[0].units==0 && loaded.people[0].seams[0] && loaded.people[1].seams.none());
    assert(!loaded.metalInputs(loaded.people[0],Storm::MineCopper));
    survey(loaded);
    checkSeam(loaded);
    assert(loaded.snapshot()==camp.snapshot());
    groundLayers(loaded);
    checkPrivateMining();
    for(unsigned seed:{44u,473u,731u}) checkOpeningRegions(seed);
    for(unsigned seed:{44u,473u,731u}){
        Storm continent(seed,false,30,Forest,false,Storm::ContinentalTerrain);
        continent.settle();
        if(!continent.withinMap({-2048,0}) || !continent.withinMap({0,2047.99})){
            std::fputs("Continental world ends before the outer 64 m chunks\n",stderr);
            return 1;
        }
        assert(!continent.withinMap({2048,0}) && !continent.withinMap({0,-2048.01}));
        for(double edge:{-2048.,2047.99}){
            for(double axis:{-1900.,-512.,0.,512.,1900.}){
                assert(!continent.reachable({edge,axis}));
                assert(!continent.reachable({axis,edge}));
            }
        }
        // A sampler is disposable, and surveying the map cannot grant sight.
        auto& vein=continent.deposits[0];
        continent.people[0].pos=vein.pos;
        continent.time=2;
        continent.observe(continent.people[0]);
        for(auto& actor:continent.people){
            int units=std::min(vein.units,4);
            actor.receiveStock({vein.kind,units});
            vein.units-=units;
        }
        assert(!vein.units && continent.people[0].seams[0]);
        continent.people[1].seams.reset();
        auto original=continent.snapshot();
        std::map<int,Storm::ResourceChunk> strip;
        for(int x=-32;x<32;++x) strip[x]=continent.resourceChunk(x,-8);
        for(int x=31;x>=-32;--x) assert(strip[x]==continent.resourceChunk(x,-8));
        assert(continent.snapshot()==original);
        // Follow both springs to their common outlet. Re-enter each reach
        // from the opposite direction and check continuity at chunk edges.
        auto land=continent.terrain();
        for(bool feeder:{false,true}){
            const int last=feeder?Terrain::confluence:Terrain::mouth;
            auto sample=[&](double x){
                double y=feeder?land.tributary(x):land.channel(x);
                assert(land.riverDistance(x,y)<1.e-8);
                return continent.relief(x,y);
            };
            for(int x=Terrain::source;x<last;++x){
                assert(sample(x)>sample(x+1));
                if(x%Storm::chunkMetres==0){
                    double south=feeder?land.tributary(x):land.channel(x);
                    assert(fabs(continent.relief(x-.0001,south)-continent.relief(x+.0001,south))<.1);
                }
            }
            for(int x=last;x>Terrain::source;--x) assert(sample(x)<sample(x-1));
        }
        assert(land.tributary(Terrain::confluence)==land.channel(Terrain::confluence));
        assert(land.ocean(Terrain::mouth,land.channel(Terrain::mouth)));
        for(int degree=0;degree<360;++degree){
            double angle=degree*3.14159265359/180;
            bool sea=false;
            for(int d=0;d<=2048;d+=8){
                Point spot{d*cos(angle),d*sin(angle)};
                bool wet=land.ocean(spot.x,spot.y);
                assert(!sea || wet);
                if(wet) assert(!continent.reachable(spot));
                sea=wet;
            }
            assert(sea);
        }
        assert(continent.region({-900,1200})==Tropical);
        assert(continent.region({0,-1400})==Tundra);
        assert(continent.region({0,1400})==Desert);
        assert(continent.region({0,2040})==Ocean);
        assert(continent.region({1780,0})==Coast);
        assert(continent.region({0,0})==Forest);
        assert(continent.ambient({0,-1400})<continent.ambient({0,1400}));
        auto& walker=continent.people[0];
        auto camp=walker.site;
        walker.pos={1024,-512};
        assert(continent.reachable(walker.pos));
        continent.explore(walker.pos);
        assert(continent.revealed(walker.pos) && !continent.revealed({499,-499}));
        assert(!continent.revealed({-1024,-512}) && !continent.revealed({2048,-512}));
        assert(continent.surveyGround(walker.pos,0) && !continent.surveyGround({-1024,-512},0));
        Storm restored;
        assert(restored.restore(continent.snapshot()));
        assert(restored.people[0].site.distance(camp)==0 && restored.revealed(walker.pos));
        assert(restored.resourceChunk(0,0).minerals==0);
        assert(restored.knownDeposits(0,0,0).empty() && restored.knownDeposits(1,0,0).empty());
        auto remote=restored.people[0].pos;
        restored.people[0].pos=restored.deposits[0].pos;
        auto known=restored.knownDeposits(0,0,0);
        assert(known.size()==1 && !known[0].units && restored.people[1].seams.none());
        restored.people[0].pos=remote;
        const int resumeUntil=restored.time+20;
        for(int i=0;i<300 && restored.time<resumeUntil;++i){
            continent.step();
            restored.step();
        }
        assert(restored.time==resumeUntil);
        assert(restored.snapshot()==continent.snapshot());
    }
    checkRegionalYields();
}
