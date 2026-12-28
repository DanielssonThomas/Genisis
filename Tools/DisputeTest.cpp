#include "../Source/Genisis/Inventory/DisputeReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

static void historicalReplay(){
    auto s=barterClearing();
    assert(s.commit(0,{"hire-wood",2},s.options(0)));
    assert(s.commit(1,{"accept",1},s.options(1)));
    s.time=s.people[0].offer.deadline-1;
    Replay tape;
    std::stringstream recording;
    recording<<"ClearingReplay 7 "<<std::quoted(s.snapshot(33))<<'\n';
    tape.out.open("Intermediate/DisputeReplay.txt");
    tape.step(s);
    s.replayBeforeDisputes=true;
    s.step();
    assert(!s.openCut(0,1));
    tape.input(s,'E');
    tape.out<<std::quoted(s.snapshot(33))<<'\n';
    tape.out.close();
    std::ifstream events("Intermediate/DisputeReplay.txt");
    recording<<events.rdbuf();
    Storm replayed;
    assert(Replay::play(recording,replayed) && !replayed.replayBeforeDisputes);
}

static void interruptions(){
    auto s=barterClearing();
    assert(s.commit(0,{"hire-wood",2},s.options(0)));
    assert(s.commit(1,{"accept",1},s.options(1)));
    Storm interrupted=s;
    interrupted.release(1);
    assert(!interrupted.openCut(0,1) && interrupted.people[0].provisions==1);
    auto separated=s;
    separated.people[0].pos={-10,0};
    separated.time=separated.people[0].offer.deadline;
    separated.tendOffer(separated.people[0]);
    assert(!separated.openCut(0,1) && separated.people[0].provisions==1);
    auto hungry=s;
    hungry.people[1].hunger=1;
    hungry.time=hungry.people[0].offer.deadline;
    hungry.tendOffer(hungry.people[0]);
    assert(!hungry.openCut(0,1) && hungry.people[0].provisions==1);
    s.people[1].consent=false;
    s.time=s.people[0].offer.deadline;
    s.tendOffer(s.people[0]);
    assert(!s.openCut(0,1) && s.people[0].provisions==1);
}

int main(){
    historicalReplay();
    interruptions();
    Storm s;
    assert(missedCut(s));
    assert(!s.agreements.empty());
    Storm malformed=s,refused;
    malformed.agreements.back().outcome=-2;
    assert(!refused.restore(malformed.snapshot()));
    malformed=s;
    malformed.promise(1,0,TimberDispute);
    assert(!refused.restore(malformed.snapshot()));
    malformed=s;
    malformed.agreements.back().from=0;
    assert(!refused.restore(malformed.snapshot()));
    auto& buyer=s.people[0];
    auto& worker=s.people[1];
    double lost=buyer.ties[1].trust;
    assert(lost<0 && !buyer.sticks && !worker.provisions && !worker.payer);
    assert(!s.canTrade(0,1,"hire-wood") && !s.canTrade(0,1,"barter-timber"));
    assert(!s.repayCut(2,0) && !s.repayCut(1,2));
    Storm copy;
    assert(copy.restore(s.snapshot()));
    assert(copy.openCut(0,1));
    assert(!copy.canTrade(0,1,"barter-timber"));
    copy.people[1].pos={-10,0};
    assert(!copy.repayCut(1,0));
    copy.people[1].pos=copy.people[0].pos;
    assert(copy.offerStock(2,{3},Storm::Good::Stick,2));
    assert(!copy.repayCut(1,0));
    assert(copy.revokeStock(2));
    auto prompt=copy.options(1);
    Replay tape;
    tape.begin(L"Intermediate/RepayReplay.txt",copy);
    assert(copy.commit(1,{"repay-stick",1},prompt));
    tape.validated(copy,1,{"repay-stick",1},"repay");
    copy.recordReflection(1,"repay-stick","");
    copy.decision(1,"Local","repay");
    assert(tape.finish(copy));
    std::ifstream in("Intermediate/RepayReplay.txt");
    Storm played;
    assert(Replay::play(in,played) && played.snapshot()==copy.snapshot());
    assert(!copy.openCut(0,1) && copy.people[0].ties[1].trust>lost);
    assert(copy.people[0].packWood.count[Oak]==1 && copy.people[1].packWood.count[Oak]==1);
    Storm settled;
    assert(settled.restore(copy.snapshot()));
    settled.controlled[0]=settled.controlled[1]=true;
    for(int tick=0;tick<5;++tick) settled.step();
    assert(settled.canTrade(0,1,"barter-timber"));
    auto before=settled.snapshot();
    assert(!settled.repayCut(1,0) && !settled.commit(1,{"repay-stick",1},prompt));
    assert(before==settled.snapshot());

    s.controlled[0]=s.controlled[1]=false;
    worker.giving=1;
    s.step();
    assert(!s.openCut(0,1) && buyer.sticks==1 && worker.sticks==1);
    std::cout<<"Dispute passed\n";
}
