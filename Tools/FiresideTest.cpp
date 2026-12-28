#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>
using namespace Clearing;
int main(){
    {
        Storm camp(731,false,2);
        camp.settle();camp.turns=0;camp.stormNow();camp.intensity=1;
        auto& nearFire=camp.people[0];auto& away=camp.people[1];
        nearFire.pos={2,0};away.pos={8,0};
        nearFire.cold=away.cold=nearFire.wet=away.wet=.75;
        for(int tick=0;tick<20;tick++){camp.metabolism(0);camp.metabolism(1);}
        assert(nearFire.cold<.6 && nearFire.wet<.6 && away.cold>.75 && away.wet>.75);
        away.thirst=away.hunger=.01;away.task=Think;
        away.known[0]=away.known[1]=true;
        auto actions=camp.menu(1);
        for(auto& c:actions) assert(c.action!="drink" && c.action!="eat");
        assert(camp.commit(1,{"return-camp",0},camp.options(1)));
        assert(camp.destination[1].distance({})<3 && camp.destination[1].distance({})>1.1);
    }
    std::set<int> opening;
    for(int key=0;key<24;key++){
        Storm chat(key,false,30);
        chat.settle();
        std::set<std::string> names;
        for(auto& actor:chat.people) assert(names.insert(actor.name).second);
        int a=chat.speaker(),b=(a+7)%30;
        opening.insert(a);
        assert(a==chat.speaker());
        auto direct="@ {"+chat.people[b].name+"}, take water.";
        assert(chat.commit(a,{"propose-water",1},chat.options(a),direct));
        while(chat.hold) chat.step();
        assert(chat.speaker()==b && chat.proposedJob(b)==2);
        assert(chat.commit(b,{"delegate",2},chat.options(b),"Yes!"));
        assert(chat.transcript.back().replyTo==1 && chat.transcript.back().choice.starts_with("Accept"));
        Storm copy;
        assert(copy.restore(chat.snapshot()) && copy.transcript.back().replyTo==1);
    }
    assert(opening.size()>3);
    {
        Storm meeting(731,false,8);
        meeting.settle();
        int openingSpeaker=meeting.speaker();
        for(int k=0;k<meeting.size();k++) meeting.people[k].name="Guest"+std::to_string(k);
        meeting.people[openingSpeaker].name="Ian";
        auto initial=meeting.options(openingSpeaker);
        assert(!meeting.commit(openingSpeaker,{"propose-wood",1},initial,"@Guest1 @Guest2 Let's gather wood."));
        assert(meeting.commit(openingSpeaker,{"propose-wood",1},initial,"Let's gather wood for shelter."));
        while(meeting.hold) meeting.step();
        int isla=meeting.speaker(),ivar=(isla+1)%8;
        if(ivar==openingSpeaker) ivar=(ivar+1)%8;
        meeting.people[isla].name="Isla";
        meeting.people[ivar].name="Ivar";
        auto question="@Ivar I'll handle food. Could you help me find berries?";
        assert(meeting.commit(isla,{"delegate",3},meeting.options(isla),question));
        while(meeting.hold) meeting.step();
        assert(meeting.speaker()==ivar && !meeting.proposedJob(ivar));
        meeting.controlled[ivar]=true;
        auto input=meeting.options(ivar);
        assert(input.find("Isla addressed YOU directly")!=std::string::npos && input.find("silent commitment")==std::string::npos);
        assert(!meeting.commit(ivar,{"delegate",1},input));
        assert(!meeting.commit(ivar,{"delegate",1},input,"I'll gather wood."));
        assert(meeting.commit(ivar,{"delegate",1},input,"Sorry, Isla, I need to gather wood instead.",0,0,"I need to finish my shelter first."));
        assert(meeting.transcript.back().replyTo==2 && meeting.reflections[ivar].back().line==2);
        Storm copy;
        assert(copy.restore(meeting.snapshot()) && copy.transcript.back().replyTo==2);
    }
    Storm circle(741,false,8);
    circle.settle();
    int ian=circle.speaker(),agnes=(ian+4)%8,near=(ian+1)%8;
    circle.people[ian].name="Ian";
    circle.people[agnes].name="Agnes";
    assert(circle.beside(ian,near) && !circle.beside(ian,agnes));
    auto prompt=circle.options(ian);
    assert(prompt.find("delegate:")==std::string::npos && prompt.find("Agnes 4.0m")!=std::string::npos);
    assert(!circle.commit(ian,{"propose-wood",1},prompt,"I'll gather wood. @Agnes, you're next to me, can you help?"));
    assert(circle.commit(ian,{"propose-wood",1},prompt,"@Agnes, can you help me with the wood?"));
    assert(circle.transcript.back().words.find("next to me")==std::string::npos);
    while(circle.hold) circle.step();
    assert(circle.speaker()==agnes);
    assert(!circle.commit(agnes,{"delegate",1},circle.options(agnes),"DELEGATE : 1"));
    assert(circle.commit(agnes,{"delegate",1},circle.options(agnes),"Aye, Ian. Count me in."));
    assert(circle.transcript.back().words=="Aye, Ian. Count me in.");
    while(circle.hold) circle.step();
    int ivar=circle.speaker();
    assert(circle.commit(ivar,{"delegate",2},circle.options(ivar),"I'll take water. @Agnes, you've got wood, good call."));
    assert(circle.addressed()==-1 && circle.finishedTurn(agnes) && circle.workPlan[agnes]==1);
    Storm same(74,false,4);
    same.settle();
    int first=same.speaker();
    same.people[first].name="Agnes";
    assert(same.commit(first,{"propose-wood",1},same.options(first),"I'll take wood for houses - let's build something together.",0,(first+1)%4+1,"I'll start now."));
    while(same.hold) same.step();
    int second=same.speaker();
    assert(!same.commit(second,{"delegate",1},same.options(second),"I'm taking wood for houses. Let's build something solid."));
    assert(same.commit(second,{"delegate",1},same.options(second),"I'll do the same as Agnes.",0,-first-1,
        "I can gather wood myself.","Agnes assumed everyone would follow her plan."));
    assert(same.transcript.back().words=="I'll do the same as Agnes." && same.transcript.back().replyTo==1);
    same.recordReflection(second,"walk","Heading out.");
    Storm history;
    assert(history.restore(same.snapshot()) && history.snapshot()==same.snapshot());
    auto& opinion=history.reflections[second].front();
    assert(history.reflections[second].size()==2 && opinion.delta==-12 && opinion.line==1 && opinion.other==first);
    assert(opinion.cause.starts_with("Agnes assumed") && history.options(first).find("Agnes assumed")==std::string::npos);
    while(same.hold) same.step();
    int third=same.speaker();
    assert(!same.commit(third,{"delegate",1},same.options(third),"I'll gather wood near the river."));
    assert(same.commit(third,{"delegate",1},same.options(third),"I'll help Agnes while it's light.",0,-first-1,"I'll look nearby."));
    assert(same.transcript.back().words=="I'll help Agnes while it's light." && same.people[third].ties[first].trust==0);
    Storm scene(731,false,4);
    scene.settle();
    scene.turns=0;
    for(auto& tree:scene.trees) tree.pos={40,40};
    scene.woodland.clear();
    auto& observer=scene.people[2];
    observer.pos={-6,5};scene.facing[2]=0;
    scene.people[0].pos={0,5};scene.people[1].pos={1,5};
    scene.people[3].pos={-8,5};
    assert(scene.sees(observer,{0,5}) && !scene.sees(observer,{-8,5}));
    assert(scene.sees(observer,{-6,10}) && scene.sees(observer,{-6,0}) && !scene.sees(observer,{-6.1,10}));
    scene.trees[0].pos={-4,5};
    assert(!scene.sees(observer,{0,5}));
    scene.trees[0].pos={40,40};
    scene.speak(0,{"ask",2},"Private words before arrival. Can you hear me?");
    auto notice=scene.options(2);
    assert(notice.find("discussion between")!=std::string::npos && notice.find("Private words")==std::string::npos);
    assert(scene.commit(2,{"approach",0},notice));
    scene.controlled[2]=true;
    for(int n=0;n<12 && !scene.participant(2);n++) scene.step();
    assert(scene.participant(2) && scene.hears(2,0) && scene.hears(2,1));
    assert(scene.options(2).find("Private words")==std::string::npos);
    scene.speak(0,{"say",0},"We can find clean water beside the rocks.");
    assert(scene.options(2).find("clean water")!=std::string::npos);
    assert(scene.redundant(2,"Beside the rocks we can find clean water!",0));
    Storm repeat(74,false,2);
    repeat.settle();
    int opener=repeat.speaker();
    assert(!repeat.commit(opener,{"propose-wood",3},repeat.options(opener),"I'll scout. No promises, just observation. No promises, just observation."));
    assert(repeat.transcript.empty());
    {
        // This generation starts with visible trees. The first look at camp
        // makes a denial invalid even before either resident takes a step.
        Storm visible(44,false,2);
        visible.settle();visible.turns=0;visible.people[0].pos={0,0};
        assert(visible.knownNode(1,1)>=0);
        assert(visible.commit(0,{"query-wood",2},visible.options(0),"Where could we find wood?"));
        while(visible.hold) visible.step();
        assert(!visible.commit(1,{"unknown",0},visible.options(1),"Wood? Haven't spotted any wood yet."));
        auto point=visible.nodePosition(1,visible.knownNode(1,1));
        auto direction=visible.compassPoint(visible.bearing(visible.people[0].pos,point));
        assert(visible.commit(1,{"give-directions",0},visible.options(1),
                              std::string("I can see wood to the ")+direction+"."));
    }
    Storm timber(44,false,2);
    // Keep every stand outside the opening view for the unknown answer.
    for(auto& tree:timber.trees) tree.pos={40,40};
    timber.settle();timber.turns=0;timber.people[0].pos={0,0};
    assert(timber.knownNode(1,1)<0);
    assert(timber.commit(0,{"query-wood",2},timber.options(0),"Where could we find wood?"));
    while(timber.hold) timber.step();
    assert(timber.speaker()==1 && timber.exchange==Storm::Query && timber.menu(1).size()>=2);
    assert(!timber.commit(1,{"listen",0},timber.options(1)));
    assert(!timber.commit(1,{"finish",0},timber.options(1),"Bye!"));
    assert(timber.commit(1,{"unknown",0},timber.options(1),"Wood? Haven't spotted any wood yet."));
    assert(timber.transcript.back().replyTo==1 && timber.transcript.back().words.find("wood")!=std::string::npos);
    {
        Storm party(318,false,3);
        party.settle();party.turns=0;
        party.woodland.clear();
        for(int k=0;k<3;k++){
            party.people[k].pos={-12.+k,10};
            party.people[k].site={-18.+k*5.,-12};
            party.people[k].known.reset();
        }
        for(auto& tree:party.trees) tree.pos={24,24};
        party.resources[0]={-4,10};
        party.facing[1]=3.14159;
        auto waitLine=[&](){while(party.hold) party.step();};
        auto choose=[&](int i,std::string action,int target=0){
            assert(!party.commit(i,{action,target},party.options(i),"Jade has a map of an invented castle."));
            std::string spoken=action=="give-directions"?"Head east, friend.":action=="order-scout"?"Go scout ahead.":action=="refuse"?"No thanks.":"Let's see how this goes.";
            assert(party.commit(i,{action,target},party.options(i),spoken));
            assert(party.transcript.back().words==spoken);
            assert(party.transcript.back().words.find("map")==std::string::npos);
            waitLine();
        };
        assert(!party.commit(0,{"ask",2},party.options(0),"Jade has a map."));
        choose(0,"query-water",2);
        assert(!party.commit(1,{"offer-to-lead",0},party.options(1)));
        choose(1,"unknown");
        assert(!party.talking());
        std::ranges::fill(party.cooldown,0);
        party.people[1].known.set(0);
        choose(0,"query-water",2);
        choose(1,"offer-to-lead");
        Storm saved;
        assert(saved.restore(party.snapshot()) && saved.speaker()==0);
        choose(0,"follow");
        assert(party.trips[0].guide==1 && party.trips[1].guide==1);
        assert(saved.restore(party.snapshot()) && saved.trips[0].guide==1);
        for(int n=0;n<40 && party.trips[0].guide>=0;n++){
            party.step();
            assert(party.people[0].pos.distance(party.people[1].pos)<=4);
        }
        assert(party.trips[0].guide<0 && party.people[0].pos.distance(party.resources[0])<=3);
        assert(party.people[0].known[0]);
        for(int k=0;k<3;k++) party.people[k].pos={-12.+k,10};
        std::ranges::fill(party.cooldown,0);
        party.people[2].job={};party.people[2].task=Think;
        party.people[2].source=-1;party.people[2].partner=-1;
        choose(0,"together-group-water",2);
        choose(1,"follow");
        choose(2,"refuse");
        assert(!party.talking() && party.trips[1].guide==0 && party.trips[2].guide<0);
        party.endTrip(0,false);std::ranges::fill(party.cooldown,0);
        party.people[1].task=Rest;
        choose(0,"order-scout",2);
        choose(1,"accept-order");
        assert(!party.talking() && party.people[1].task==Walk);
        std::ranges::fill(party.cooldown,0);
        party.people[0].known.reset();
        choose(0,"query-water",2);
        choose(1,"give-directions");
        assert(party.people[0].known[0] && party.trips[0].guide<0);
        std::ranges::fill(party.cooldown,0);
        party.trees[3].pos={-4,10};party.trees[3].stock=2;party.trees[3].owner=-1;
        party.people[0].discovered.clear();
        party.people[0].discoveredMask.assign(party.trees.size(),false);
        party.learnNode(1,1,3);
        choose(0,"query-wood",2);
        choose(1,"give-directions");
        assert(party.commit(0,{"visit-wood",3},party.options(0)));
        assert(party.destination[0].distance(party.trees[3].pos)<.01);
    }
    {
        Storm jam(731,false,9);
        jam.settle();jam.turns=0;jam.woodland.clear();
        for(auto& tree:jam.trees) tree.pos={24,24};
        for(int k=0;k<9;k++){
            jam.people[k].site={30.+k,30};
            double angle=k*.7853981634;
            jam.people[k].pos=k?Point{10+1.1*cos(angle),10+1.1*sin(angle)}:Point{10,10};
            jam.tickStart[k]=jam.people[k].pos;
        }
        bool passing=false;
        for(int tick=0;tick<18;tick++){
            jam.tickStart[0]=jam.people[0].pos;
            jam.travel(jam.people[0],{16,10},.9);
            passing|=jam.crowds[0].pass>0;
        }
        assert(passing && jam.people[0].pos.x>15.9 && jam.crowds[0].pass==0);
        jam.people[1].pos={17,10};
        for(auto task:{Gather,Deliver,Lift,Carry}){
            jam.people[1].task=task;
            auto choices=jam.menu(0);
            assert(std::find(choices.begin(),choices.end(),Storm::Choice{"order-wood",2})==choices.end());
            assert(!jam.commit(0,{"order-wood",2},jam.options(0),"Keep cutting wood."));
        }
        jam.people[1].task=Think;
        assert(jam.commit(0,{"order-wood",2},jam.options(0),"Let's get some timber, shall we?"));
    }
    for(int biome=0;biome<3;biome++) for(int seed=1;seed<=10;seed++){
        Storm terrain(seed,false,8,Biome(biome));
        terrain.settle();
        for(int k=0;k<90;k++) assert(terrain.dryTreeSite(terrain.trees[k].pos));
        for(auto& entry:terrain.woodland) for(auto point:entry.second) assert(terrain.dryTreeSite(point));
        assert(!terrain.dryTreeSite({-21,4}) && !terrain.dryTreeSite({0,terrain.channel(0)}));
    }
    Storm route(731,false,2);
    route.settle();
    route.turns=0;
    for(auto& tree:route.trees) tree.pos={24,24};
    route.woodland.clear();
    auto& walker=route.people[0];
    auto& neighbor=route.people[1];
    walker.pos={-10,7};neighbor.pos={-6,7};
    walker.site={-15,-15};neighbor.site={1,7};neighbor.work=180;
    route.trees[0].pos={-3,7};
    for(int k=0;k<50;k++){
        route.tickStart[0]=walker.pos;route.tickStart[1]=neighbor.pos;
        auto before=walker.pos;
        bool arrived=route.travel(walker,{8,7},1.3);
        assert(Storm::misses(before,walker.pos,neighbor.pos,Storm::spacing));
        assert(Storm::misses(before,walker.pos,route.trees[0].pos,Storm::trunk));
        assert(Storm::misses(before,walker.pos,neighbor.site,Storm::houseRadius));
        if(arrived) break;
    }
    assert(walker.pos.distance({8,7})<.1);
    for(int count:{1,2,8,30}){
        Storm s(731,false,count);
        s.settle();
        for(int i=0;i<count;i++){
            assert(s.people[i].pos.distance({})<3.01);
            assert(s.openSite(i,s.people[i].site));
            assert(s.people[i].goal.empty());
        }
        for(int n=0;s.talking();n++){
            assert(n<900);
            s.step();
            assert(s.time==0);
            if(n==3){
                Storm copy;
                assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
            }
        }
        std::set<unsigned> profiles;
        for(auto& actor:s.people){
            assert(profiles.insert(actor.voiceId).second);
            for(auto stat:{actor.strength,actor.dexterity,actor.skill,actor.stamina}) assert(stat>=0 && stat<=35);
            if(count>1) assert(s.finishedTurn(actor.id-1));
        }
        for(int n=0;n<800;n++){
            s.step();
            for(int i=0;i<count;i++) for(int j=0;j<i;j++)
                assert(s.people[i].pos.distance(s.people[j].pos)>=Storm::spacing-1.e-6);
        }
        std::cout<<count<<" people, "<<s.roofs()<<" roofs"<<std::endl;
        Storm copy;
        assert(copy.restore(s.snapshot()));
    }
    Storm group(83,false,3);
    group.settle();
    group.turns=0;
    for(int k=0;k<3;k++) group.people[k].pos={double(k),0};
    group.speak(0,{"ask-group",2},"Everyone here?");
    while(group.talking()) group.step();
    for(int k=0;k<3;k++) assert(group.finishedTurn(k));
    {
        Storm routeChat(83,false,3);
        routeChat.settle();routeChat.turns=0;
        for(int k=0;k<3;k++) routeChat.people[k].pos={double(k),0};
        routeChat.people[0].name="Jade";routeChat.people[1].name="Ivar";routeChat.people[2].name="Agnes";
        assert(routeChat.commit(2,{"walk",0},routeChat.options(2)));
        routeChat.speak(0,{"ask-group",2},"@Ivar, any tips on wood?");
        auto settleLine=[&](){while(routeChat.hold) routeChat.step();};
        settleLine();
        assert(routeChat.speaker()==1 && routeChat.options(1).find("tree#")==std::string::npos);
        assert(routeChat.commit(1,{"reply",1},routeChat.options(1),"Agnes, follow the reeds toward Tree#76."));
        assert(routeChat.addressed()<0 && routeChat.transcript.back().words.find("#76")==std::string::npos);
        settleLine();
        assert(routeChat.speaker()==2);
        assert(routeChat.commit(2,{"reply",2},routeChat.options(2),"Ivar, I'm still watching the reeds. We're both tired so let's be thorough."));
        assert(routeChat.addressed()==-1);
        settleLine();
        routeChat.speak(0,{"say",0},"@Agnes, what are you doing?");
        settleLine();
        assert(routeChat.speaker()==2);
        assert(routeChat.commit(2,{"reply",4},routeChat.options(2),"Still watching the reeds. We're tired so let's be thorough and get this right."));
        assert(!routeChat.talking() && routeChat.transcript.size()==4 && !routeChat.canChat(0,1));
        routeChat.step();
        assert(routeChat.people[2].pos.x>2 && routeChat.time==1);
    }
    {
        Storm loop(95,false,2);
        loop.settle();loop.turns=0;loop.people[0].pos={0,0};
        loop.speak(0,{"ask",2},"Do you see the river?");
        const char* questions[]={"Where is shelter?","Have you eaten?","Is it raining?","Who needs help?","Where are we?","What now?"};
        for(int n=0;n<6;n++){
            while(loop.hold) loop.step();
            int who=loop.speaker();
            assert(who>=0 && loop.commit(who,{"reply",n+1},loop.options(who),questions[n]));
        }
        assert(!loop.turns && loop.turn==7);
        while(loop.hold) loop.step();
        assert(!loop.talking());
        loop.turns=2;loop.finishedSpeaking=0;
        Storm recovered;
        assert(recovered.restore(loop.snapshot()) && !recovered.talking());
        recovered.step();assert(recovered.time==1);
    }
    Storm debate(88,false,3);
    debate.settle();
    for(int n=0;n<5;n++){
        int i=debate.speaker();
        int other=(i+1)%3;
        assert(i>=0 && debate.options(i).find("Delegate work")!=std::string::npos);
        const char* questions[]={", find food?",", are you with us?",", what do you think?",", need help?",", ready?"};
        assert(debate.commit(i,{n?"delegate":"propose-food",1},debate.options(i),"@"+debate.people[other].name+questions[n],1,other+1));
        while(debate.hold) debate.step();
        Storm restored;
        assert(restored.restore(debate.snapshot()) && restored.snapshot()==debate.snapshot());
        if(!debate.talking()) break;
    }
    assert(debate.leader==0 && debate.government=="Elected leader");
    for(int i=0;i<3;i++) assert(debate.workPlan[i]==1 && debate.people[i].task!=Think);
    assert(debate.people[0].fullName().starts_with(debate.people[0].name+" "));
    assert(!debate.talking());
    for(int mode=0;mode<3;mode++){
        Storm vote(67,false,3);
        vote.settle();
        int a=vote.speaker(),b=(a+1)%3;
        auto surname=vote.people[a].fullName();
        vote.people[a].assignVoice(789);
        assert(surname==vote.people[a].fullName());
        int nomination=mode==0?3+b+1:mode==1?6+a+1:0;
        assert(vote.commit(a,{"propose-food",1},vote.options(a),"@"+vote.people[b].name+", find food. Stay near the fire.",nomination));
        while(vote.hold) vote.step();
        assert(vote.commit(b,{"delegate",2},vote.options(b),"I prefer water. Stay near the fire."));
        assert(vote.transcript.back().words=="I prefer water. Stay near the fire." && vote.transcript.back().choice.starts_with("Counter"));
        while(vote.talking()) vote.step();
        assert(vote.leader==(mode==0?b:mode==1?a:-1));
    }
    Storm s(83,false,3);
    s.settle();
    s.turns=0;
    for(auto& p:s.people){p.consent=true;s.observe(p);}
    auto& p=s.people[1];
    p.pos={1,0};
    s.people[2].pos={30,30};
    assert(!s.commit(0,{"query-water",3},s.options(0),"Too far"));
    assert(s.commit(1,{"walk",0},s.options(1)));
    assert(!s.commit(0,{"order-scout",2},s.options(0),"Go scout."));
    assert(s.commit(0,{"order-wood",2},s.options(0),"Can you get us some wood?"));
    while(s.hold) s.step();
    assert(s.commit(1,{"refuse",0},s.options(1)));
    assert(s.options(2).find("Secret greeting")==std::string::npos);
    while(s.talking()){
        s.step();
        assert(p.pos.x==1 && p.task==Walk);
    }
    s.step();
    assert(p.pos.x>1);
    p.thirst=.81;
    assert(s.reconsider(1));
    assert(s.commit(1,{"continue",0},s.options(1)));
    assert(!s.reconsider(1));
    Storm copy;
    assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
    s.warned[1]=0;
    assert(s.commit(1,{"stop",0},s.options(1)) && p.task==Drink);
    std::cout<<"Fireside tests passed"<<std::endl;
}
