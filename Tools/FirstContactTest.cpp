#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <cstdio>
using namespace Clearing;

static int privacy(){
    Storm world(731,false,8,Forest,false,Storm::CampTerrain);
    world.settle(2);
    int host=world.speaker(),visitor=0;
    while(world.sameCamp(host,visitor)) ++visitor;
    auto& guest=world.people[visitor];
    const auto roster=world.decisionRoster(host);
    assert(roster.self==world.personNumber(host,host) && int(roster.local.size())==world.campSize(world.campOf(host)));
    for(int n=1;n<=int(roster.local.size());++n){
        int peer=roster.ballot(n)-1;
        assert(world.sameCamp(host,peer));
        assert(roster.impression(-n)==-peer-1);
        assert(roster.ballot(int(roster.local.size())+n)==world.size()+peer+1);
    }
    assert(world.introductions.empty());
    assert(world.options(host).find(guest.name)==std::string::npos);
    world.turns=world.hold=0;
    guest.pos=world.people[host].pos;
    auto view=world.viewData(host);
    auto identity="person#"+std::to_string(guest.id)+" "+guest.name;
    if(view.find(identity)!=std::string::npos){
        std::fprintf(stderr,"First sight leaked the stranger's roster identity: %s\n",identity.c_str());
        return 1;
    }
    assert(view.find("stranger")!=std::string::npos && view.find(guest.name)==std::string::npos);
    auto decisions=world.decisionRoster(host);
    const int alias=world.personNumber(host,visitor);
    assert(alias!=guest.id && world.options(host).find(guest.name)==std::string::npos);
    bool met=false;
    for(size_t n=0;n<decisions.internal.size();++n){
        auto& actual=decisions.internal[n];
        auto& displayed=decisions.shown[n];
        if(!world.personChoice(actual) || actual.target!=guest.id) continue;
        assert(displayed.target==alias && world.options(host).find(displayed.token())!=std::string::npos);
        met|=actual.action=="meet";
    }
    assert(met && !world.account(host,visitor));
    auto previous=world.snapshot();
    assert(!world.commit(host,{"welcome-visitor",guest.id},world.options(host)+" stale"));
    assert(previous==world.snapshot());
    return 0;
}

int main(){
    if(privacy()) return 1;
    Storm opening(731,false,8,Forest,false,Storm::CampTerrain);
    opening.settle(2);
    assert(opening.introductions.empty());
    for(int tick=0;tick<600 && opening.introductions.empty();++tick) opening.step();
    assert(!opening.introductions.empty() && !opening.modelDecisions);
    auto& row=opening.introductions.front();
    assert(row.source<0 && !opening.sameCamp(row.observer,row.visitor));
    assert(opening.options(row.observer).find(opening.accountText(row))!=std::string::npos);
    std::printf("Offline meeting t=%d: %s\n",opening.time,opening.accountText(row).c_str());
    Storm resumed;
    assert(resumed.restore(opening.snapshot()));
    for(int tick=0;tick<90;++tick){
        opening.step();
        resumed.step();
    }
    assert(opening.snapshot()==resumed.snapshot());
    Storm world(731,false,8,Forest,false,Storm::CampTerrain);
    world.settle(2);
    int host=0,visitor=0;
    while(world.sameCamp(host,visitor)) ++visitor;
    int second=1;
    while(!world.sameCamp(second,host)) ++second;
    int companion=0;
    while(companion==visitor || !world.sameCamp(companion,visitor)) ++companion;
    auto old=world.snapshot(73);
    assert(!old.empty());
    Storm original;
    assert(original.restore(old) && original.introductions.empty());
    // A stranger claims to belong here. The first host passes the account
    // on to a neighbour. Neither claim constitutes proof.
    world.turns=world.hold=0;
    for(int k:{host,visitor,second,companion}){
        auto& p=world.people[k];
        p.pos={};
        p.task=Think;
        p.hunger=p.thirst=p.tired=0;
        p.consent=true;
    }
    auto act=[&](int i,const std::string& verb,int j){
        auto input=world.options(i);
        auto action=Storm::Choice{verb,j+1};
        if(!world.commit(i,action,input)){
            std::fprintf(stderr,"Unavailable %s from %d to %d / %s\n",verb.c_str(),i,j,input.c_str());
            return false;
        }
        world.people[i].job={};
        return true;
    };
    // The automatic policy uses an existing charter independently of
    // individual judgement. Neither response changes official membership.
    Storm policy=world;
    auto& law=policy.councilFor(second).charter;
    law.form=Charter::Assembly;
    assert(!policy.contactChoice(second,visitor,"welcome-visitor"));
    assert(policy.contactChoice(second,visitor,"question-visitor"));
    assert(!policy.welcomeVisitor(second,visitor));
    assert(!world.contactChoice(host,visitor,"check-membership"));
    assert(!world.contactChoice(host,second,"report-visitor"));
    assert(!world.contactChoice(host,second,"claim-local"));
    assert(act(visitor,"claim-local",host));
    assert(!world.account(second,visitor));
    assert(act(host,"welcome-visitor",visitor));
    assert(world.account(host,visitor)->claim==world.campOf(host));
    assert(!world.account(host,visitor)->verified());
    assert(act(host,"report-visitor",second));
    assert(world.account(second,visitor)->source==host);
    assert(world.knownAs(second,visitor)=="stranger");
    assert(act(second,"question-visitor",visitor));
    assert(world.account(second,visitor)->response==2);
    assert(world.account(host,visitor)->response==1);
    assert(!world.contactChoice(host,visitor,"check-membership"));
    assert(act(host,"question-visitor",companion));
    auto saved=world.snapshot();
    assert(!saved.empty() && world.restore(saved) && world.snapshot()==saved);
    assert(act(host,"check-membership",visitor));
    assert(world.account(host,visitor)->corrected && world.account(host,visitor)->verified());
    assert(!world.account(second,visitor)->verified());
    assert(!world.contactChoice(host,visitor,"check-membership"));
    assert(!world.contactChoice(second,host,"report-visitor"));
    auto partial=world.snapshot();
    assert(!partial.empty() && world.restore(partial));
    assert(world.account(host,visitor)->verified() && !world.account(second,visitor)->verified());
    assert(act(host,"report-visitor",second));
    assert(world.account(second,visitor)->verified() && world.account(second,visitor)->corrected);
    assert(world.account(second,visitor)->response==2 && world.account(second,visitor)->source<0);
    assert(world.snapshot(73).empty());
    assert(world.restore(world.snapshot()));
    assert(world.interact(host,visitor,Kept));
    assert(world.account(host,visitor)->standing==1);
    assert(world.interact(host,visitor,Broken));
    assert(world.account(host,visitor)->standing==-1 && !world.welcomeVisitor(host,visitor));
    assert(!world.sameCamp(host,visitor));
    auto valid=world.snapshot();
    auto invalid=world;
    invalid.introductions.push_back(invalid.introductions.front());
    assert(!world.restore(invalid.snapshot()) && world.snapshot()==valid);
    invalid=world;
    invalid.introductions.front().visitor=world.size();
    assert(!world.restore(invalid.snapshot()) && world.snapshot()==valid);
    assert(world.restore(valid));
    assert(world.account(host,visitor)->standing==-1);
    std::puts("Private encounter, local menu, rumours, charter, conduct, corroboration and reload passed");
}
