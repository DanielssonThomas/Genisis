#include "../../Source/Genisis/Decision/Measurement.h"
#include "../../Source/Genisis/Release/SoundRoute.h"
#include <algorithm>
#include <cassert>
#include <iterator>
#include <fstream>
#include <iostream>

using namespace Clearing;
using enum SoundView;

static void checkAdults(const Storm& world){
    assert(world.population()==30);
    std::set<int> ids;
    for(int i=0;i<world.size();++i){
        if(!world.adult(i)) continue;
        assert(ids.insert(world.people[i].id).second);
        assert(world.workerIndex(world.people[i].id)==i);
    }
    assert(ids.size()==30);
}

static void advance(Storm& world,int until){
    while(world.time<until){
        world.step();
        checkAdults(world);
    }
    assert(world.time==until);
}

static Storm preRoll(){
    Storm world(731,false,RouteMeasurement::RouteSeats);
    // VillageFiles uses UE paths. Read the same project definitions in Check's root.
    std::ifstream input("Config/Shelters.txt");
    for(int item=Lean;item<=Privy;++item){
        auto& d=world.kit[item];
        std::string id;
        assert(input>>id>>d.wood>>d.stone>>d.fibre>>d.capacity
                    >>d.footprint>>d.protection>>d.comfort>>d.tag);
        assert(id==d.id);
    }
    input >> std::ws;
    assert(input.eof());
    advance(world,165);
    checkAdults(world);
    return world;
}

// Pin an identity before the first draw. Simulation motion alone cannot prove
// displayed motion, so use separate visual samples for the camera contract.
static int movingActor(Storm preview){
    advance(preview,261);
    preview.stormNow();
    advance(preview,270);
    const auto entry=preview.people;
    advance(preview,314);
    for(int i=0;i<preview.size();++i)
        if(entry[i].pos.distance(preview.people[i].pos)>.1) return entry[i].id;
    assert(false && "no moving follow subject");
    return -1;
}

