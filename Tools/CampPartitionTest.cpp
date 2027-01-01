#include "../Source/Genisis/Civilization/CurrencyReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include "../Source/Genisis/UI/JourneyReview.h"
#include "../Source/Genisis/Environment/GroundCover.h"
#include <cassert>
#include <cstdio>
using namespace Clearing;

static void followCover(){
    // At 125 m the last grass cluster has faded. A cell straddling that
    // distance must still be submitted, even when its centre lies beyond it.
    using Meadow::groundDetail;
    assert(groundDetail(12499,12500,0,0,0));
    assert(!groundDetail(12501,12500,0,0,0));
    // Unlimited scenery still needs a shadow and projected-size test.
    assert(groundDetail(11000,0,11000,0,0));
    assert(groundDetail(20000,0,11000,45,1000));
    assert(!groundDetail(20001,0,11000,45,1000));
    assert(groundDetail(-3200,0,0,16,600));
    // Retreat and return, including the signed cell boundary at the origin.
    assert(Meadow::coverCell(-.1)==-1 && Meadow::coverCell(0)==0);
    assert(Meadow::coverCell(6399)==0 && Meadow::coverCell(6400)==1);
    assert(groundDetail(2200,12500,0,0,0));
    assert(!Meadow::withinView(-301,0,100,.5));
    assert(!Meadow::withinView(500,-400,50,.5));
    assert(Meadow::withinView(500,-300,50,.5));
    assert(Meadow::withinView(500,300,50,.5));
}

static std::vector<int> openingGroup(const Storm& world){
    assert(world.talking() && world.listener<0);
    std::vector<int> members;
    for(int i=0;i<world.size();++i)
        if(world.participant(i)) members.push_back(world.people[i].id);
    return members;
}

// Exercise the transport at a decision boundary and through offline transitions.
static void replayOffline(Storm world,int schema,int carrier=-1){
    world.replayInventory(schema);
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(world.snapshot(schema))<<'\n';
    auto frame=[&](char action){
        tape<<action<<' '<<world.time<<' '<<world.start<<' '<<world.end<<' '<<int(world.weather)<<' '
            <<world.intensity<<' '<<world.phaseIndex<<' '<<Replay::mask(world.controlled)<<' ';
    };
    const int limit=carrier>=0?300:200;
    for(int tick=0;tick<limit;++tick){
        if(carrier>=0 ? world.people[carrier].journey.finished>=0 : !world.talking() && world.time>=2) break;
        frame('S');
        tape<<Replay::mask(world.waiting)<<' '<<Replay::mask(world.fallback)<<" 0\n";
        world.step();
    }
    if(carrier>=0) assert(world.people[carrier].journey.delivered>0);
    else assert(world.time>=2);
    frame('E');
    tape<<std::quoted(world.snapshot(schema))<<'\n';
    Storm played;
    assert(Replay::play(tape,played));
    assert(played.snapshot(schema)==world.snapshot(schema));
}

// A silent final commitment closes the floor inside commit, before step runs.
static void silentCouncilHandoff(){
    Storm world(731,false,8);
    world.settle(3);
    const char* offers[]={"propose-water","propose-food","propose-scout"};
    int chairs[3]={-1,-1,-1};
    for(int c=0;c<3;++c){
        assert(world.talking() && world.listener<0 && world.meetingCamp==c);
        assert(world.session==c+1 && world.turn==0);
        chairs[c]=world.speaker();
        assert(chairs[c]>=0 && world.campOf(chairs[c])==c);
        for(int turn=0;turn<world.campSize(c);++turn){
            int actor=world.speaker();
            assert(actor>=0 && world.campOf(actor)==c && !world.workPlan[actor]);
            assert(world.commit(actor,{turn?"delegate":offers[c],c+2},
                                world.options(actor),"",world.people[chairs[c]].id));
        }
        world.step();
    }
    assert(!world.talking() && world.session==3);
    for(int c=0;c<3;++c) assert(world.council(c).leader==chairs[c]);
    for(int i=0;i<world.size();++i) assert(world.workPlan[i]==world.campOf(i)+2);
}

