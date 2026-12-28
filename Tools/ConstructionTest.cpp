#include "../Source/Genisis/Storm.h"
#include <iostream>
#include <cassert>
using namespace Clearing;
// The same physical layout is soft marsh on 731 and firm ground on 97.
static Storm cleared(int count=2,int seed=97){
    Storm s(seed,false,count);
    s.settle();
    s.turns=0;s.beasts.clear();s.woodland.clear();
    for(auto& tree:s.trees) tree.pos={36,40};
    s.trees[0]={{10,0},6,-1,Oak,0}; // original controlled six-log stand
    for(auto& p:s.people){
        p.site={};p.pos={1.,double(p.id)};p.seen=true;
        p.thirst=p.hunger=p.tired=0;
        p.discovered={0};p.discoveredMask[0]=true;
        s.facing[p.id-1]=0;
    }
    return s;
}
static void reservations(){
    auto s=cleared();
    auto& p=s.people[0];
    Point lot{8,8};
    auto marsh=cleared(2,731);
    assert(marsh.assessGround(lot).suitability<.34 && !marsh.survey(0,false,&lot).project.claimed());
    assert(s.assessGround(lot).suitability>=.34);
    auto pick=s.survey(0,false,&lot);
    assert(pick.project.claimed());
    auto second=s.survey(1,false,&lot);
    assert(second.project.claimed());
    auto old=s.trees[1].pos;
    for(auto spot:{lot,pick.project.entry(lot),pick.project.pile(lot),pick.project.local(lot,3.8)}){
        s.trees[1].pos=spot;
        auto before=s.snapshot();
        assert(!s.claim(0,pick) && before==s.snapshot());
    }
    s.trees[1].pos=old;
    assert(s.claim(0,pick) && !s.claim(1,second));
    assert(!s.fits(1,lot,pick.project));
    assert(s.reserveDelivery(0,0));
    p.task=Gather;
    assert(s.materials(0).reserved==1);
    p.pos=s.trees[0].pos;p.strength=55;
    s.step();
    assert(s.materials(0).transit==1 && !s.materials(0).reserved);
    p.pos=p.project.pile(lot);
    s.step();
    assert(s.materials(0).loose==1 && !p.load && s.trees[0].stock==5);
    p.task=Build;p.pos=p.project.entry(lot);
    for(int t=0;t<45;t++) s.advanceBuild(0);
    assert(p.work>30 && p.work<=54 && s.materials(0).used==1);
    s.release(0);
    assert(!s.constructionAnchor(0).active);
    auto before=s.snapshot();
    Storm saved;
    assert(saved.restore(before) && saved.snapshot()==before);
    for(int t=0;t<12;t++){s.step();saved.step();}
    assert(s.snapshot()==saved.snapshot());
    int salvage=s.materials(0).recoverable;
    int total=0;for(auto& t:s.trees) total+=t.stock;
    int load=p.load;
    s.retireSite(0,false);
    for(auto& t:s.trees) total-=t.stock;
    assert(-total==salvage+load && !p.project.claimed() && p.wood==0);
    auto barren=cleared(1);
    barren.trees[0].stock=0;
    assert(!barren.chooseSite(0) && !barren.people[0].project.claimed());
}
static void integrity(){
    using namespace Construction;
    GroundAssessment rock{},mud{};
    rock.stability=.97;rock.moisture=.1;rock.drainage=.9;rock.flood=.02;rock.slope=.1;rock.suitability=.94;
    mud.stability=.2;mud.moisture=.92;mud.drainage=.16;mud.flood=.68;mud.slope=.1;mud.suitability=.5;
    auto s=cleared(1);
    auto& p=s.people[0];
    auto& a=p.project;
    a.design=Byre;p.site={8,8};p.wood=6;p.task=Build;p.pos=a.entry(p.site);
    assert(s.constructionAnchor(0).active);
    int base=p.dexterity;
    p.dexterity=7;
    double novice=s.aptitude(0,Deck);
    p.tool=true;
    assert(s.aptitude(0,Deck)>novice);
    p.dexterity=base;p.skills[Timber]=true;a.practice=13;
    assert(s.aptitude(0,Deck)>novice+.2);
    a.risk=rock.hazard();
    double dry=Storm::wear(a,false,false);
    a.risk=mud.hazard();
    double unsafe=Storm::wear(a,false,false);
    assert(unsafe>dry);
    a.prepare=true;
    while(p.work<180) s.advanceBuild(0);
    assert(Storm::wear(a,false,false)<unsafe && a.reinforced);
    assert(s.shelter(0).capacity==2 && s.shelter(0).occupants==1 && s.shelter(0).roof==1);
    a.reinforced=false;
    for(int t=0;t<4;t++){s.time+=30;s.inspectStructure(0);}
    assert(a.condition<.72 && a.condition>0);
    auto evacuated=s;
    evacuated.people[0].project.condition=.22;
    auto unsafeRoof=evacuated.shelter(0);
    if(unsafeRoof.capacity || unsafeRoof.roof || unsafeRoof.protection){
        std::cerr<<"FAIL unsafe roof reports "<<unsafeRoof.roof<<" cover, "<<unsafeRoof.protection<<" protection\n";
        std::exit(1);
    }
    auto doomed=s;
    p.sticks=2;p.task=Build;
    for(int j=0;j<24;j++) s.advanceBuild(0);
    assert(a.condition>.9 && a.repaired && p.sticks==1);
    for(int t=0;t<32;t++){doomed.time+=30;doomed.inspectStructure(0);}
    assert(!doomed.people[0].project.claimed() && !doomed.shelter(0).capacity);
    assert(doomed.trees.back().stock==int(6*plans[Byre].salvage));
}

