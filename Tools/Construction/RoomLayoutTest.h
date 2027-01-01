#pragma once
#include "../../Source/Genisis/Interiors/Room.h"

static void checkRoomLayout(){
    using namespace Clearing::Interiors;
    auto world=cleared();
    Point center{8,8};
    auto survey=world.survey(0,false,&center);
    assert(survey.project.claimed());
    auto stakes=survey.project.stake(false);
    assert(stakes.x>=1.5 && stakes.y>=2.);
    assert(world.claim(0,survey));
    auto& host=world.people[0];
    const FHomeRoom main{0,false}, extra{0,true};
    assert(main.spacious(host) && !extra.spacious(host));
    assert(main.bedSide(world,0)==-150 && main.bedSide(world,1)==150);
    assert(main.encloses(world,host.project.local(center,1.48,1.98)));
    assert(!main.encloses(world,host.project.local(center,1.9,0)));
    // The fourth stair of a later upgrade projects beyond the original
    // landing. Check before charging, and again while fitting the stairs.
    {
        auto stage=world;
        auto& builder=stage.people[0];
        builder.work=180;
        builder.wood=6;
        builder.house=builder.project.plan().room;
        builder.pos=builder.project.entry(center);
        builder.task=Think;
        builder.skills.set(Footings);
        builder.skills.set(Rope);
        builder.sticks=builder.stone=4;
        builder.packWood.add(Oak,4);
        builder.fibre=2;
        assert(stage.canUpgrade(0,Cabin));
        auto placeBasket=[&]{
            builder.equipment.push_back({Person::Gear::Basket,builder.project.local(center,3.90)});
        };
        placeBasket();
        auto before=stage.snapshot();
        assert(!stage.upgrade(0,Cabin) && stage.snapshot()==before);
        builder.equipment.clear();
        assert(stage.upgrade(0,Cabin));
        placeBasket();
        assert(stage.advanceJob(0));
        assert(builder.job.type<0 && builder.house!=Cabin && builder.project.design==host.project.design);
        assert(builder.sticks==4 && builder.stone==4 && builder.fibre==2 && builder.equipment.size()==1);
    }
    host.project.design=Construction::Lodge;
    host.project.extension.spacious=true;
    assert(main.deck(host)==26 && extra.deck(host)==26);
    host.project.design=Construction::Stilt;
    assert(main.deck(host)==72 && extra.deck(host)==72);

    // Independent shell selection permits a new guest room on an old lot.
    host.project.spacious=false;
    assert(main.deck(host)==79 && extra.deck(host)==72);
    assert(main.bedSide(world,0)==-61 && main.bedSide(world,1)==61);
    assert(!main.encloses(world,host.project.local(center,1.48,1.98)));
    host.project.extension.spacious=false;
    assert(extra.deck(host)==79 && extra.bedSide(world,0)==0);

    const auto plan=main.layout(), bay=extra.layout();
    assert(plan.valid() && bay.valid());
    assert(plan.depth()==300 && plan.width()==400 && plan.outerDepth()==350 && plan.outerWidth()==450);
    assert(bay.depth()==240 && bay.width()==240 && bay.outerDepth()==290 && bay.outerWidth()==290);
    assert(plan.doorWidth>=120 && plan.doorHeight>=210);
    assert(!plan.bed(0).board().overlaps(plan.bed(1).board()));
    assert(plan.bed(0).stop.y<0 && plan.bed(1).stop.y>0);
    assert(plan.seat(0).y!=plan.seat(1).y);
    for(auto room:{plan,bay}){
        assert(room.inside(room.entrance()));
        for(int i=0;i<(room.bay?1:2);++i){
            auto place=room.bed(i);
            assert(place.yaw==(room.bay?90:0));
            auto board=place.board();
            assert(room.inside(board) && !board.overlaps(room.entrance()));
            assert(!board.overlaps({place.stop,50,50}));
            // #217 frames 150–186, worst extents from the sampled pose root.
            Reserve sleeper{room.bay?Point2{place.root.x,place.root.y-12.5}:Point2{place.root.x-12.5,place.root.y},
                            room.bay?47.2:98.,room.bay?98.:47.2};
            assert(std::abs(sleeper.center.x-board.center.x)+sleeper.halfX<=board.halfX);
            assert(std::abs(sleeper.center.y-board.center.y)+sleeper.halfY<=board.halfY);
        }
    }
    // A clear landing does not establish access to a service at the rear.
    Reserve crate{{107,0},10,12};
    assert(!plan.entrance().overlaps(crate));
    assert(plan.reaches(plan.bed(0).stop,crate) && plan.reaches(plan.bed(1).stop,crate));
    assert(!plan.reaches(plan.shelfStop,crate));
    assert(!plan.reaches(plan.work,plan.entrance()));
    assert(!bay.reaches(bay.bed(0).stop,{{10,0},8,9}));
}
