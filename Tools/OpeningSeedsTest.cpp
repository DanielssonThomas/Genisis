#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <numbers>
#include <tuple>
using namespace Clearing;

struct Opening {
    std::vector<double> terrain;
    std::vector<bool> lake;
    std::vector<std::tuple<double,double,Wood>> stands;
    std::vector<std::pair<double,double>> supplies;
    double waterDistance,foodDistance;
};

static Opening inspect(unsigned seed,Biome choice){
    Storm world(seed,false,8,choice,false,3);
    Storm previous(seed,false,8,choice,false,2);
    assert(world.terrainVersion==3 && world.ecology());
    assert(world.biome==choice && world.region({})==choice);
    assert(world.rng==previous.rng && world.trialsRng==previous.trialsRng);

    Opening result;
    for(int x=-32;x<=32;++x){
        result.terrain.push_back(world.channel(x));
        for(int y=-32;y<=32;++y){
            result.terrain.push_back(world.relief(x,y));
            result.lake.push_back(world.lakeBank({double(x),double(y)})<0);
        }
    }
    for(auto& tree:world.trees)
        if(tree.pos.distance({})<=32) result.stands.emplace_back(tree.pos.x,tree.pos.y,tree.species);
    assert(!result.stands.empty());
    for(auto node:world.resources) result.supplies.emplace_back(node.x,node.y);
    for(int kind=0;kind<ProductCount;++kind){
        auto site=world.productSite(kind);
        assert(world.reachable(site) && world.harvest[kind].units>0);
        result.supplies.emplace_back(site.x,site.y);
    }
    for(auto& person:world.people){
        assert(world.reachable(person.pos) && world.reachable(person.site));
        for(auto node:world.resources)
            assert(world.reachable(node) && person.pos.distance(node)<26);
        assert(std::any_of(world.trees.begin(),world.trees.end(),[&](const Tree& tree){
            return tree.stock>0 && world.reachable(tree.pos) && person.pos.distance(tree.pos)<26;
        }));
    }
    auto origin=world.people.front().pos;
    result.waterDistance=origin.distance(world.resources[0]);
    result.foodDistance=origin.distance(world.productSite(Berries));
    std::cout<<"seed "<<seed<<" biome "<<choice<<" water "<<result.waterDistance
             <<" berries "<<result.foodDistance<<" fallback "<<world.regeneration<<std::endl;
    return result;
}

static void checkpoint(Storm world,std::ostream* baseline=nullptr){
    auto opening=world.snapshot();
    assert(!opening.empty() && opening==world.snapshot(Storm::CurrentSchema));
    auto legacy=world.snapshot(45);
    Storm loaded;
    assert(!legacy.empty() && loaded.restore(legacy));
    assert(loaded.terrainVersion==world.terrainVersion && loaded.snapshot(45)==legacy);
    assert(loaded.restore(opening) && loaded.snapshot()==opening);
    assert(loaded.terrainVersion==world.terrainVersion);

    Replay tape;
    const wchar_t* path=L"Intermediate/OpeningSeedsReplay.txt";
    tape.begin(path,world);
    for(int tick=0;tick<32;++tick){
        tape.step(world);
        world.step();
        loaded.step();
    }
    assert(tape.finish(world));
    assert(loaded.snapshot()==world.snapshot());
    std::ifstream input(path,std::ios::binary);
    std::stringstream recording;
    recording<<input.rdbuf();
    assert(recording.str().starts_with("ClearingReplay 8 "));
    if(baseline) *baseline<<recording.str();
    Storm played;
    assert(Replay::play(recording,played) && played.snapshot()==world.snapshot());
}

static void compatibility(std::ostream* baseline){
    checkpoint(Storm(),baseline);
    for(unsigned seed:{44u,473u,731u}){
        Storm benchmark(seed,false,8);
        assert(benchmark.terrainVersion==2);
        for(int version:{0,1,2}){
            Storm old(seed,false,8,Forest,false,version);
            if(version==2) assert(benchmark.snapshot()==old.snapshot());
            checkpoint(old,baseline);
        }
    }
}

