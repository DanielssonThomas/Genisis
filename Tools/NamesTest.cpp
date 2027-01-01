#include "../Source/Genisis/Households/CareReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
using namespace Clearing;

static Storm household(){
    Storm s;
    assert(Households::careOpening(s));
    assert(s.people[0].guest==1 && !s.household(1));
    const auto legacy=s.snapshot(30);
    Storm migrated;
    int schema=0;
    assert(migrated.restore(legacy,&schema) && schema==30);
    assert(migrated.snapshot(30)==legacy && migrated.household(0)->from==0);
    for(int i:{0,2}) assert(migrated.people[i].fullName()==s.people[i].fullName());
    return migrated;
}

static Storm reload(Storm& s){
    Storm copy;
    assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
    return copy;
}

static void choices(){
    for(bool female:{false,true}) for(int first:{0,2}){
        auto original=household();
        original.people[0].female=female;
        original.people[2].female=!female;
        auto left=original.people[0].surname(),right=original.people[2].surname();
        assert(left!=right);
        for(auto offer:{NameOffer{left,right},NameOffer{left,left},NameOffer{right,right},
                        NameOffer{left+"-"+right,left+"-"+right},NameOffer{"Rowan","Rowan"}}){
            auto s=original;
            int home=s.household(0)->id;
            int actor=s.people[first].id,peer=s.people[2-first].id;
            assert(!s.proposeName(home,s.people[1].id,offer));
            assert(s.proposeName(home,actor,offer));
            assert(!s.proposeName(home,actor,offer));
            assert(s.people[0].surname()==left && s.people[2].surname()==right);
            assert(s.proposeName(home,peer,offer));
            assert(s.people[0].surname()==offer.first && s.people[2].surname()==offer.second);
            assert(!s.proposeName(home,actor,offer));
        }
    }
}

static void stalled(){
    auto s=household();
    int home=s.household(0)->id;
    auto before=s.people[0].fullName();
    NameOffer hill{"Hill","Hill"},lake{"Lake","Lake"};
    assert(s.proposeName(home,1,hill));
    auto declined=s;
    assert(declined.proposeName(home,3,{}));
    declined=reload(declined);
    assert(declined.nameTalk(home).label()=="Pending" && declined.nameTalk(home).offers[0].first=="Hill");
    assert(declined.people[0].fullName()==before && !declined.proposeName(home,1,hill));
    assert(s.proposeName(home,3,lake));
    assert(s.proposeName(home,1,{"Oak","Oak"}));
    assert(s.proposeName(home,3,{"Pine","Pine"}));
    auto copy=reload(s);
    auto pending=copy.nameTalk(home);
    assert(pending.turns==4 && pending.label()=="Pending");
    assert(pending.offers[0].first=="Oak" && pending.offers[1].first=="Pine");
    assert(copy.people[0].fullName()==before && copy.household(0));
    for(int tick=0;tick<30;++tick) copy.step();
    copy=reload(copy);
    assert(copy.nameTalk(home)==pending && !copy.proposeName(home,1,{"Oak","Oak"}));
    assert(copy.proposeName(home,1,lake) && copy.proposeName(home,3,lake));
    copy=reload(copy);
    assert(copy.people[0].surname()=="Lake" && copy.people[2].surname()=="Lake");
    assert(!copy.proposeName(home,1,lake) && !copy.proposeName(home,3,hill));
}

static void identity(){
    auto s=household();
    int home=s.household(0)->id,care=s.household(0)->care;
    auto old=s.people[0].fullName();
    s.people[2].remember("Gift from "+old);
    auto voice=s.people[0].voiceId;
    auto trust=s.people[2].ties[0].trust;
    auto memories=s.people[2].story;
    assert(!memories.empty());
    auto peerName=s.people[2].fullName();
    // The guest and owner share a given name. Both adults can still freely agree.
    s.people[1].name=s.people[0].name;
    std::string family="Rowan";
    assert(family!=s.people[0].surname() && family!=s.people[2].surname());
    s.people[1].family=family;
    NameOffer same{family,family};
    assert(s.proposeName(home,3,same) && s.proposeName(home,1,same));
    auto copy=reload(s);
    assert(copy.people[0].fullName()==copy.people[1].fullName());
    assert(copy.ambiguousName(0) && copy.ambiguousName(1));
    auto ambiguous=copy;
    ambiguous.transcript.emplace_back();
    auto& line=ambiguous.transcript.back();
    line.actor=2;
    line.session=ambiguous.session;
    line.audience.add(0);
    line.audience.add(1);
    line.words="@"+copy.people[0].name+", please help?";
    assert(ambiguous.addressed()==-1);
    auto issue=ambiguous.speechIssue(2,{"delegate",1},line.words);
    assert(issue.find("share that name")!=std::string::npos);
    assert(copy.people[0].id==1 && copy.people[1].id==2 && copy.people[0].voiceId==voice);
    assert(copy.people[2].ties[0].trust==trust && copy.household(2)==copy.household(0));
    assert(!copy.household(1) && copy.household(0)->care==care && copy.fact(care)->to==2);
    assert(copy.previousName(3)==peerName);
    assert(copy.previousName(1)==old && copy.previousName(2).empty());
    assert(std::find(copy.people[2].story.begin(),copy.people[2].story.end(),memories.back())!=copy.people[2].story.end());
}