static void independentPlans(Storm world){
    std::vector<bool> represented(world.size());
    for(int tick=0;world.talking() && tick<200;++tick){
        if(int i=world.speaker();i>=0) represented[i]=true;
        world.step();
    }
    assert(!world.talking());
    for(bool spoke:represented) assert(spoke);
    for(auto& p:world.people){
        if(p.source>=0) world.release(p.id-1);
        p.task=Think;
        p.consent=true;
        p.tired=p.hunger=p.thirst=0;
    }
    for(int c=0;c<world.campCount();++c){
        auto& board=world.council(c);
        std::vector<int> members;
        for(int i=0;i<world.size();++i) if(world.campOf(i)==c) members.push_back(i);
        assert(members.size()>=2);
        int i=members[0],j=members[1],outside=0;
        while(outside<world.size() && world.sameCamp(i,outside)) ++outside;
        assert(outside<world.size());
        board.leader=i;
        world.workPlan[i]=c+1;
        auto& p=world.people[i];
        p.stone=1;
        assert(!world.offerStock(p.id,{outside+1},Storm::Good::Stone,1));
        assert(p.stone==1 && world.offerStock(p.id,{j+1},Storm::Good::Stone,1));
        assert(!world.reserveStock(outside+1,p.id));
        assert(world.reserveStock(j+1,p.id));
        int direction=0;
        while(direction<8 && (!world.reachable(world.waypoint(i,direction)) ||
              world.flooded(world.waypoint(i,direction)))) ++direction;
        assert(direction<8);
        Storm::GroupPlan proposal{p.id,c+1,{{p.id,4,direction,10,2}}};
        auto forged=proposal;
        forged.members[0].actor=outside+1;
        assert(!world.proposePlan(i,forged));
        assert(world.proposePlan(i,proposal));
        assert(world.scheduled(i));
        // Interrupt before the next council acts, with earlier claims still live.
        Storm resumed;
        assert(resumed.restore(world.snapshot()));
        assert(resumed.homeCamp==world.homeCamp && resumed.scheduled(i));
        assert(resumed.people[i].offer.claimant==j+1);
        assert(!resumed.reserveStock(outside+1,p.id));
        world=std::move(resumed);
    }
    Storm back;
    assert(back.restore(world.snapshot()));
    for(int c=0;c<world.campCount();++c){
        auto& board=back.council(c);
        assert(board.groupPlan.goal==c+1 && board.groupPlan.members.size()==1);
        assert(back.scheduled(board.leader));
        auto& offer=back.people[board.leader].offer;
        assert(offer.claimant>0 && back.sameCamp(board.leader,offer.claimant-1));
    }
}

// Keep the opening independent of later movement and encounters. Check the
// actual occupied seats, not a second copy of the centre-placement algorithm.
static void openingSeats(){
    for(int camps:{2,3}) for(auto biome:{Forest,Marsh,Ridge}) for(unsigned seed:{4u,97u,731u,1907u}){
        Storm world(seed,false,30,biome,false,2);
        world.settle(camps);
        for(int i=0;i<world.size();++i){
            auto pos=world.people[i].pos;
            assert(world.reachable(pos) && world.lakeBank(pos)>0 && !world.low(pos));
            for(int j=0;j<i;++j){
                assert(pos.distance(world.people[j].pos)>.01);
                if(!world.sameCamp(i,j)) assert(!world.hears(i,j) && !world.canChat(i,j));
            }
        }
    }
}

