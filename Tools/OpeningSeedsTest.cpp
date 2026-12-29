#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>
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
    assert(!opening.empty() && opening==world.snapshot(45));
    Storm loaded;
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
    for(int schema=18;schema<45;++schema) rejectTerrain(schema,3);
    Storm fresh(44,false,8,Forest,false,3);
    checkpoint(fresh);
    auto future=fresh.snapshot();
    auto schema=future.find(" 45 0 0 ");
    assert(schema!=std::string::npos);
    future.replace(schema+1,2,"46");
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
}
