#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>

#include "../Source/Genisis/Decision/English.h"


using namespace Clearing;

int main(){
    Storm meeting(731,false,8);
    meeting.settle();
    int actor=meeting.speaker();
    auto snapshot=meeting.options(actor);
    Storm::Choice choice{"propose-wood",1};
    const std::string line="Let's gather wood for shelter.";
    auto original=meeting.transcript.size();
    Storm offline=meeting;
    assert(offline.commit(actor,choice,snapshot,line));
    assert(offline.transcript.back().words==line);

    English::Lines valid{"I\xE2\x80\x99ll help.",line,"I liked that idea."};
    auto unchanged=English::repair(valid,true,12.,1.);
    assert(!unchanged.rewritten && !unchanged.fallback && unchanged.reason==valid.reason && unchanged.speech==line && unchanged.impression==valid.impression);
    assert(English::readable("Meet @Ian by the caf\xC3\xA9."));
    assert(English::readable("Put the grain in the bin."));
    assert(English::readable("Help Una with the water."));
    assert(English::readable("Keep non-food items separate."));
    assert(English::readable("I can do you a favor."));
    for(auto invalid:{"Hello, gracias!", "I\x01 need help", "I\x7F need help", "I need \xE6\xB0\xB4", "Hola amigo", "I need water, por favor", "I need water. Je suis fatigue.", "I need water. Ich bin durstig.", "I need agua.", "123", "test\nline", "{\"action\":1}", ""}){
        auto fixed=English::repair({invalid,invalid,invalid},true,12.,1.);
        assert(fixed.fallback && fixed.reason=="I need to think this through." && fixed.speech=="Sorry, give me a moment." && fixed.impression.empty());
    }
    auto corrected=English::repair({"`I'm tired.`",line,""},true,12.,1.);
    assert(corrected.reason=="I'm tired." && corrected.speech==line && !corrected.rewritten);
    auto silent=English::repair({"Drink.","",""},false,12.,1.);
    assert(silent.speech.empty());
    auto fallback=English::repair({"Hola","Salut",""},true,12.,1.);
    assert(meeting.commit(actor,choice,snapshot,fallback.speech,0,0,fallback.reason));
    assert(meeting.transcript.size()==original+1 && meeting.transcript.back().words==fallback.speech);

    Storm visible(44,false,2);
    visible.settle();
    visible.turns=0;
    visible.people[0].pos={0,0};
    assert(visible.commit(0,{"query-wood",2},visible.options(0),"Where could we find wood?"));
    while(visible.hold) visible.step();
    auto point=visible.nodePosition(1,visible.knownNode(1,1));
    assert(visible.people[0].pos.distance(point)>=2);
    auto direction=visible.compassPoint(visible.bearing(visible.people[0].pos,point));
    Storm::Choice directions{"give-directions",0};
    auto reply=English::repair({"I'll answer.","Hola",""},true,12.,1.);
    auto words=reply.fallback?visible.fallbackSpeech(1,directions):reply.speech;
    assert(words.find(direction)!=std::string::npos);
    assert(visible.speechIssue(1,directions,words).empty());
    assert(visible.commit(1,directions,visible.options(1),words));

    for(double instant:{11.5,12.,13.}){
        auto timed=English::repair({"`I'm tired.`",line,""},true,12.,instant);
        assert(timed.reason==(instant<12?"I'm tired.":"I need to think this through."));
        assert(timed.speech==line && !timed.fallback);
    }

    auto local=English::repair({"`I can help.`","Hello, gracias!",""},true,12.,1.);
    assert(local.reason=="I can help." && local.fallback && local.speech=="Sorry, give me a moment.");
    auto wrapped=valid;
    wrapped.speech="`"+line+"`";
    wrapped=English::repair(wrapped,true,12.,1.);
    assert(wrapped.rewritten && !wrapped.fallback && wrapped.speech==line);
    auto nested=English::repair({"Drink.","``I can help.``",""},true,12.,1.);
    assert(nested.fallback && !nested.rewritten);
    auto expired=English::repair({"Drink.","`I can help.`",""},true,12.,12.);
    assert(expired.fallback && !expired.rewritten);

    std::cout<<"English reply boundary passed\n";
}