static void meetingPrivacy(){
    Storm world(731,false,30,Forest,false,2);
    world.settle(3);
    int seen=0;
    for(int tick=0;world.talking() && tick<400;++tick){
        if(int actor=world.speaker();actor>=0){
            int camp=world.meetingCamp;
            assert(world.listener<0 && world.campOf(actor)==camp);
            if(camp) assert(world.options(actor).find("campfire")==std::string::npos);
            seen|=1<<camp;
            for(int j=0;j<world.size();++j)
                assert(world.participant(j)==world.sameCamp(actor,j));
        }
        world.step();
        for(auto& line:world.transcript)
            for(int j=0;j<world.size();++j)
                if(line.audience.contains(j)) assert(world.sameCamp(line.actor,j));
    }
    assert(seen==7 && !world.talking());
    // Move everyone into sight. Foreign residents must still be excluded
    // when an actual party is assembled, even if they precede a local ally.
    for(auto& p:world.people){
        if(p.source>=0) world.release(p.id-1);
        p.task=Think;
        p.pos={};
        p.hunger=p.thirst=p.tired=0;
    }
    for(int c=0;c<3;++c){
        int chair=0;
        while(world.campOf(chair)!=c) ++chair;
        auto& board=world.council(c);
        board.leader=chair;
        board.nextParty=0;
        board.groupPlan={};
        auto crew=world.workParty(chair);
        assert(crew.size()>1);
        for(int j:crew) assert(world.sameCamp(chair,j));
    }
}

static void claimRecovery(){
    Storm world(731,false,8);
    world.settle(3);
    int ally=1,other=1;
    while(!world.sameCamp(0,ally)) ++ally;
    while(world.sameCamp(0,other)) ++other;
    world.people[0].stone=1;
    assert(world.offerStock(1,{ally+1},Storm::Good::Stone,1));
    assert(world.reserveStock(ally+1,1));
    auto old=world.snapshot(46);
    Storm legacy;
    assert(legacy.restore(old) && legacy.snapshot(46)==old);
    world.people[ally].basket=true;
    world.people[ally].stone=16;
    auto saved=world.snapshot();
    Storm loaded;
    assert(loaded.restore(saved) && loaded.snapshot()==saved);
    assert(!loaded.collectStock(other+1,1,true) && loaded.people[0].offer.claimant==ally+1);
    assert(loaded.people[ally].basket && loaded.people[ally].overloaded());
    for(int revoked:{0,ally}){
        auto invalid=world;
        invalid.people[revoked].consent=false;
        assert(!loaded.restore(invalid.snapshot()) && loaded.snapshot()==saved);
    }
    for(int claimant:{-1,0,other+1,world.size()+1}){
        auto invalid=world;
        auto& offer=invalid.people[0].offer;
        offer.permitted={claimant};
        offer.claimant=claimant;
        assert(!loaded.restore(invalid.snapshot()) && loaded.snapshot()==saved);
    }
    for(int bad:{-1,world.size()})
        assert(!world.sameCamp(bad,0) && !world.sameCamp(0,bad));
}

static void privateMarket(){
    Storm world;
    assert(currencyRefusal(world));
    Storm market;
    assert(market.restore(world.snapshot()));
    assert(currencyAgreement(market) && paymentMarket(market));
    int issuer=market.currency.issuer-1;
    int seller=issuer==0?1:0;
    assert(market.settleUnit(market.unitRequest(Storm::DepositUnit,issuer,issuer)));
    auto sale=market.unitRequest(Storm::OfferUnit,issuer,seller);
    assert(market.canRequestUnit(sale) && market.acceptsUnitOffer(issuer,seller));
    market.partitionCamps(2);
    if(market.sameCamp(issuer,seller)){
        int other=0;
        while(market.sameCamp(issuer,other)) ++other;
        std::swap(market.homeCamp[seller],market.homeCamp[other]);
    }
    assert(!market.sameCamp(issuer,seller));
    auto saved=market.snapshot();
    assert(!market.settleUnit(sale) && market.snapshot()==saved);
}