// Change just the terrain field in an otherwise valid archive. Locate it by
// comparing two supported tags so malformed inputs also reach the reader.
static void rejectTerrain(int schema,int version){
    Storm world(44,false,8,Forest,false,2);
    auto raw=world.snapshot(schema);
    world.terrainVersion=1;
    auto reference=world.snapshot(schema);
    assert(!raw.empty() && !reference.empty());
    auto field=std::mismatch(raw.begin(),raw.end(),reference.begin(),reference.end());
    assert(field.first!=raw.end() && field.second!=reference.end());
    assert(*field.first=='2' && *field.second=='1');
    raw.replace(size_t(field.first-raw.begin()),1,std::to_string(version));
    Storm live;
    auto before=live.snapshot();
    assert(!live.restore(raw) && live.snapshot()==before);
}

static void shoreline(){
    for(unsigned seed:{44u,473u,731u}) for(int version:{0,1,2,3}){
        Watershed map;
        map.seed=seed;
        map.terrainVersion=version;
        for(int i=0;i<96;++i){
            double t=i*std::numbers::pi/48;
            auto edge=map.lakeEdge(t);
            if(version==3){
                assert(std::abs(map.lakeBank(edge))<1e-10);
                assert(map.lakeBank(map.lakeEdge(t,.78))<0);
                assert(map.lakeBank(map.lakeEdge(t,1.08))>0);
            } else {
                // Old meshes stretched the ellipse after sampling the radius.
                // Their bank deliberately measured the angle before scaling x.
                double r=4.5+.46*sin(3*t)+.22*cos(7*t);
                assert(edge.distance({-21+cos(t)*r/.82,4+sin(t)*r})<1e-10);
                double angle=atan2(edge.y-4,edge.x+21);
                double bank=r-4.5-.46*sin(3*angle)-.22*cos(7*angle);
                assert(std::abs(map.lakeBank(edge)-bank)<1e-10);
            }
        }
    }
}

// Grove requires Unreal. Guard its wiring here and verify the rendered
// coordinates separately in the offline editor run.
static bool groveShoreline(){
    std::ifstream source("Source/Genisis/Grove.cpp"),header("Source/Genisis/Grove.h");
    assert(source && header);
    std::ostringstream files;
    files<<header.rdbuf()<<source.rdbuf();
    auto grove=files.str();
    auto start=grove.find("AGrove::Landscape(");
    assert(start!=std::string::npos);
    auto end=grove.find("AGrove::",start+1);
    auto landscape=grove.substr(start,end-start);
    bool bank=grove.find(".lakeBank(")!=std::string::npos &&
              grove.find("Watershed::lakeBank(")==std::string::npos;
    bool center=landscape.find(".lakeCenter(")!=std::string::npos;
    bool edge=landscape.find(".lakeEdge(")!=std::string::npos;
    if(!bank) std::cerr<<"Grove grounding must sample the active map's lakeBank\n";
    if(!center || !edge) std::cerr<<"Grove water mesh must use the active lakeCenter and lakeEdge\n";
    return bank && center && edge;
}

// Observe ordinary offline steps. Stop before the first daily intake reset.
static void openingWalk(unsigned seed){
    Storm world(seed,false,8,Forest,false,3);
    assert(world.trackSupplies());
    const int founders=world.size();
    struct Visits { int spring=0,berries=0; };
    std::vector<Visits> visits(founders);
    Replay tape;
    const wchar_t* path=L"Intermediate/OpeningWalkReplay.txt";
    tape.begin(path,world);
    Storm loaded;
    constexpr int checkpointStep=8;
    for(int step=1;step<=600;++step){
        auto before=world.people;
        tape.step(world);
        world.step();
        if(step==checkpointStep){
            auto save=world.snapshot();
            assert(!save.empty() && loaded.restore(save) && loaded.snapshot()==save);
        } else if(step>checkpointStep) loaded.step();

        for(int i=0;i<founders;++i){
            auto& p=world.people[i];
            auto& prior=before[i];
            assert(p.id==prior.id);
            if(step>=checkpointStep){
                auto& copy=loaded.people[i];
                assert(copy.id==p.id && copy.pos.x==p.pos.x && copy.pos.y==p.pos.y);
                assert(copy.task==p.task && copy.last==p.last && copy.riverTrips==p.riverTrips);
                assert(copy.supplies.drunk==p.supplies.drunk && copy.supplies.eaten==p.supplies.eaten);
            }
            if(p.riverTrips>prior.riverTrips){
                assert(p.riverTrips==prior.riverTrips+1 && p.supplies.drunk>prior.supplies.drunk);
                assert(p.pos.distance(world.resources[0])<=world.resourceReach());
                if(!visits[i].spring) visits[i].spring=step;
            }
            int fruit=int(Inventory::FoodGroup::Fruit);
            if(p.last=="ate berries" && p.intake.consumed.count[fruit]>prior.intake.consumed.count[fruit]){
                assert(p.supplies.eaten>prior.supplies.eaten && p.hunger==0);
                assert(p.pos.distance(world.productSite(Berries))<=world.resourceReach());
                if(!visits[i].berries) visits[i].berries=step;
            }
        }
        auto both=std::find_if(visits.begin(),visits.end(),[](const Visits& v){return v.spring && v.berries;});
        if(both!=visits.end() && step>checkpointStep){
            std::cout<<"seed "<<seed<<" founder "<<(both-visits.begin()+1)
                     <<" spring step "<<both->spring<<" berry step "<<both->berries<<std::endl;
            assert(tape.finish(world) && loaded.snapshot()==world.snapshot());
            std::ifstream input(path,std::ios::binary);
            Storm played;
            assert(Replay::play(input,played) && played.snapshot()==world.snapshot());
            return;
        }
    }
    std::cerr<<"seed "<<seed<<" missing a founder who drank at the spring and ate berries in 600 steps\n";
    assert(false);
}

