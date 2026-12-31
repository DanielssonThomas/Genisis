#include "../Source/Genisis/Construction/MasonryReview.h"
#include <cassert>
#include <iostream>

using namespace Clearing;
using Good=Storm::Good;

static void finishJob(Storm& world){
    auto& p=world.people[0];
    assert(p.job.type>=0);
    for(int tick=0;tick<120 && p.job.type>=0;++tick) world.step();
    assert(p.job.type<0);
    p.task=Think;
}

static void upgrade(Storm& world){
    auto& p=world.people[0];
    assert(!p.project.masonry && !p.dressedStone);
    assert(!world.fitMasonry(0) && !p.project.masonry && p.sticks==1);
    p.tool=false;
    assert(!world.dressStone(0));
    p.tool=true;
    assert(world.offerStock(1,{2},Good::Stone,1));
    assert(!world.dressStone(0) && !p.dressedStone);
    assert(world.revokeStock(1));
    assert(world.dressStone(0));
    assert(!p.dressedStone);
    finishJob(world);
    assert(p.dressedStone==1 && !p.stone && !p.project.masonry);
    assert(world.offerStock(1,{2},Good::Stick,1));
    assert(!world.fitMasonry(0) && !p.project.masonry && p.dressedStone==1);
    assert(world.revokeStock(1));
    assert(world.fitMasonry(0));
    assert(!p.project.masonry);
    finishJob(world);
    assert(p.project.masonry && !p.dressedStone && !p.sticks && !p.stone);
    assert(!world.fitMasonry(0));
}

// Count worker-seconds through the normal paid repair, including any shoring.
static int repair(Storm& world){
    auto& p=world.people[0];
    auto& a=p.project;
    int ticks=0;
    while(p.patching()){
        int before=p.sticks;
        p.task=Build;
        p.pos=a.entry(p.workSite());
        do {
            assert(ticks<72);
            world.advanceBuild(0);
            ++ticks;
        } while(p.task==Build);
        assert(before-p.sticks==a.plan().patch);
    }
    assert(a.safe() && a.weakest()>=Construction::Project::braceAt);
    return ticks;
}

static int upkeep(Storm& world){
    auto& p=world.people[0];
    auto& a=p.project;
    world.time+=30-world.time%30;
    int labor=0;
    for(int storm=0;storm<48;++storm){
        world.intensity=.9;
        world.stormNow();
        // Inspect every thirty seconds for a four-minute shower and a dry minute.
        for(int inspection=0;inspection<10;++inspection){
            world.time+=30;
            world.inspectStructure(0);
            assert(a.claimed() && p.work==180);
            if(p.patching()){
                p.sticks=a.plan().patch*2;
                labor+=repair(world);
            }
        }
    }
    return labor;
}

static void cellar(Storm world){
    auto& host=world.people[0];
    host.furniture.set(Rack);
    assert(host.project.masonry);
    world.time=world.yearSeconds/4+450;
    world.end=world.time;
    // Search the generated terrain, without depending on the house seed's soil.
    bool found=false;
    for(int x=-50;x<=50 && !found;++x) for(int y=-50;y<=50;++y){
        host.site={double(x),double(y)};
        auto air=world.climateAt(host.site);
        if(air.air>23 && world.cellarTemperature(host,air)<22){
            found=true;
            break;
        }
    }
    assert(found);
    int deadline=world.time+180;
    host.rack.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,deadline,1,PlantSpecies::Blackberry,world.time));
    Storm normal=world;
    normal.people[0].project.masonry=false;
    for(int second=0;second<30;++second){
        ++world.time;
        ++normal.time;
        world.ageFood(host);
        normal.ageFood(normal.people[0]);
    }
    assert(host.rack.foodExpiry==deadline && normal.people[0].rack.foodExpiry<deadline);
    std::cout<<"Cellar air "<<world.climateAt(host.site).air<<" C / bed "
             <<world.cellarTemperature(host,world.climateAt(host.site))<<" C / heat loss over 30 s "
             <<deadline-normal.people[0].rack.foodExpiry<<" s vs "<<deadline-host.rack.foodExpiry<<" s\n";
    auto air=world.climateAt(host.site);
    host.project.shored=true;
    assert(world.cellarTemperature(host,air)==air.air);
    host.project.shored=false;
    host.project.moisture=.8;
    assert(world.cellarTemperature(host,air)==air.air);
    host.project.moisture=0;
    world.biome=Marsh;
    world.stormNow();
    world.intensity=1;
    for(int x=-50;x<=50 && !world.flooded(host.site);++x)
        for(int y=-50;y<=50;++y) if(world.flooded({double(x),double(y)})){
            host.site={double(x),double(y)};
            break;
        }
    assert(world.flooded(host.site) && world.cellarTemperature(host,air)==air.air);
    assert(host.rack.foodExpiry==deadline);
    ++world.time;
    world.ageFood(host);
    assert(host.rack.foodExpiry<=deadline-1);
}

int main(){
    Storm checkpoint,copy;
    assert(Construction::masonryOpening(checkpoint));
    assert(Construction::masonryFitting(checkpoint));
    assert(copy.restore(checkpoint.snapshot()) && copy.snapshot()==checkpoint.snapshot());
    assert(Construction::masonryComplete(copy) && Construction::masonryComplete(checkpoint));
    assert(copy.snapshot()==checkpoint.snapshot());
    assert(checkpoint.restore(copy.snapshot()) && checkpoint.people[0].project.masonry);

    cellar(checkpoint);
    Storm improved;
    assert(Construction::fullHousehold(improved));
    improved.controlled.fill(true);
    auto& p=improved.people[0];
    p.project.extension={};
    p.task=Think;
    p.pos=p.project.entry(p.site);
    p.skills[Masonry]=p.skills[StoneAxe]=true;
    p.stone=2;
    p.sticks=1;
    auto offline=improved;
    offline.controlled.fill(false);
    assert(offline.planMasonry(0));
    for(int tick=0;tick<120 && !offline.people[0].project.masonry;++tick) offline.step();
    assert(offline.people[0].project.masonry && !offline.modelDecisions);
    auto plain=improved;
    upgrade(improved);
    for(int tick=0;tick<120 && plain.time<improved.time;++tick) plain.step();
    assert(plain.time==improved.time);
    auto& builder=plain.people[0];
    assert(builder.project.weakest()==p.project.weakest() && !builder.project.masonry);

    auto stone=plain;
    auto& worker=stone.people[0];
    worker.project.walls.condition=.6;
    worker.sticks=worker.project.plan().patch;
    assert(!worker.bronzeAxes);
    auto untrained=plain;
    untrained.people[0].skills[Masonry]=false;
    assert(!untrained.dressStone(0));
    auto interrupted=plain;
    assert(interrupted.dressStone(0));
    interrupted.step();
    interrupted.people[0].tool=false;
    interrupted.step();
    assert(interrupted.people[0].job.type<0 && !interrupted.people[0].dressedStone &&
           interrupted.people[0].stone==2);
    auto bronze=stone;
    bronze.people[0].receiveStock({Good::BronzeAxe,1});
    int ordinary=repair(stone);
    int equipped=repair(bronze);
    assert(ordinary==24 && equipped>0 && equipped<ordinary);
    assert(worker.project.weakest()==bronze.people[0].project.weakest());

    int timber=upkeep(plain);
    int masonry=upkeep(improved);
    assert(timber>=2*ordinary && masonry<timber && p.project.masonry);
    std::cout<<"Repair seconds over 48 storms: timber "<<timber<<", masonry "<<masonry
             <<". Matched repair: stone "<<ordinary<<", bronze "<<equipped<<"\n";
}