static void teamwork(){
    auto s=cleared();
    auto& p=s.people[0];auto& q=s.people[1];
    Point lot{8,8};
    assert(s.claim(0,s.survey(0,false,&lot)));
    assert(s.canHaul(0,1,0) && s.reserveDelivery(0,0));
    s.startHaul(0,1,false);
    assert(s.materials(0).reserved==3 && !s.reserveWood(1,0));
    p.strength=80;q.strength=70;
    p.pos={10,-.82};q.pos={10,.82};
    s.step();
    assert(p.task==Carry && p.load==3 && q.task==Carry);
    Storm loaded;
    assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    loaded.release(0);
    assert(loaded.trees.back().stock==3 && loaded.trees[0].owner<0 && !loaded.people[0].load);
    p.pos=p.project.pile(p.site);q.pos=p.project.local(p.site,3.8,.85);
    s.step();
    assert(p.wood==3 && !p.load && q.helped==0 && p.guest==1 && q.bed==0);
    assert(s.materials(0).loose+s.materials(0).used+s.trees[0].stock==6);
}
static void sleepingPlaces(){
    Storm s(731,false,3,Marsh);
    auto& host=s.people[0];
    host.site={0,4};
    host.wood=6;
    host.work=179;
    for(auto& p:s.people){
        p.pos={1,double(p.id)};
        p.task=Think;
        s.controlled[p.id-1]=true;
    }
    assert(!s.spareBed(0) && !s.shelter(0).capacity && s.place(0)<0);
    host.work=180;
    auto& beds=s.kit[host.house].capacity;
    beds=1;
    host.priorityUntil=s.time+30;
    assert(!s.spareBed(0)); // The owner will return after guest priority expires.
    host.work=0;
    host.wood=0;
    s.people[1].pos=host.pos;
    assert(!s.canHaul(0,1,0)); // A haul pledge also needs room for two.
    beds=2;
    assert(s.canHaul(0,1,0));
    host.work=180;
    host.wood=6;
    auto flooded=s;
    flooded.stormNow();
    assert(!flooded.spareBed(0) && !flooded.canOffer(0,1,"invite"));
    assert(s.canOffer(0,1,"invite") && s.canOffer(0,2,"invite"));
    assert(s.executeOffer(0,1,"invite") && !s.executeOffer(0,2,"invite"));
    // A delayed response may reach the simulation after the offer list changed.
    assert(s.interact(2,0,Invite));
    assert(s.agreements.back().outcome==-1);
    assert(host.guest==1 && s.people[1].bed==0 && s.people[2].bed<0);
    assert(s.place(0)<0 && s.place(1)==0 && s.shelter(0).occupants==1);
    s.time=host.priorityUntil;
    Storm loaded;
    assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    assert(loaded.place(0)==0 && loaded.place(1)==0 && loaded.place(2)<0);
    auto room=loaded.dwellingOccupancy(0);
    assert(room.owner==0 && room.guest==1 && room.capacity==2 && room.occupants()==2);
    assert(loaded.shelter(0).occupants==2 && !loaded.spareBed(0));
    loaded.stormNow();
    assert(loaded.flooded(host.site));
    auto closed=loaded.dwellingOccupancy(0);
    assert(closed.flooded && closed.owner<0 && closed.guest<0 && !closed.capacity);
    assert(!loaded.shelter(0).capacity && !loaded.shelter(0).occupants);
    assert(loaded.place(0)<0 && loaded.place(1)<0);
    loaded.time=loaded.end;
    assert(loaded.place(0)==0 && loaded.place(1)==0);
    // A guest with their own roof counts in exactly one home.
    auto& guest=loaded.people[1];
    guest.wood=6;
    guest.work=180;
    assert(loaded.dwellingOccupancy(1).owner<0 && loaded.shelter(1).occupants==0);
    loaded.people[0].project.condition=.22;
    assert(!loaded.shelter(0).capacity && loaded.place(0)<0 && loaded.place(1)==1);
    assert(loaded.dwellingOccupancy(1).owner==1 && loaded.shelter(1).occupants==1);
    // A one-place save with an old priority promise must never admit both.
    beds=1;
    s.time=host.priorityUntil-1;
    assert(s.place(0)<0 && s.place(1)==0 && s.shelter(0).occupants==1);
    ++s.time;
    assert(s.place(0)==0 && s.place(1)<0 && s.shelter(0).occupants==1);
}
static void legacy(){
    Storm old(731,false,1,Forest,false,1); // schema 17 only had generators 0 and 1
    old.settle();
    auto& p=old.people[0];
    p.work=74;p.wood=6;p.task=Build;
    Record out;
    out.data<<"Genisis 2 17 0 0 ";
    old.archive(out,17);
    Storm loaded;
    assert(loaded.restore(out.data.str()+" EndOfCamp"));
    assert(loaded.snapshot()==old.snapshot() && loaded.people[0].work==74);
}
static void recoverTogether(){
    auto s=cleared();
    auto& p=s.people[0];
    auto& q=s.people[1];
    Point lot{8,8};
    assert(s.claim(0,s.survey(0,false,&lot)));
    p.strength=80;q.strength=70;
    Point cache{10,0};
    s.trees[0].pos={36,40};
    int id=int(s.trees.size());
    s.trees.push_back({cache,3,-1});
    s.indexStand(id);
    p.discovered.push_back(id);
    p.discoveredMask.push_back(true);
    q.discoveredMask.push_back(false);
    assert(s.reserveDelivery(0,id));
    s.startHaul(0,1,false);
    p.pos={10,-.82};q.pos={10,.82};
    for(int t=0;t<12 && p.task==Lift;t++){
        s.step();
        assert(p.pos.distance(q.pos)>=Storm::spacing);
    }
    if(p.task!=Carry || q.task!=Carry || p.load!=3 || s.trees[id].stock!=0){
        std::cerr<<"Both carriers waiting for one drop, load="<<p.load<<" stock="<<s.trees[id].stock<<"\n";
        std::exit(1);
    }
}

