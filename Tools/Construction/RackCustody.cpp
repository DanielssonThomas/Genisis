#include "Storage/Replay.h"
#include "Construction/ExtensionReview.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <iterator>

using namespace Clearing;
using Inventory::Good;

// Build the writer against the pinned simulation. The reader always uses live headers.
static Storm opening(){
    Storm world(731,false,1);
    auto& p=world.people[0];
    p.work=180;
    p.wood=6;
    p.house=Hut;
    p.pos=p.site;
    p.hunger=p.thirst=.2;
    p.tired=.2;
    p.task=Think;
    p.furniture.set(Rack);
    world.controlled.fill(true);
    p.pack=true;
    p.stone=2;
    p.fibre=3;
    p.sticks=2;
    p.packWood.add(Oak,1);
    p.packWood.add(Willow,1);
    return world;
}

static constexpr char reference[]="Intermediate/Rack219.camp";

#ifdef RACK_WRITER
int main(){
    static_assert(Storm::CurrentSchema==45);
    auto world=opening();
    for(auto kind:{Good::Stone,Good::Fibre,Good::Fibre,Good::Stick,Good::Stick,Good::Stone})
        assert(world.moveStock(0,kind,true));
    std::ofstream out(reference,std::ios::binary);
    out<<world.snapshot();
    out.close();
    assert(out.good());
}
#else
static void unchanged(Storm& world,int actor,Good kind,bool store){
    auto before=world.snapshot();
    assert(!world.moveStock(actor,kind,store));
    assert(world.snapshot()==before);
}

static void rejected(Storm& live,Storm& malformed){
    auto before=live.snapshot();
    assert(!live.restore(malformed.snapshot()));
    assert(live.snapshot()==before);
}

static void invalidSaves(Storm& full){
    Storm malformed=full;
    auto& r=malformed.people[0].rack;
    ++r.fibre; // Seven in aggregate, each individual count still below six.
    rejected(full,malformed);
    --r.fibre;
    ++r.packWood.count[Oak];
    rejected(full,malformed);
    --r.packWood.count[Oak];
    malformed.people[0].furniture.reset(Rack);
    rejected(full,malformed);
}

static void blockedTransfers(Storm& full){
    auto world=full;
    auto& p=world.people[0];
    unchanged(world,0,Good::Fibre,true);
    for(auto kind:{Good::Food,Good::Water,Good::Copper,Good::Tin,Good::Bronze,Good::BronzeAxe}){
        unchanged(world,0,kind,false);
        unchanged(world,0,kind,true);
    }
    p.copper=1;
    assert(world.moveStock(0,Good::Stone,false));
    unchanged(world,0,Good::Copper,true);
    p.pos.x+=10;
    for(bool store:{false,true}) unchanged(world,0,Good::Stone,store);
    p.pos=p.site;
    p.project.condition=.1;
    for(bool store:{false,true}) unchanged(world,0,Good::Stone,store);
    p.project.condition=1;
    p.task=Study;
    for(bool store:{false,true}) unchanged(world,0,Good::Stone,store);
    p.task=Think;
    p.pack=false;
    p.fibre=5;
    p.stone=1;
    assert(!p.canCarry(Good::Stick,1));
    unchanged(world,0,Good::Stick,false);

    Storm shared(731,false,2);
    auto& host=shared.people[0];
    host.work=180;
    host.wood=6;
    host.house=Hut;
    host.furniture.set(Rack);
    host.guest=1;
    host.consent=true;
    host.pos=host.site;
    host.sticks=1;
    host.packWood.add(Birch,1);
    assert(shared.moveStock(0,Good::Stick,true));
    auto& guest=shared.people[1];
    guest.bed=0;
    guest.pos=host.site;
    guest.stone=1;
    assert(shared.place(1)==0);
    unchanged(shared,1,Good::Stick,false);
    unchanged(shared,1,Good::Stone,true);
    assert(shared.moveStock(0,Good::Stick,false));
    assert(shared.offerStock(host.id,{guest.id},Good::Stick,1));
    unchanged(shared,0,Good::Stick,true);
    assert(host.offer.goods.species.count[Birch]==1);
}

static void roundTrip(Storm& full){
    auto world=opening();
    auto& p=world.people[0];
    for(auto kind:{Good::Stone,Good::Fibre,Good::Stick}) unchanged(world,0,kind,false);
    assert(world.moveStock(0,Good::Stick,true));
    assert(p.sticks==1 && p.packWood.count[Oak]==1);
    assert(p.rack.sticks==1 && p.rack.packWood.count[Willow]==1);
    assert(world.moveStock(0,Good::Stick,true));
    unchanged(world,0,Good::Stick,true);
    for(auto kind:{Good::Stone,Good::Fibre,Good::Stone,Good::Fibre})
        assert(world.moveStock(0,kind,true));
    assert(world.snapshot(45)==full.snapshot(45));
    unchanged(world,0,Good::Fibre,true);
    for(auto kind:{Good::Stick,Good::Fibre,Good::Stone,Good::Fibre,Good::Stone,Good::Stick})
        assert(world.moveStock(0,kind,false));
    assert(world.snapshot()==opening().snapshot());
    unchanged(world,0,Good::Stick,false);
}