// Only guard dispatch here. The editor must independently demonstrate setup
// input, following, camera projection and both successful supply interactions.
static bool openingWalkStartup(){
    std::ifstream source("Source/Genisis/StormView.cpp");
    assert(source);
    std::ostringstream file;
    file<<source.rdbuf();
    auto view=file.str();
    auto draw=view.find("AStormView::DrawHUD(");
    auto setup=view.find("if(Setup){",draw);
    auto flag=view.find("TEXT(\"OpeningWalk\")",draw);
    auto review=view.find("OpeningWalkReview(",flag);
    if(draw<flag && flag<review && review<setup && setup!=std::string::npos) return true;
    std::cerr<<"StormView must dispatch the opt-in OpeningWalk review before setup returns\n";
    return false;
}

int main(int argc,char** argv){
    if(argc==3 && std::string(argv[1])=="--legacy"){
        std::ofstream output(argv[2],std::ios::binary);
        compatibility(&output);
        output.close();
        assert(output.good());
        return 0;
    }
    assert(argc==1);
    compatibility(nullptr);
    rejectTerrain(45,-1);
    rejectTerrain(45,4);
    rejectTerrain(58,4);
    rejectTerrain(59,5);
    Storm legacyEdge(44,false,8,Forest,false,Storm::CampTerrain);
    legacyEdge.settle();
    legacyEdge.explore({500,-500});
    Storm migrated;
    auto oldChart=legacyEdge.snapshot(59);
    assert(migrated.restore(oldChart) && migrated.snapshot(59)==oldChart);
    assert(migrated.revealed({500,-500}) && !migrated.withinMap({501,-500}));
    for(int schema=18;schema<45;++schema) rejectTerrain(schema,3);
    Storm fresh(44,false,8,Forest,false,3);
    checkpoint(fresh);
    auto future=fresh.snapshot();
    const std::string prefix="Genisis 2 ";
    auto schema=std::to_string(Storm::CurrentSchema);
    assert(future.starts_with(prefix+schema+" 0 0 "));
    future.replace(prefix.size(),schema.size(),std::to_string(Storm::CurrentSchema+1));
    Storm current;
    auto before=current.snapshot();
    assert(!current.restore(future) && current.snapshot()==before);
    for(auto choice:{Forest,Ridge,Marsh}){
        std::vector<Opening> openings;
        for(unsigned seed:{44u,473u,731u}){
            auto first=inspect(seed,choice);
            auto repeat=inspect(seed,choice);
            assert(first.terrain==repeat.terrain && first.lake==repeat.lake);
            assert(first.stands==repeat.stands && first.supplies==repeat.supplies);
            assert(first.waterDistance==repeat.waterDistance && first.foodDistance==repeat.foodDistance);
            openings.push_back(first);
        }
        for(size_t i=0;i<openings.size();++i) for(size_t j=0;j<i;++j){
            auto& a=openings[i];
            auto& b=openings[j];
            assert(a.lake!=b.lake);
            assert(a.stands!=b.stands);
            assert(std::abs(a.foodDistance-b.foodDistance)>=1.);
        }
    }
    shoreline();
    for(unsigned seed:{44u,473u,731u}) openingWalk(seed);
    if(!openingWalkStartup()) return 1;
    return groveShoreline()?0:1;
}