static void independentCharter(){
    Storm world(731,false,8);
    world.settle(2);
    std::vector<int> local,remote;
    for(int i=0;i<world.size();++i){
        (world.campOf(i)==0?local:remote).push_back(i);
        auto& p=world.people[i];
        p.trust=1;
        p.consent=p.pack=true;
        p.hunger=p.thirst=p.tired=.2;
        for(auto& tie:p.ties) tie.trust=tie.thanks=tie.anger=0;
    }
    for(int i:local) for(int j:remote) assert(!world.hears(i,j) && !world.canChat(i,j));

    // Stage bronze work at home without advancing either camp into contact.
    // The axe worker wins a tie between two equally trusted smiths.
    int maker=local[0],rival=local[1];
    for(int i:{maker,rival}){
        world.people[i].metalworking=true;
        ++world.people[i].smelts;
        ++world.freshBatches;
        world.history.batches.push_back({world.time,i});
    }
    world.bronzeJob(maker,Storm::History::Sticks);
    assert(!world.currencyReady() && world.nominateIssuer()==maker);
    world.people[remote[0]].ties[rival].trust=1;
    bool localNomination=world.nominateIssuer()==maker;

    // One completed sale per camp must not satisfy either camp's threshold.
    auto barter=[&](int buyer,int seller){
        world.people[buyer].gatherFood(world.time);
        Inventory::Batch stick{Inventory::Good::Stick,1};
        stick.species.add(Oak,1);
        world.people[seller].receiveStock(stick);
        assert(world.trade(buyer,seller,"barter-timber"));
    };
    barter(local[2],local[3]);
    assert(!world.currencyReady());
    barter(remote[2],remote[3]);
    bool separateExchanges=!world.currencyReady();
    assert(world.trade(local[3],local[2],"barter-timber"));
    assert(world.currencyReady());

    world.people[remote[1]].trust=0;
    assert(world.proposeCurrency());
    auto& charter=world.currency;
    bool localVotes=true,localAcceptance=true;
    for(int i:remote){
        if(charter.supporters.contains(i) || charter.opponents.contains(i)) localVotes=false;
        if(charter.accepts(world.people[i].id)) localAcceptance=false;
    }
    std::fprintf(stderr,"Camp isolation: local nomination=%d separate exchanges=%d local votes=%d local acceptance=%d\n",
                 localNomination,separateExchanges,localVotes,localAcceptance);
    assert(separateExchanges && localNomination && localVotes && localAcceptance);
    assert(charter.issuer==world.people[maker].id && charter.accepted==int(local.size()));

    // A second camp has two sales but must still demonstrate its own bronze work.
    int smith=remote[0],alternate=remote[1];
    assert(world.trade(remote[3],remote[2],"barter-timber"));
    assert(!world.currencyReady(1) && !world.proposeCurrency(1));
    for(int i:{smith,alternate}){
        auto& p=world.people[i];
        p.metalworking=true;
        ++p.smelts;
        ++world.freshBatches;
        world.history.batches.push_back({world.time,i});
    }
    assert(!world.currencyReady(1));
    world.bronzeJob(alternate,Storm::History::Brace);
    world.people[maker].ties[smith].trust=1;
    assert(world.currencyReady(1) && world.nominateIssuer(1)==alternate);
    for(int i:remote) world.people[i].trust=0;
    assert(!world.proposeCurrency(1));
    auto& other=world.council(1).currency;
    assert(other.opponents.contains(alternate) && !other.accepted && charter.adopted());
    for(int i:local) assert(!other.opponents.contains(i) && !other.accepts(i+1));

    // Account for staged smelts and use a recorded construction job for reload.
    world.deposits[0].units-=9*world.freshBatches;
    world.deposits[1].units-=world.freshBatches;
    for(int i:{maker,rival,smith,alternate}) world.people[i].bronze=10;
    world.history.bronze.job=Storm::History::Brace;
    world.history.localBronze[0].job=Storm::History::Brace;
    for(int i:remote) world.people[i].trust=1;
    world.turns=world.hold=0;
    auto opening=world.snapshot();
    Storm loaded;
    assert(loaded.restore(opening) && loaded.snapshot()==opening);
    assert(!loaded.council(1).currency.adopted() && loaded.currency.adopted());

    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(opening)<<'\n';
    auto frame=[&](char action){
        tape<<action<<' '<<world.time<<' '<<world.start<<' '<<world.end<<' '<<int(world.weather)<<' '
            <<world.intensity<<' '<<world.phaseIndex<<' '<<Replay::mask(world.controlled)<<' ';
    };
    frame('P');
    auto actorOffset=tape.str().size();
    tape<<alternate<<'\n';
    assert(world.proposeCurrency(1) && other.issuer==alternate+1 && other.accepted==int(remote.size()));
    assert(!world.canRequestUnit(world.unitRequest(Storm::DepositUnit,alternate,maker)));
    auto deposit=[&](int holder){
        auto q=world.unitRequest(Storm::DepositUnit,holder,holder);
        assert(world.settleUnit(q));
        frame('U');
        tape<<q.action<<' '<<q.actor<<' '<<q.peer<<' '<<q.sequence<<'\n';
    };
    deposit(alternate);
    assert(world.balance(alternate)==1 && !world.balance(maker) && !charter.reserve);
    deposit(maker);
    deposit(alternate);
    assert(world.balance(alternate)==2 && world.balance(maker)==1 && charter.reserve==1 && other.reserve==2);
    assert(world.receipts.size()==1 && world.council(1).receipts.size()==2);
    frame('E');
    auto saved=world.snapshot();
    tape<<std::quoted(saved)<<'\n';
    assert(loaded.restore(saved) && loaded.snapshot()==saved);
    Storm played;
    assert(Replay::play(tape,played) && played.snapshot()==saved);
    for(auto invalid:{std::string(),std::to_string(smith),std::to_string(maker),std::to_string(world.size()),std::string("0 1")}){
        auto bad=tape.str();
        bad.replace(actorOffset,bad.find('\n',actorOffset)-actorOffset,invalid);
        std::stringstream damaged(bad);
        assert(!Replay::play(damaged,played));
    }
    other.opponents.add(maker);
    assert(!loaded.restore(world.snapshot()) && loaded.snapshot()==saved);
    other.opponents.remove(maker);
    world.council(1).receipts.back().actor=maker;
    assert(!loaded.restore(world.snapshot()) && loaded.snapshot()==saved);
}