// Six installed boards, three kit sticks and six loose extension deliveries.
// Four installed boards and two fittings survive the lodge's 72% yield.
static void recovery(bool burn){
    Storm world;
    assert(Construction::fullHousehold(world));
    auto& p=world.people[0];
    auto& a=p.project;
    assert(a.fitted==3 && a.stone==0 && a.cord==2);
    for(int k=0;k<6;++k){
        p.deliveries[k]=k<4?Spruce:Birch;
        a.extension.deliveries[k]=Unsorted;
    }
    a.extension.wood=6;
    a.extension.work=0;
    p.task=Think;
    p.pos=p.site;
    p.furniture.set(Rack);
    p.furniture.set(Hearth);
    p.stone=2;
    p.fibre=2;
    p.sticks=2;
    p.packWood={};
    p.packWood.add(Oak,1);
    p.packWood.add(Willow,1);
    for(auto kind:{Good::Stone,Good::Fibre,Good::Stick}){
        assert(world.moveStock(0,kind,true));
        assert(world.moveStock(0,kind,true));
    }
    assert(!p.stone && !p.fibre && !p.sticks);
    assert(a.extension.wood==6 && a.fitted==3 && p.wood==6);
    world.start=world.time+180;
    a.walls.condition=.55;
    a.walls.moisture=0;
    if(burn){
        world.igniteRack(0,Storm::Blaze::Cooking);
        assert(a.fire.active() && p.rack.sticks==1);
        assert(p.rack.packWood.count[Oak]==1 && !p.rack.packWood.count[Willow]);
        unchanged(world,0,Good::Stick,false);
        auto after=world.snapshot();
        world.igniteRack(0,Storm::Blaze::Cooking);
        assert(world.snapshot()==after);
    }else{
        a.condition=.1;
        unchanged(world,0,Good::Stick,false);
        assert(p.rack.sticks==2);
    }
    assert(p.rack.stone==2 && p.rack.fibre==2 && p.rack.packWood.count[Oak]==1);
    auto pile=a.pile(p.site);
    auto first=world.trees.size();
    world.retireSite(0,true);
    assert(!p.furniture[Rack] && !p.project.claimed() && !p.wood);
    assert(!p.project.extension.wood && !p.project.fitted && p.project.fittings.valid(0));
    assert(!p.rack.stone && !p.rack.fibre && !p.rack.sticks && p.rack.packWood.valid(0));
    assert(p.stone==2 && p.fibre==3 && !p.sticks);
    std::array<int,Unsorted+1> actual{};
    for(auto k=first;k<world.trees.size();++k){
        auto& stack=world.trees[k];
        assert(stack.pos.distance(pile)<1e-8 && stack.owner==-1);
        actual[stack.species]+=stack.stock;
    }
    // Oak from the rack, four spruce boards, six untyped deliveries and
    // two untyped fittings. Both installed birch boards are lost.
    std::array<int,Unsorted+1> expected{1,4,0,burn?0:1,8};
    assert(actual==expected);
    expected[Oak]--;
    ++expected[Willow];
    assert(actual!=expected); // A species swap evades total-only accounting.
    auto retired=world.snapshot();
    world.retireSite(0,true);
    assert(world.snapshot()==retired);
    Storm loaded;
    assert(loaded.restore(retired) && loaded.snapshot()==retired);
}

static void replay(Storm& world){
    Replay tape;
    tape.begin(L"Intermediate/Rack219.txt",world);
    assert(tape.out.is_open());
    auto choose=[&](Storm::Choice choice){
        world.observe(world.people[0]);
        auto menu=world.options(0);
        assert(world.commit(0,choice,menu));
        tape.validated(world,0,choice,"rack");
        world.recordReflection(0,choice.action,"");
        world.decision(0,"Local","rack");
        auto after=world.snapshot();
        assert(!world.commit(0,choice,menu) && world.snapshot()==after);
    };
    choose({"withdraw",int(Good::Stick)});
    auto& p=world.people[0];
    assert(p.sticks==1 && p.packWood.count[Willow]==1);
    assert(p.rack.sticks==1 && p.rack.packWood.count[Oak]==1);
    for(int tick=0;tick<4;++tick){
        tape.step(world);
        world.step();
    }
    choose({"store",int(Good::Stick)});
    assert(!p.sticks && p.rack.sticks==2 && p.rack.packWood.count[Willow]==1);
    assert(tape.finish(world));
    std::ifstream input("Intermediate/Rack219.txt");
    Storm copy;
    assert(Replay::play(input,copy) && copy.snapshot()==world.snapshot());
}

int main(){
    std::ifstream input(reference,std::ios::binary);
    assert(input.is_open());
    std::string bytes(std::istreambuf_iterator<char>{input},{});
    Storm full;
    int schema=0;
    assert(full.restore(bytes,&schema) && schema==45 && full.snapshot(45)==bytes);
    auto& p=full.people[0];
    assert(p.furniture[Rack] && p.stone==0 && p.fibre==1 && p.sticks==0);
    assert(p.rack.stone==2 && p.rack.fibre==2 && p.rack.sticks==2);
    assert(p.rack.packWood.count[Oak]==1 && p.rack.packWood.count[Willow]==1);
    invalidSaves(full);
    blockedTransfers(full);
    roundTrip(full);
    recovery(false);
    recovery(true);
    replay(full);
    puts("Rack custody checks passed");
}
#endif
