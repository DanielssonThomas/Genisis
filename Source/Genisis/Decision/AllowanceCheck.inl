// No external transport or clock sleeps. The same scheduler and serializer
// used in play handle the burst, replanning, handoff and tactical fallback.
bool Council::allowanceFixtures(){
    auto gate=[](bool result,const TCHAR* caseName){
        if(!result) UE_LOG(LogTemp,Error,TEXT("Daily calls check failed: %s"),caseName);
        return result;
    };
    Storm world(731,false,9,Forest,false,Storm::CampTerrain);
    world.settle(3);
    world.turns=0;
    world.meetingCamp=2;
    world.beasts.clear();
    for(int c=0;c<3;c++) world.council(c).leader=-1;
    for(auto& p:world.people){
        p.task=Think;
        p.thirst=.55;
        p.hunger=p.tired=.1;
        p.water=1;
    }
    world.allowance.limit=3;
    Council burst;
    burst.Locked=false;
    burst.Global=TEXT("fixture");
    burst.Models.Add(burst.Global);
    int deliveries=0;
    burst.FixtureTransport=[&](int actor,int serial){
        ++deliveries;
        Reply answer;
        answer.Actor=actor+1;
        answer.Serial=serial;
        answer.Action={"drink",0};
        return MakeFulfilledPromise<Reply>(MoveTemp(answer)).GetFuture();
    };
    for(int tick=0;tick<7;++tick){
        burst.Next=0;
        if(!burst.advance(world,true)) return gate(false,TEXT("bursty continuous tick"));
    }
    UE_LOG(LogTemp,Display,TEXT("Daily service time=%d camps=%d sent=%d launches=%d applied=%d blocked=%d"),
        world.time,world.campCount(),burst.Calls,deliveries,world.modelDecisions,burst.Blocked);
    if(!gate(world.campCount()==3 && burst.Calls==3 && deliveries==3 && world.modelDecisions==3 &&
        world.allowance.spent(world.time)==3 && !burst.Blocked,TEXT("one shared limit"))) return false;
    for(int c=0;c<3;++c){
        auto row=world.allowance.on(world.time,c);
        UE_LOG(LogTemp,Display,TEXT("Daily burst camp=%d calls=%d deferred=%lld"),c+1,row.calls,row.deferred);
        if(!gate(row.calls==1 && row.deferred>0,TEXT("equal priority service"))) return false;
    }
    const auto checkpoint=world.snapshot();
    Council restored;
    Storm copy;
    if(!gate(copy.restore(checkpoint),TEXT("restore camp burst"))) return false;
    for(int tick=0;tick<30;++tick){
        if(!burst.advance(world,true) || !restored.advance(copy,true)) return false;
    }
    if(!gate(copy.time==world.time && world.time>=30 && burst.Calls==3 && !restored.Calls,
               TEXT("rules continued"))) return false;
    // The local rules run in the same order after reload, without a provider.
    Storm first,second;
    if(!first.restore(checkpoint) || !second.restore(checkpoint)) return false;
    Council offline;
    offline.ForcedOffline=true;
    for(int tick=0;tick<32;tick++){
        if(!offline.advance(first,true)) return false;
        second.step();
    }
    if(!gate(first.snapshot()==second.snapshot() && first.time>copy.time && !offline.Calls,
        TEXT("deterministic offline steps"))) return false;
    // The local handoff can spend the final slot during a fractional frame,
    // but repeated handoffs cannot advance time, bill a second actor or
    // manufacture rules fallbacks while the game is paused.
    Storm shortQueue;
    Council handoff;
    if(!queuedFixture(shortQueue,handoff)) return false;
    shortQueue.allowance.limit=1;
    handoff.Next=0;
    for(int frame=0;frame<4;++frame) handoff.serviceLocalQueue(shortQueue);
    if(!gate(handoff.Calls==1 && shortQueue.time==1 && shortQueue.allowance.spent(1)==1 &&
        !shortQueue.allowance.on(1,0).deferred,TEXT("between-tick admission"))) return false;
    if(!handoff.advance(shortQueue,true) || handoff.Calls!=1 || shortQueue.allowance.on(1,0).deferred!=1)
        return gate(false,TEXT("between-tick fallback"));
    // A single prompt covers a sighting. The second witness can still walk.
    Storm village(731,false,4);
    village.settle();village.turns=0;village.leader=-1;
    village.allowance.limit=2;
    if(!village.accountRequest(2,true)) return false;
    village.beasts.clear();
    Council witnesses;
    witnesses.Locked=false;witnesses.Global=TEXT("fixture");
    witnesses.Models.Add(witnesses.Global);
    witnesses.Next=FPlatformTime::Seconds()+100;
    for(int actor:{2,3}){
        auto& scout=village.people[actor];
        scout.task=Walk;
        scout.pos={100.,double(actor)};
        village.destination[actor]={190.,double(actor)};
        scout.thirst=scout.hunger=scout.tired=.1;
        village.facing[actor]=0;
    }
    witnesses.advance(village,true);
    village.beasts={{{107,2},Storm::Boar}};
    for(int actor:{2,3}) village.observe(village.people[actor]);
    // Persist the sighting while two routine choices are ahead of it. Both
    // fresh admission after restore and the live queue must elect actor 2.
    const auto sighting=village.snapshot();
    Council replayed;
    Storm reloaded;
    if(!reloaded.restore(sighting) || reloaded.allowance.spent(reloaded.time)!=1 ||
       reloaded.allowance.last!=2 || DecisionSchedule::threat(reloaded,2)<0 ||
       !reloaded.boundary(0) || !reloaded.boundary(1)) return gate(false,TEXT("urgent queue saved"));
    replayed.Locked=false;replayed.Global=witnesses.Global;replayed.Models.Add(replayed.Global);
    TPromise<Reply> resumedShot;
    replayed.FixtureTransport=[&](int,int){return resumedShot.GetFuture();};
    replayed.advance(reloaded,true);
    auto sameWinner=replayed.Calls==1 && replayed.Active==2 && !replayed.Waiting[3] &&
        reloaded.allowance.spent(reloaded.time)==2 && reloaded.allowance.last==2;
    resumedShot.SetValue(Reply{});
    if(!gate(sameWinner,TEXT("urgent dispatch after reload"))) return false;
    TPromise<Reply> delayed;
    witnesses.FixtureTransport=[&](int,int){return delayed.GetFuture();};
    double initial=village.people[3].pos.x;
    witnesses.Next=0;
    witnesses.advance(village,true);
    auto shared=witnesses.Calls==1 && witnesses.Active==2 && village.allowance.last==2 &&
                !witnesses.Waiting[3] && village.people[3].pos.x>initial;
    delayed.SetValue(Reply{});
    if(!gate(shared && village.allowance.spent(village.time)==2,TEXT("one sighting dispatch"))) return false;
    // Urgent turns must also outrank broader camp rotation after reload.
    Storm priority(731,false,9,Forest,false,Storm::CampTerrain);
    priority.settle(3);priority.turns=0;priority.meetingCamp=2;
    priority.allowance.limit=2;
    if(!priority.accountRequest(0,true)) return false;
    priority.people[0].pos={100.,0};
    priority.beasts={{{101,0},Storm::Bear}};
    priority.beginEncounter(0,0,-1);
    Storm resumed;
    if(!resumed.restore(priority.snapshot())) return false;
    DecisionSchedule reporting;
    auto urgentOrder=[&](Storm& pending){
        int routine=0;
        while(routine<pending.size() && pending.sameCamp(0,routine)) ++routine;
        return routine<pending.size() && reporting.prefer(pending,0,routine,true) &&
            !reporting.prefer(pending,routine,0,true) && pending.allowance.spent(pending.time)==1 &&
            pending.allowance.last==0;
    };
    if(!gate(urgentOrder(priority) && urgentOrder(resumed),TEXT("urgent order restored"))) return false;
    // A corrective prompt is another request, even if the invalid answer
    // caused neither a step nor a validated choice.
    for(int available:{1,2}){
        Storm retry(731,false,9,Forest,false,Storm::CampTerrain);
        retry.settle(3);retry.turns=0;retry.meetingCamp=2;
        for(int c=0;c<3;c++) retry.council(c).leader=-1;
        retry.allowance.limit=available;
        auto& worker=retry.people[0];
        worker.task=Think;worker.thirst=.55;worker.water=1;
        worker.hunger=worker.tired=.1;
        retry.beasts.clear();
        Council repair;
        repair.Locked=false;repair.Global=TEXT("fixture");
        repair.Models.Add(repair.Global);
        for(int i=1;i<retry.size();++i) repair.Override[i].Empty();
        repair.FixtureTransport=[&](int actor,int token){
            Reply choice;
            choice.Actor=actor+1;choice.Serial=token;
            choice.Action={"drink",0};
            if(repair.Calls==1){
                choice.Action={"refuse",0};
                choice.Speech=TEXT("@Unseen @Other");
            }
            return MakeFulfilledPromise<Reply>(MoveTemp(choice)).GetFuture();
        };
        if(!repair.advance(retry,true) || repair.Calls!=1 || repair.advance(retry,true) ||
           repair.Correction[0].empty()) return gate(false,TEXT("correction requested"));
        if(!repair.advance(retry,true) || repair.Calls!=available ||
           retry.allowance.spent(retry.time)!=available) return gate(false,TEXT("correction charged"));
        if(available==2){
            if(!repair.advance(retry,true) || retry.modelDecisions!=1) return gate(false,TEXT("corrected action"));
        }else if(!repair.Correction[0].empty() || retry.modelDecisions || repair.Waiting[0] ||
                 !retry.allowance.on(retry.time,retry.campOf(0)).deferred) return gate(false,TEXT("correction denied"));
    }
    // A cap on this world never relaxes the strict promise to wait.
    Storm strictWorld;
    Council strictTest;
    if(!queuedFixture(strictWorld,strictTest)) return false;
    strictWorld.allowance.limit=1;
    if(!strictWorld.accountRequest(0,true)) return false;
    strictTest.Strict=true;
    strictTest.Next=0;
    int frozen=strictWorld.time;
    if(strictTest.advance(strictWorld,true) || strictTest.Calls!=1 || strictWorld.time!=frozen ||
       strictWorld.allowance.spent(frozen)!=1 || strictWorld.allowance.on(frozen,0).deferred)
        return gate(false,TEXT("strict wait"));
    for(bool full:{false,true}){
        Storm turn;
        Council task;
        if(!queuedFixture(turn,task)) return false;
        turn.beasts.clear();
        turn.people[0].pos={100.,0};
        turn.people[1].pos={100.,20};
        turn.people[1].task=Walk;
        turn.destination[1]={190.,20};
        turn.people[1].thirst=turn.people[1].hunger=turn.people[1].tired=.1;
        turn.beasts={{{101,0},Storm::Bear}};
        turn.beginEncounter(0,0,-1);
        turn.allowance.limit=1;
        if(full && !turn.accountRequest(1,true)) return false;
        // Keep the eligible tactical actor ahead of the routine queue on
        // both sides of restore. Provider jobs remain local to the old session.
        const auto offered=turn.snapshot();
        if(!turn.restore(offered) || turn.turnActor()!=0) return gate(false,TEXT("urgent reload"));
        task.Next=0;
        TPromise<Reply> slow;
        task.FixtureTransport=[&](int,int){return slow.GetFuture();};
        const auto began=turn.time;
        auto scout=turn.people[1].pos;
        const bool admitted=task.advance(turn,true);
        UE_LOG(LogTemp,Display,TEXT("Daily encounter exhausted=%d admitted=%d calls=%d active=%d time=%d actor=%d reserved=%d stance=%d"),
            int(full),int(admitted),task.Calls,task.Active,turn.time,turn.turnActor(),
            int(task.Waiting[0]),int(!turn.stance.empty()));
        if(full || !admitted) slow.SetValue(Reply{});
        if(!admitted) return gate(false,TEXT("turn admission"));
        if(full){
            if(task.Calls || task.Waiting[0] || turn.stance.empty() || turn.time!=began ||
               !turn.allowance.on(turn.time,0).deferred) return gate(false,TEXT("exhausted encounter"));
        }else{
            bool admittedLast=task.Calls==1 && task.Active==0 && task.Waiting[0] && turn.time==began+1 &&
               task.Schedule.turn.eligible(turn) && turn.allowance.spent(turn.time)==1;
            if(!admittedLast){slow.SetValue(Reply{});return gate(false,TEXT("last call priority"));}
            Storm restoredTurn;
            if(!restoredTurn.restore(turn.snapshot()) || !restoredTurn.allowance.exhausted(restoredTurn.time) ||
               restoredTurn.turnActor()!=0){slow.SetValue(Reply{});return gate(false,TEXT("wait reload"));}
            Council after;
            after.Locked=false;after.Global=task.Global;after.Models.Add(task.Global);
            after.FixtureTransport=[](int,int){return MakeFulfilledPromise<Reply>(Reply{}).GetFuture();};
            if(!after.advance(restoredTurn,true) || after.Calls || restoredTurn.stance.empty())
                {slow.SetValue(Reply{});return gate(false,TEXT("restored fallback"));}
            for(int tick=0;tick<4;tick++) if(!task.advance(turn,true)){slow.SetValue(Reply{});return false;}
            if(turn.time!=began+5 || !turn.stance.empty() || turn.people[1].pos.distance(scout)<=0 ||
               task.Calls!=1){slow.SetValue(Reply{});return gate(false,TEXT("unrelated work"));}
            task.Sent-=20;
            task.advance(turn,true);
            slow.SetValue(Reply{});
            if(turn.stance.empty() || task.Calls!=1 || task.Waiting[0] || turn.modelDecisions)
                return gate(false,TEXT("expired fallback"));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Daily allowance PASS calls=%d camps=3 offline=32 correction=1/2 encounter=last/exhausted restore=PASS"),deliveries);
    return true;
}