static void independentJourneys(bool original){
    int seed=original?CampUI::JourneyReview::originalSeed:CampUI::JourneyReview::seed;
    Storm world(seed,false,8,Forest,false,Storm::CampTerrain);
    world.historicalRooms=original;
    world.settle(2);
    CampUI::JourneyReview review;
    assert(review.observe(world) && !world.modelDecisions);
    if(original){
        // Check the original two-camp opening through the loaded return.
        // Continue from the migrated snapshot with ordinary current rules.
        auto prior=world.snapshot(73);
        assert(world.restore(prior) && world.snapshot(73)==prior && !world.historicalRooms);
    }
    const int traveller=review.traveller,local=review.local;
    const auto& carrier=world.people[traveller];
    const int actor=carrier.id,units=carrier.load,started=carrier.journey.started;
    assert(!world.sameCamp(traveller,local) && !carrier.reason.empty());
    assert(carrier.journey.units>=units && carrier.journey.seconds>0 && units>0);
    const auto saved=world.snapshot();
    int selected=traveller;
    auto follow=[&](const Storm& sim,int target,int direction){
        for(int i=0;i<sim.size() && selected!=target;++i)
            selected=CampUI::cycleResident(sim,selected,direction);
        assert(selected==target && sim.people[selected].id==world.people[target].id);
    };
    follow(world,local,1);
    follow(world,traveller,-1);
    assert(saved==world.snapshot());
    Storm resumed;
    assert(resumed.restore(saved) && resumed.snapshot()==saved);
    follow(resumed,local,-1);
    follow(resumed,traveller,1);
    replayOffline(resumed,Storm::CurrentSchema,selected);
    for(int tick=0;tick<300 && world.people[selected].journey.finished<0;++tick){
        world.step();
        resumed.step();
        for(int i=0;i<world.size();++i)
            if(world.sameCamp(i,local)) assert(!CampUI::distantTimber(world,world.people[i]));
    }
    const auto& receipt=resumed.people[selected].journey;
    assert(receipt.started==started && receipt.finished>started && receipt.delivered==units);
    assert(resumed.people[selected].id==actor && resumed.snapshot()==world.snapshot());
    std::fprintf(stderr,"Journey seed=%d actor=%d camp=%d local=%d camp=%d start=%d return=%d delivered=%d replay=PASS\n",
        seed,actor,world.campOf(selected)+1,world.people[local].id,world.campOf(local)+1,
        started,receipt.finished,receipt.delivered);
}