int main(){
    auto world=preRoll();
    const int actor=movingActor(world);
    assert(actor==SoundRoute::movingResident(world));
    assert(world.time==165 && !world.rain());
    assert(SoundRoute::allowedSwitch("SoundRouteCheck"));
    assert(SoundRoute::allowedSwitch("NoSound"));
    for(auto required:{"game","NoSound","RenderOffscreen","unattended","OfflineLock","NoSplash"})
        assert(std::find(std::begin(SoundRoute::requiredSwitches),std::end(SoundRoute::requiredSwitches),
                         required)!=std::end(SoundRoute::requiredSwitches));
    auto invalid=world;
    invalid.people[0].departed=true;
    assert(SoundRoute::movingResident(invalid)<0);
    for(auto flag:{"Route=1","RecordRun","FieldTrial","SoundBudget","TickCheck","DeterministicAudio",
                   "ExecCmds=quit","NoSound=0","LocalCheck","NullRHI","StormTrace"})
        assert(!SoundRoute::allowedSwitch(flag));
    const int index=world.workerIndex(actor);
    assert(index>=0);
    auto site=SoundRoute::townSite(world);
    assert(site && world.time==165 && !world.rain());
    assert(!SoundRoute::townSite(invalid));
    SoundRoute route(actor,*site);
    constexpr long long second=1'000'000'000;
    constexpr long long start=413*second;
    constexpr long long epoch=start+60*second+7'000'000;
    auto warm=route.draw(start,world,std::nullopt);
    assert(warm.valid && warm.next==Warm && warm.zoom==26 && !warm.storm);
    // Seed 731's first roll is .0953. The natural shower starts during warmup.
    assert(!world.rain() && world.start==220 && world.end==460);
    advance(world,224);
    auto lateWarm=route.draw(start+60*second-1,world,std::nullopt);
    assert(lateWarm.valid && lateWarm.next==Warm && !lateWarm.storm);
    assert(world.rain() && world.start==220 && world.end==460);
    advance(world,225);
    const Point close=world.people[index].pos;
    auto first=route.draw(epoch,world,std::nullopt);
    assert(first.valid && first.closed==Warm && first.next==Close && first.angle==0);
    assert(first.focus && first.focus->distance(close)==0 && !first.storm);

    // Each draw closes the preceding whole interval. Overshoot never moves
    // the next deadline, even when warmup itself crossed late.
    auto draw=[&](long long ns,SoundView outgoing,SoundView incoming,
                  std::optional<Point> shown=std::nullopt){
        advance(world,225+int(ns/second));
        auto frame=route.draw(epoch+ns,world,shown);
        assert(frame.valid && frame.closed==outgoing && frame.next==incoming);
        assert(frame.storm==(ns==36*second+1));
        if(frame.storm){
            assert(world.time==261 && world.rain() && world.start==220 && world.end==460);
            world.stormNow();
        }
        if(incoming!=Done){
            assert(frame.tilt==55 && std::abs(frame.angle-30.*ns/second/36.)<1e-8);
            assert(frame.following==(incoming==Follow) && frame.inspect==frame.following);
        }
        return frame;
    };
    auto before=draw(36*second-1,Close,Close);
    assert(world.time==260 && world.rain() && world.start==220 && world.end==460);
    assert(before.zoom==26);
    auto rain=draw(36*second+1,Close,Close);
    assert(world.rain() && world.start==261 && world.end==501);
    assert(rain.focus && rain.focus->distance(close)==0);
    auto repeated=draw(36*second+2,Close,Close);
    assert(!repeated.storm && world.time==261 && world.start==261 && world.end==501);
    draw(45*second-1,Close,Close);
    const Point shown{2.25,-3.75};
    auto lost=route;
    assert(!lost.draw(epoch+45*second,world,std::nullopt).valid);
    auto follow=draw(45*second+20'000'000,Close,Follow,shown);
    assert(follow.selected==index && follow.zoom==10);
    assert(follow.focus && follow.focus->distance(shown)==0);
    auto missing=route;
    assert(!missing.draw(epoch+46*second,world,std::nullopt).valid);
    auto duplicate=world;
    duplicate.people[index].id=world.people[(index+1)%30].id;
    auto stale=route;
    assert(!stale.draw(epoch+46*second,duplicate,shown).valid);
    auto tracking=draw(67*second,Follow,Follow,Point{3,-4});
    assert(tracking.selected==index && tracking.zoom==10 && !tracking.focus);
    draw(90*second-1,Follow,Follow,Point{5,-6});
    auto town=draw(90*second+45'000'000,Follow,Town);
    assert(town.zoom==7 && town.focus && town.focus->distance({-13,0})<1e-8);
    auto middle=draw(112*second+second/2,Town,Town);
    assert(middle.focus && middle.focus->distance({0,0})<1e-8);
    // The failed run crossed the storm boundary at 260, one step behind
    // the ideal clock above. Both clocks must see the same camera path.
    auto late=preRoll();
    advance(late,260);
    late.stormNow();
    advance(late,354);
    assert(late.roofs()>0);
    auto delayed=route;
    for(int t:{130,131,132}){
        advance(late,224+t);
        const auto shot=delayed.draw(epoch+t*second,late,std::nullopt);
        const auto nominal=draw(t*second,Town,Town);
        assert(shot.valid && shot.next==Town && shot.zoom==7 && shot.focus);
        assert(nominal.focus && nominal.focus->distance(*shot.focus)<1e-8);
        assert(std::any_of(late.people.begin(),late.people.end(),[&](const auto& person){
            return !person.departed && person.work==180 && shot.focus->distance(person.site)<1e-8;
        }));
    }
    auto edge=draw(135*second-1,Town,Town);
    assert(edge.focus && edge.focus->distance({13,0})<1e-8);
    auto wide=draw(135*second,Town,Overview);
    assert(wide.zoom==3 && wide.focus && wide.focus->distance({0,0})==0);
    draw(180*second-1,Overview,Overview);
    draw(180*second+80'000'000,Overview,Done);
    assert(world.start==261 && world.end==501);
    SoundRoute skipped(actor,*site);
    skipped.draw(start,world,std::nullopt);
    skipped.draw(epoch,world,std::nullopt);
    assert(!skipped.draw(epoch+91*second,world,shown).valid);
    std::cout<<"Sound route: warmup, storm, close, follow, town and overview passed\n";
}
