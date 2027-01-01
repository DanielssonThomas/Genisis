#include "../Source/Genisis/Construction/TerritoryReview.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

static void localDispute(){
    Storm world;
    assert(Construction::territoryOpening(world));
    auto& owner=world.people[0];
    auto& guest=world.people[1];
    auto& miner=world.people[2];
    owner.pos=guest.pos=world.people[3].pos={-190,-190};
    assert(world.grantSite(0,0,{2},Storm::Pass));
    assert(Construction::workTin(world) && miner.tin==1);
    assert(world.incidents.empty());

    guest.pos=miner.pos;
    const auto trust=owner.ties[2].trust;
    const auto outsider=world.options(3);
    assert(Construction::workTin(world) && miner.tin==2);
    assert(world.incidents.size()==1);
    assert(world.options(3)==outsider && owner.ties[2].trust==trust);
    owner.pos=miner.pos;
    assert(!world.commit(0,{"challenge-use",3},world.options(0)));
    assert(world.commit(1,{"report-use",1},world.options(1)));
    guest.job={};
    assert(!world.commit(1,{"report-use",1},world.options(1)));
    Storm tolerated=world;
    assert(tolerated.commit(0,{"tolerate-use",3},tolerated.options(0)));
    assert(tolerated.people[0].ties[2].trust==trust && !tolerated.permits(0,2,Storm::Extract));
    assert(tolerated.holdsTitle(0,0) && !tolerated.holdsTitle(0,2));
    assert(tolerated.grantSite(0,0,{2},Storm::Extract));
    assert(world.commit(0,{"challenge-use",3},world.options(0)));
    owner.job={};
    assert(owner.ties[2].trust<trust);
    miner.sticks=2;
    miner.packWood.add(Oak,2);
    const int held=owner.sticks;
    Storm autonomous=world;
    autonomous.controlled.fill(false);
    autonomous.people[2].giving=.9;
    assert(autonomous.tryOfflineUse(2) && autonomous.incidents.empty());
    assert(autonomous.people[2].sticks==1 && autonomous.people[0].sticks==held+1);
    Storm resumed;
    assert(resumed.restore(world.snapshot()));
    resumed.controlled.fill(true);
    assert(resumed.commit(2,{"make-amends",1},resumed.options(2)));
    resumed.people[2].job={};
    assert(resumed.restore(resumed.snapshot()));
    resumed.controlled.fill(true);
    assert(!resumed.commit(2,{"make-amends",1},resumed.options(2)));
    assert(resumed.people[2].sticks==1 && resumed.people[0].sticks==held+1);
    assert(resumed.people[0].ties[2].trust>owner.ties[2].trust);
    assert(Construction::workTin(tolerated));
    assert(tolerated.incidents.empty());
}

static void formerBuilder(){
    Storm world;
    assert(Construction::territoryOpening(world));
    assert(world.approveTitle(0,0,2,true,true));
    assert(world.holdsTitle(0,2) && !world.permits(0,0,Storm::Extract));
    auto& builder=world.people[0];
    builder.discover(Pack);
    builder.discover(StoneAxe);
    world.observe(builder);
    assert(world.mineOre(0,1));
    for(int tick=0;tick<Storm::metalSeconds(Storm::MineTin);++tick) world.advanceMetal(0);
    assert(builder.tin==1 && world.incidents.size()==1);
    assert(world.incidents[0].actor==0 && world.incidents[0].site==0);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    loaded.controlled.fill(true);
    assert(loaded.commit(2,{"challenge-use",1},loaded.options(2)));
}