static void personalEdits(){
    auto s=household();
    int home=s.household(0)->id;
    auto before=s.people[0].fullName();
    auto kept=s.people[2].surname();
    NameOffer offer{"Alder",kept};
    assert(s.proposeName(home,1,offer));
    s.changeName(0);
    s=reload(s);
    assert(!s.nameTalk(home).agreed() && s.people[0].family.empty());
    auto prior=s.people[0].fullName();
    assert(prior!=before && s.proposeName(home,3,offer));
    s.changeName(0);
    s=reload(s);
    assert(s.previousName(1)==prior && s.people[0].surname()=="Alder");
    auto& p=s.people[0];
    p.female=!p.female;
    p.assignVoice(p.voiceId);
    p.style^=1;
    s.changeName(0);
    s.changeName(2);
    s=reload(s);
    assert(s.previousName(1)==prior && s.previousName(3).empty());
    auto& peer=s.people[2];
    ++peer.rolls;
    peer.randomize(s.seed,2,s.equal);
    s.uniqueNames(2);
    s=reload(s);
    assert(s.people[2].surname()==kept && s.previousName(3).empty() && s.nameTalk(home).agreed());
    for(auto invalid:{"NoSeparator"," Hill","Ari ","Ari Hill Snow","Ari! Hill","Ari Hill-","Ari\tHill"}){
        s.people[0].formerName=invalid;
        Storm rejected;
        assert(!rejected.restore(s.snapshot()));
    }
}

static void playOffline(Storm& s,int schema=Storm::CurrentSchema){
    s.replayBeforeNames=schema<32;
    s.replayInventory(schema);
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(s.snapshot(schema))<<'\n';
    auto input=[&](char verb){
        tape<<verb<<' '<<s.time<<' '<<s.start<<' '<<s.end<<' '<<int(s.weather)<<' '<<s.intensity
            <<' '<<s.phaseIndex<<' '<<Replay::mask(s.controlled)<<' ';
    };
    for(int tick=0;tick<8;++tick){
        input('S');
        tape<<Replay::mask(s.waiting)<<' '<<Replay::mask(s.fallback)<<" 0\n";
        s.step();
    }
    input('E');
    tape<<std::quoted(s.snapshot(schema));
    Storm copy;
    assert(Replay::play(tape,copy) && copy.snapshot(schema)==s.snapshot(schema));
    assert(!copy.replayBeforeNames && !copy.historicalRooms);
    s.replayInventory(Storm::CurrentSchema);
    s.replayBeforeNames=false;
}

static void child(){
    auto s=household();
    int home=s.household(0)->id;
    constexpr int subject=RosterReadLimit+1; // A controlled record outside the active roster.
    assert(!s.startChildName(home,1,1,3) && !s.startChildName(home,subject,1,2));
    assert(s.startChildName(home,subject,1,3));
    assert(!s.startChildName(home,subject,3,1));
    auto damaged=s;
    damaged.nameTalks.back().child=1;
    Storm rejected;
    assert(!rejected.restore(damaged.snapshot()));
    assert(!s.proposeName(home,1,{"Ari",""},subject));
    assert(!s.proposeName(home,2,{"Ari","Sky"},subject));
    assert(s.proposeName(home,1,{"Ari","Sky"},subject));
    assert(s.proposeName(home,3,{"Kit","Oak"},subject));
    s=reload(s);
    playOffline(s);
    auto pending=s.nameTalk(home,subject);
    assert(pending.label()=="Pending" && pending.offers[0].first=="Ari" && pending.offers[0].second=="Sky");
    assert(pending.offers[1].first=="Kit" && pending.offers[1].second=="Oak");
    assert(s.proposeName(home,1,{"Kit","Oak"},subject));
    s=reload(s);
    playOffline(s);
    assert(s.nameTalk(home,subject).label()=="Kit Oak" && s.size()==4);
}

static void rules(){
    auto s=household();
    int home=s.household(0)->id;
    auto legacy=s.snapshot(31);
    Storm migrated;
    int schema=0;
    assert(migrated.restore(legacy,&schema) && schema==31 && migrated.snapshot(31)==legacy);
    playOffline(s,31);
    assert(!s.nameTalk(home).turns);
    auto discussion=household();
    for(int i:{0,2}){
        auto& p=discussion.people[i];
        p.giving=.1;
        p.social=i?.6:.7;
        p.ties[2-i]={};
    }
    discussion.controlled[0]=discussion.controlled[2]=true;
    for(int i=0;i<4;i++) discussion.discussNames(*discussion.household(0));
    assert(discussion.nameTalk(home).turns==4 && !discussion.nameTalk(home).agreed());
    auto stopped=reload(discussion);
    playOffline(stopped);
    assert(stopped.nameTalk(home)==discussion.nameTalk(home));
    auto refused=household();
    refused.people[0].consent=false;
    refused.discussNames(*refused.household(0));
    assert(refused.nameTalk(home).declined);
    auto social=household();
    for(int actor:{0,2}){
        social.people[actor].giving=.6;
        social.people[actor].social=.9;
    }
    auto blended=social.preferredName(*social.household(0),0,0);
    assert(blended.first==blended.second && blended.first!=social.people[0].surname() && blended.first!=social.people[2].surname());
    auto automatic=household();
    constexpr int subject=RosterReadLimit+2;
    assert(automatic.startChildName(home,subject,3,1));
    playOffline(automatic);
    assert(automatic.nameTalk(home,subject).turns>=2 && automatic.size()==4);
}

int main(){
    rules();
    choices();
    stalled();
    identity();
    child();
    auto offline=household();
    int home=offline.household(0)->id;
    playOffline(offline);
    auto discussion=offline.nameTalk(home);
    assert(discussion.turns>=2 && discussion.turns<=4 && !offline.modelDecisions);
    playOffline(offline);
    assert(offline.nameTalk(home)==discussion);
    personalEdits();
    puts("Household names / both initiators, refusal, bounded proposals, legacy identities and child replay");
}