static void surveyBoundary(){
    Storm world(731,false,8,Forest,false,Storm::CampTerrain);
    world.settle(2);
    world.turns=0;
    world.leader=-1;
    auto& observer=world.people[0];
    observer.task=Walk;
    observer.pos={};
    world.facing[0]=0;
    world.woodland.clear();
    for(auto& tree:world.trees) tree.pos={-100,-100};
    world.trees[0].pos={Storm::sightRange+Storm::StandSurvey::margin-.1,.22};
    world.trees[1].pos={74.,0};
    world.refreshSurveys();
    world.surveying=true;
    observer.pos={Storm::StandSurvey::margin,0};
    assert(!world.sees(observer,{observer.pos.x+Storm::sightRange,0}));
    // A move before the deadline puts the second tree in range.
    observer.pos={70.,0};
    assert(!world.surveys[0].covers(observer.pos) && !world.sees(observer,{76.,0}));
    world.refreshSurveys();
    assert(world.surveys[0].covers(observer.pos));
    assert(world.sees(observer,{73.,0}));
    world.people[1].work=1;
    world.people[1].site={72.,0};
    assert(!world.sees(observer,{73.,0}));
    world.surveying=false;
    world.rebuildIndices();
    assert(world.surveys.empty());
}

static void regionalInterruption(){
    Storm world(731,false,8,Forest,false,Storm::CampTerrain);
    world.settle(2);
    world.turns=0;
    world.leader=-1;
    world.people[0].pos={100.,0};
    world.people[0].tired=world.people[0].thirst=world.people[0].hunger=.1;
    world.beasts={{{101,0},Storm::Bear}};
    world.refreshSurveys();
    assert(world.surveys[0].due>world.time && world.surveys[0].covers(world.people[0].pos));
    Storm reference=world;
    auto turn=[](Storm& s){
        s.beginEncounter(0,0,-1);
        assert(s.tactical() && s.turnActor()==0);
        s.controlled[0]=s.waiting[0]=true;
    };
    turn(world);
    turn(reference);
    for(int tick=0;tick<2;++tick){
        world.step();
        reference.step({},Storm::StandChecks::Exhaustive);
        assert(world.time==tick+1 && world.snapshot()==reference.snapshot());
    }
    assert(world.options(0)==reference.options(0));
    for(auto* s:{&world,&reference}){
        s->waiting[0]=false;
        assert(s->commit(0,{"guard",0},s->options(0)));
    }
    world.step();
    reference.step({},Storm::StandChecks::Exhaustive);
    assert(world.snapshot()==reference.snapshot());
}

// The tape advances the ordinary scheduler. Build its expected endpoint with
// exhaustive obstruction tests, including private knowledge and event order.
static void regionalReturn(){
    for(int version:{Storm::CampTerrain,Storm::ContinentalTerrain}) for(int camps:{2,3}){
        Storm full(731,false,8,Forest,false,version);
        full.settle(camps);
        int chair=full.speaker();
        full.people[chair].remember("I disagree about the distant timber");
        full.people[chair].injury=4;
        auto raw=full.snapshot();
        Storm scheduled;
        assert(scheduled.restore(raw));
        Replay tape;
        const auto path=L"Intermediate/RegionalReturn.replay";
        tape.begin(path,full);
        int selected=chair,away=0;
        while(full.sameCamp(chair,away)) ++away;
        bool reloaded=false;
        for(int tick=0;tick<240;tick++){
            tape.step(full);
            full.step({},Storm::StandChecks::Exhaustive);
            scheduled.step();
            if(tick==102){
                for(int n=0;n<scheduled.size() && selected!=away;++n)
                    selected=CampUI::cycleResident(scheduled,selected,1);
                assert(selected==away);
            }
            if(!reloaded && tick>102 && !scheduled.talking() && !scheduled.tactical() &&
               scheduled.surveys[chair].due>scheduled.time && scheduled.surveys[chair].covers(scheduled.people[chair].pos)){
                Storm resumed;
                assert(resumed.restore(scheduled.snapshot()));
                assert(resumed.surveys.empty());
                scheduled=std::move(resumed);
                reloaded=true;
            }
            if(tick==153) for(int n=0;n<scheduled.size() && selected!=chair;++n)
                selected=CampUI::cycleResident(scheduled,selected,-1);
            if(tick%20==0 || full.tactical() || full.talking())
                assert(full.snapshot()==scheduled.snapshot());
        }
        assert(reloaded && selected==chair && full.snapshot()==scheduled.snapshot());
        assert(tape.finish(full));
        std::ifstream input(path);
        Storm played;
        assert(Replay::play(input,played) && played.snapshot()==full.snapshot());
    }
}