static void blockedEntrance(){
    auto s=cleared(1);
    Point lot{8,8};
    auto pick=s.survey(0,false,&lot);
    assert(pick.project.claimed());
    s.trees.push_back({lot,3,-1});
    s.indexStand(int(s.trees.size())-1);
    const bool buried=s.fits(0,lot,pick.project);
    assert(!buried);
    s=cleared(1,731); // Retain the recorded navigation seed for the pinch.
    auto& p=s.people[0];
    p.project.design=Construction::Byre;
    p.site={-3.47,11.3566};
    p.pos={-1.20612,10.8084};
    s.trees[0].pos={-1,10};
    const auto start=p.pos;
    for(int tick=0;tick<20;tick++){
        auto previous=p.pos;
        bool arrived=s.navigate(p,{-16,4},1.);
        assert(Storm::misses(previous,p.pos,p.site,Storm::houseRadius));
        assert(Storm::misses(previous,p.pos,s.trees[0].pos,Storm::trunk));
        if(arrived) return;
    }
    std::cerr<<"Blocked between trunk and claimed lot, moved "<<p.pos.distance(start)<<" m\n";
    std::exit(1);
}

int main(){
    sleepingPlaces();
    blockedEntrance();
    recoverTogether();
    teamwork();
    legacy();
    reservations();
    integrity();
    for(bool skilled:{false,true}){
        auto study=cleared(1);
        auto& p=study.people.front();
        p.project.design=Construction::Byre;p.wood=6;p.task=Build;p.site={8,8};
        p.pos=p.project.entry(p.site);
        p.strength=p.dexterity=p.skill=p.stamina=skilled?32:12;
        p.tool=skilled;p.project.practice=skilled?14:0;
        p.skills[Timber]=p.skills[Rope]=p.skills[Masonry]=skilled;
        int elapsed=0;
        while(p.work<180 && ++elapsed<500) study.advanceBuild(0);
        std::cout<<(skilled?"Trained":"Novice")<<" direct work "<<elapsed<<" s, defects "<<p.project.defects<<"\n";
        assert(p.work==180 && (skilled?elapsed<150:elapsed>150));
    }
    Storm world(473,false,8);
    world.settle();
    for(auto& p:world.people) if(!p.seen && p.site.distance({})>0){
        std::cerr<<"FAIL: preassigned lot before first observation or choice\n";
        return 1;
    }
    bool staged=false,reloaded=false;
    Storm twin;
    assert(twin.restore(world.snapshot()));
    for(int tick=0;tick<3000;++tick){
        world.step();twin.step();
        if(tick%100==0) assert(world.snapshot()==twin.snapshot());
        for(auto& p:world.people) if(!reloaded && p.work>34 && p.work<52 && p.task==Build){
            auto middle=world.snapshot();
            assert(twin.restore(middle) && twin.snapshot()==middle);
            reloaded=true;
        }
        for(auto& p:world.people) staged|=p.work>0 && p.wood>0 && p.wood<6;
    }
    assert(staged && world.roofs()>0);
    assert(reloaded && world.snapshot()==twin.snapshot());
    std::set<int> types;
    for(auto& p:world.people) if(p.project.claimed()){
        types.insert(p.project.design);
        for(auto& q:world.people) if(q.project.claimed() && p.id!=q.id)
            assert(p.site.distance(q.site)>Storm::houseRadius*2);
    }
    assert(types.size()>1);
    std::cout<<"Construction PASS: claims, carriage, phases, reload, wear and repairs. Roofs "<<world.roofs()<<"\n";
}