static void constructionUse(){
    for(bool existing:{true,false}) for(bool granted:{false,true}){
        Storm s;
        if(existing) assert(Construction::territoryOpening(s));
        else{
            assert(Construction::furnishedLodge(s,47,false));
            s.homeCamp={0,0,1,1};
            s.otherCouncils.resize(1);
            s.history.localBronze.resize(2);
        }
        auto& builder=s.people[2];
        auto& owner=s.people[0];
        if(existing){
            Point lot{-2,22};
            // The larger room cannot use this parcel. Keep the original
            // incident and grants on the historical reservation.
            auto saved=s.snapshot();
            assert(!s.survey(2,false,&lot).project.claimed() && s.snapshot()==saved);
            s.historicalRooms=true;
            auto plan=s.survey(2,false,&lot);
            assert(plan.project.claimed() && s.claim(2,plan));
            s.historicalRooms=false;
            assert(!builder.project.spacious && builder.site.distance(lot)==0);
        }else{
            // A second camp can still find a clear parcel in the same
            // region. Physical eligibility does not confer alteration rights.
            builder.pos={-15,-12};
            s.facing[2]=0;
            builder.hunger=builder.thirst=builder.tired=0;
            s.observe(builder);
            Storm::Lot plan;
            for(int x=-14;x<0 && !plan.project.claimed();++x)
                for(int y=-12;y<0 && !plan.project.claimed();++y){
                    Point candidate{double(x),double(y)};
                    plan=s.survey(2,false,&candidate);
                }
            assert(plan.project.claimed() && s.claim(2,plan) && builder.project.spacious);
        }
        assert(Storm::claimCell(builder.site)==Storm::claimCell(owner.site));
        builder.wood=1;
        builder.deliveries[0]=Oak;
        builder.task=Build;
        owner.pos=builder.pos=builder.project.entry(builder.site);
        if(!existing) s.facing[0]=atan2(builder.site.y-owner.pos.y,builder.site.x-owner.pos.x);
        assert(s.sees(owner,builder.site) && s.sees(owner,builder.pos));
        assert(s.grantSite(0,0,{2},granted?Storm::Alter:Storm::Pass));
        for(int tick=0;tick<6;++tick) s.advanceBuild(2);
        assert(builder.work>0);
        builder.task=Think;
        assert(s.canDiscussUse(0,2));
        assert(s.incidents.empty()==granted);
        assert(s.commit(0,{"challenge-use",3},s.options(0))==!granted);
    }
}

int main(){
    formerBuilder();
    constructionUse();
    localDispute();
    Storm world;
    assert(Construction::territoryOpening(world));
    auto& host=world.people[0];
    auto& miner=world.people[2];
    auto [x,y]=Storm::claimCell(host.site);
    assert(!world.canRecognize(-1,2) && !world.canRecognize(0,world.size()));
    assert(!world.commit(0,{"recognize-claim",3},world.options(0)));
    assert(world.regionClaim(x,y).status()=="Claimed");
    assert(world.regionClaim(x+1,y).status()=="Unclaimed");
    assert(Construction::workTin(world));
    assert(world.regionClaim(x,y).status()=="Claimed");
    assert(Construction::workTin(world));
    assert(miner.tin==2);
    assert(world.regionClaim(x,y).status()=="Disputed");
    assert(world.commit(0,{"recognize-claim",3},world.options(0)));
    host.job={};
    assert(!world.commit(0,{"recognize-claim",3},world.options(0)));
    assert(world.grantSite(0,0,{2},Storm::Pass));
    assert(world.regionClaim(x,y).status()=="Disputed");
    assert(world.grantSite(0,0,{2},Storm::Extract,world.time+30));
    const auto before=world.snapshot();
    assert(world.regionClaim(x,y).status()=="Shared");
    assert(world.snapshot()==before);
    Storm loaded;
    assert(!before.empty() && loaded.restore(before) && loaded.snapshot()==before);
    assert(loaded.regionClaim(x,y).status()=="Shared" && loaded.regionClaim(x,y).recognized.contains(1));
    loaded.time+=30;
    assert(loaded.regionClaim(x,y).status()=="Disputed");
    host.work=0;
    assert(world.regionClaim(x,y).status()=="Claimed");
    miner.departed=true;
    assert(world.regionClaim(x,y).status()=="Unclaimed");
    assert(!world.commit(0,{"recognize-claim",3},world.options(0)));
    std::cout<<"Territory checks passed\n";
}
