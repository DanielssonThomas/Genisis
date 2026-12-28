#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <cstdio>
using namespace Clearing;
static void checkAspirations(){
    Storm camp(731,true,2);
    auto& scout=camp.people[0];
    auto& resident=camp.people[1];
    for(auto& p:camp.people){
        p.known.reset();
        p.water=0;
        p.thirst=p.hunger=.1;
    }
    scout.pos=camp.resources[0];
    resident.pos={scout.pos.x<0?30.:-30.,0};
    assert(!camp.sees(resident,scout.pos));
    const auto prior=resident.known;
    const auto skills=resident.skills;
    const std::string need="Secure reliable water for everyone";
    assert(camp.aspiration()==need);
    camp.observe(scout);
    assert(scout.known[0] && camp.aspiration()==need);
    assert(resident.known==prior && resident.skills==skills);
    Storm resumed;
    assert(resumed.restore(camp.snapshot()));
    assert(resumed.aspiration()==need && resumed.people[0].known[0]);
    assert(resumed.people[1].known==prior && resumed.people[1].skills==skills);

    resident.water=1;
    assert(camp.aspiration()==need);
    resident.known.set(0);
    assert(camp.aspiration()=="Secure food for everyone");
    resident.thirst=.96;
    assert(camp.aspiration()==need);
    resident.thirst=.1;
    for(auto& p:camp.people) p.gatherFood(camp.time);
    assert(camp.aspiration()=="Secure food for everyone");
    for(auto& p:camp.people) p.known.set(1);
    assert(camp.aspiration()=="Provide a dry bed for everyone");
    for(auto& p:camp.people) p.work=180;
    assert(camp.aspiration()=="Maintain food and water supplies");
    scout.hunger=.96;
    assert(camp.aspiration()=="Secure food for everyone");
    scout.hunger=.1;
    camp.resources[0]={510,0};
    assert(camp.aspiration()==need);

    Storm garden(731,false,1);
    auto& farmer=garden.people[0];
    farmer.known.set();
    farmer.pos={40,40};
    assert(!garden.sees(farmer,garden.resources[1]));
    garden.harvest[Berries].units=0;
    assert(garden.aspiration()=="Provide a dry bed for everyone");
    farmer.pos=garden.resources[1];
    assert(garden.aspiration()=="Secure food for everyone");
}
int main(){
    for(int seed=1;seed<100;seed++){
        Storm carry(seed,false,1);
        auto& mover=carry.people[0];
        mover.pos=carry.trees[0].pos;
        mover.source=0;
        mover.tired=.88;
        mover.strength=mover.stamina=mover.skill=5;
        mover.task=Gather;
        carry.trees[0].owner=0;
        int stock=carry.trees[0].stock;
        carry.step();
        assert(carry.trees[0].stock+mover.load+(carry.trees.size()>90?carry.trees.back().stock:0)==stock);
    }
    Storm world(731,true,30,Marsh);
    assert(world.people.size()==30);
    auto& a=world.people[0];
    auto& b=world.people[1];
    for(int k=2;k<30;k++) world.people[k].pos={30,30};
    a.colour=1; b.colour=-1;
    a.furniture.set(Hanging);
    assert(a.beauty(a)>0 && b.beauty(a)<0);
    double before=b.assist(0);
    world.interact(1,0,Kept);
    assert(b.assist(0)>before);
    a.skills.set(Rope);
    b.fibre=4;
    b.social=1;
    assert(world.beginLesson(0,1,Rope));
    world.step();
    b.pos={40,40};
    world.step();
    assert(!b.skills[Rope] && b.trials[Rope]>0);
    b.pos=a.pos;
    assert(world.beginLesson(0,1,Rope));
    for(int t=0;t<45;t++) world.step();
    assert(b.skills[Rope] && b.teacher[Rope]==0);
    a.skills.set(Timber);
    b.skills.set(Masonry);
    a.pos=b.pos={0,0};
    a.stone=2; b.stone=2;
    if(a.source>=0) world.release(0);
    if(b.source>=0) world.release(1);
    world.cancelJob(0);
    world.cancelJob(1);
    world.release(0);
    world.release(1);
    a.task=Think;
    b.task=Study;
    b.trip=2;
    assert(!world.design(0,1));
    assert(a.stone==2 && b.stone==2 && b.task==Study);
    b.task=Think;
    assert(world.design(0,1));
    world.step();
    auto save=world.snapshot();
    Storm copy;
    assert(copy.restore(save));
    assert(copy.people[0].job.remaining==a.job.remaining);
    assert(copy.people[0].story==a.story && copy.people[0].id==a.id);
    for(int i=0;i<60;i++) copy.step();
    assert(copy.people[0].skills[Footings] && copy.people[1].skills[Footings]);
    assert(!copy.people[0].skills[Masonry] && !copy.people[1].skills[Timber] && !copy.people[2].skills[Footings]);
    Storm flood(731,true,1,Marsh);
    auto& walker=flood.people[0];
    walker.pos={-3,0};
    walker.task=Eat;
    walker.hunger=.93;
    flood.stormNow();
    for(int t=0;t<6 && !walker.detours;t++){
        flood.step();
        assert(!flood.flooded(walker.pos));
    }
    assert(walker.detours && walker.pos.y>-2 && walker.bankSide==-1);
    for(int t=0;t<40 && walker.task==Eat;t++){
        flood.step();
        assert(!flood.flooded(walker.pos));
    }
    assert(walker.hunger<.1);
    Storm bond(17,false,3,Forest);
    auto& friendA=bond.people[0];
    friendA.social=.29;friendA.trust=.45;friendA.giving=0;
    assert(friendA.assist(1)<.85);
    bond.people[2].status="PRIVATE";
    bond.people[1].goal="HIDDEN";
    friendA.skills.reset(Timber);
    auto prompt=friendA.brief(bond.people[1],"help me carry");
    assert(prompt.size()<=850 && prompt.find("PRIVATE")==std::string::npos);
    assert(prompt.find("HIDDEN")==std::string::npos && prompt.find(recipes[Timber].name)==std::string::npos);
    assert(bond.interact(0,1,Kept));
    assert(friendA.assist(1)>.85);
    assert(bond.interact(0,1,Broken));
    assert(friendA.assist(1)<.55);
    double broken=friendA.assist(1);
    assert(bond.interact(0,1,Sorry));
    assert(friendA.assist(1)-broken<=.10001 && !bond.interact(0,1,Sorry));
    for(int k=0;k<500;k++) bond.note(0,"drank");
    assert(friendA.story.size()<=12 && friendA.ties[1].evidence.size()<=4);
    auto raw=bond.snapshot();
    assert(!bond.restore(raw.substr(0,raw.size()/2)));
    assert(bond.snapshot()==raw);
    for(unsigned key=0;key<12;key++) for(int region=0;region<3;region++){
        Storm village(key,false,30,Biome(region));
        for(auto& settler:village.people){
            assert(village.reachable(settler.pos) && village.reachable(settler.site));
            bool reachable=false;
            for(auto& stand:village.trees)
                if(stand.pos.distance(settler.pos)<26 && village.reachable(stand.pos) && stand.stock) reachable=true;
            assert(reachable);
            for(auto goal:village.resources) assert(village.reachable(goal) && goal.distance(settler.pos)<26);
        }
    }
    Storm haulers(731,false,8,Forest);
    int starting=0;
    for(auto& tree:haulers.trees) starting+=tree.stock;
    for(auto& p:haulers.people) p.social=1;
    for(int t=0;t<120 && !haulers.pairs;t++) {
        haulers.step();
        int total=0;
        for(auto& tree:haulers.trees) total+=tree.stock;
        for(auto& p:haulers.people) total+=p.wood+p.load;
        if(t<10) assert(total==starting);
        if(t==3){
            auto record=haulers.snapshot();
            Storm resumed;
            assert(resumed.restore(record));
            assert(resumed.snapshot()==record);
            resumed.step();
            auto trial=haulers;
            trial.step();
            assert(resumed.snapshot()==trial.snapshot());
        }
    }
    // A real trial can consume the fibre and still fail without unlocking the skill.
    Storm lesson(731,false,2,Forest);
    auto& mentor=lesson.people[0];
    auto& novice=lesson.people[1];
    novice.social=1;
    novice.dexterity=0;
    novice.skill=0;
    novice.fibre=2;
    mentor.skills.set(Rope);
    assert(lesson.beginLesson(0,1,Rope));
    for(int t=0;t<25;t++) lesson.step();
    assert(novice.failures[Rope] && !novice.skills[Rope] && novice.fibre==1);
    // Each collaborator can build the shared design without learning the other's craft.
    for(int i:{0,1}){
        auto builder=copy;
        builder.cancelJob(i);
        builder.release(i);
        auto& artisan=builder.people[i];
        artisan.work=180;
        artisan.skills.set(Rope);
        artisan.sticks=4;artisan.fibre=2;artisan.stone=4;
        assert(builder.upgrade(i,Cabin));
    }
    // Both individual crafts alone cannot unlock the joint design.
    {
    auto& owner=copy.people[0];
    copy.cancelJob(0);
    copy.release(0);
    owner.work=180;
    owner.skills.set(Rope);
    owner.sticks=4;owner.fibre=2;owner.stone=4;
    owner.skills.set(Masonry);
    owner.skills.reset(Footings);
    assert(!copy.upgrade(0,Cabin));
    owner.skills.set(Footings);
    assert(copy.upgrade(0,Cabin));
    assert(!owner.stone && !owner.fibre && !owner.sticks);
    assert(!copy.upgrade(0,Cabin));
    }
    Storm privateRoom(125,false,2,Ridge);
    auto& host=privateRoom.people[0];
    auto& visitor=privateRoom.people[1];
    host.work=180;
    host.colour=1;visitor.colour=-1;
    host.furniture.set(Hanging);
    host.guest=1;visitor.bed=0;
    host.pos=visitor.pos=host.site;
    privateRoom.scoreRoom(0,0);
    privateRoom.scoreRoom(1,0);
    assert(host.mood>visitor.mood && host.joy>0 && visitor.joy<0);
    double previous=visitor.mood;
    for(int t=0;t<500;t++) privateRoom.scoreRoom(1,0);
    assert(visitor.mood==previous);
    auto& resident=privateRoom.people[0];
    resident.strength=55;
    resident.hunger=0;resident.thirst=0;
    resident.tired=.48;
    assert(resident.risk(3,.1,true)<resident.risk(3,.1,false));
    resident.injury=10;
    auto hurt=resident.effective();
    resident.task=Rest;
    privateRoom.step();
    assert(resident.injury<10 && resident.effective()>hurt);
    Storm lone(71,false,1,Forest);
    auto& first=lone.people[0];
    first.task=Eat;
    first.pos=lone.resources[1];
    lone.step();
    assert(!first.skills[Meal] && first.mealAt==0 && first.provisions==1);
    assert(!first.ready(Footings));
    first.discover(Timber);
    assert(first.clues[Bucket] && !first.ready(Barrel));
    first.discover(Bucket);
    first.discover(Barrel);
    first.gatherFood(10);
    assert(first.provisions==5 && first.foodExpiry==1810);
    first.tendStores(1809,false);
    assert(first.provisions==5);
    first.hunger=.8;
    first.eatStored(1809);
    assert(first.hunger==.4 && first.provisions==4);
    first.tendStores(1810,false);
    assert(!first.provisions);
    first.discover(Farming);
    first.water=2;
    first.tendStores(1811,true);
    assert(first.provisions==5 && first.water==1 && first.harvestAt==2411);
    Storm pantry;
    assert(pantry.restore(lone.snapshot()));
    assert(pantry.people[0].water==1 && pantry.people[0].foodExpiry==3611 && pantry.people[0].harvestAt==2411);
    Storm solo(731,false,1,Marsh);
    for(int t=0;t<4800;t++) solo.step();
    auto& survivor=solo.people[0];
    assert(survivor.skills.count()==TechniqueCount-1 && survivor.mealAt>0);
    assert(survivor.furniture[Hearth] && survivor.house==Hut);
    assert(!solo.upgrade(0,Cabin));
    Storm memo;
    auto& owner=memo.people[0];
    owner.remember("Outstanding bed");
    owner.obligation=memo.promise(0,1,Ask);
    owner.obligation=1;
    for(int t=0;t<500;t++) {owner.riverTrips++;memo.note(0,"drank");}
    assert(owner.story.size()==1 && owner.riverTrips==500);
    Storm reread;
    assert(reread.restore(memo.snapshot()));
    assert(reread.people[0].obligation==1 && reread.agreements.front().outcome==0);
    Storm relay(731,false,3,Forest);
    auto& ownerA=relay.people[0];
    ownerA.load=1;ownerA.task=Deliver;
    relay.release(0);
    assert(!ownerA.load && relay.trees.back().stock==1);
    Storm spent(97,false,1,Ridge);
    auto& h=spent.people[0];
    h.tired=1;
    spent.step();
    assert(h.collapse>0);
    for(int n=0;n<40;n++) spent.step();
    assert(!h.collapse && h.tired<.9);
    printf("Solo skills %zu, first hot meal %d, roofs %d, furnishings %zu\n",survivor.skills.count(),survivor.mealAt,solo.roofs(),survivor.furniture.count());
    assert(survivor.story.size()<=12 && survivor.mass()>=0 && survivor.spaceLeft()>=0);
    checkAspirations();
    puts("PASS: conflicting room ratings, help, teaching, design, checkpoint, flooding, solo, recovery, conservation, aspirations");
}