int main(){
    silentCouncilHandoff();
    privateMarket();
    claimRecovery();
    meetingPrivacy();
    openingSeats();
    Storm original(731,false,8);
    original.settle();
    assert(openingGroup(original).size()==8);
    Storm legacy;
    assert(legacy.restore(original.snapshot(45)));
    assert(openingGroup(legacy)==openingGroup(original));

    assert(legacy.campCount()==1 && legacy.snapshot(45)==original.snapshot(45));
    Storm full(731,false,PublicPopulation);
    full.settle(3);
    assert(full.size()==30 && full.campSize(0)==10 && full.campSize(1)==10 && full.campSize(2)==10);
    Storm loaded;
    assert(loaded.restore(full.snapshot()) && loaded.homeCamp==full.homeCamp);
    assert(loaded.publicRoster() && loaded.campCount()==3);
    Storm explicitOne(731,false,8);
    explicitOne.settle(1);
    assert(explicitOne.snapshot(45)==original.snapshot(45));
    replayOffline(original,45);
    assert(!legacy.restore(original.snapshot(Storm::CurrentSchema+1)));

    for(int count:{2,3}){
        Storm world(731,false,8);
        world.settle(count);
        Storm repeat(731,false,8);
        repeat.settle(count);
        assert(world.homeCamp==repeat.homeCamp && world.campCount()==count);
        for(int c=0;c<count;++c)
            assert(world.campSize(c)>=8/count && world.campSize(c)<=(8+count-1)/count);
        replayOffline(world,46);
        independentPlans(world);
        assert(world.size()==8);
        const auto group=openingGroup(world);
        if(group.size()<8/count || group.size()>(8+count-1)/count){
            std::fprintf(stderr,"%d camps: opening meeting includes %zu of 8 residents\n",count,group.size());
            return 1;
        }
        const int actor=world.speaker();
        assert(actor>=0 && world.participant(actor));
        world.people[actor].remember("Private water survey");
        assert(world.commit(actor,{"propose-wood",1},world.options(actor),"Let's gather wood for shelter."));
        for(int i=0;i<world.size();++i)
            assert(world.transcript.back().audience.contains(i)==world.participant(i));

        Storm restored;
        assert(restored.restore(world.snapshot()));
        assert(openingGroup(restored)==group);
        assert(restored.homeCamp==world.homeCamp && restored.campCount()==count);
        assert(restored.snapshot()==world.snapshot());
        assert(world.snapshot(45).empty());
        auto bad=world;
        bad.otherCouncils[0].leader=actor;
        assert(!restored.restore(bad.snapshot()));
        assert(restored.snapshot()==world.snapshot());
        int outsider=0;
        while(world.sameCamp(actor,outsider)) ++outsider;
        assert(world.people[outsider].story==repeat.people[outsider].story);
        for(int i=0;i<world.size();++i){
            assert(restored.people[i].id==world.people[i].id);
            assert(restored.people[i].story==world.people[i].story);
        }
    }
    independentCharter();
    independentJourneys(true);
    independentJourneys(false);
    followCover();
    surveyBoundary();
    regionalInterruption();
    regionalReturn();
}
