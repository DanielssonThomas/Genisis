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

    int attempts=0;
    English::Lines valid{"I\xE2\x80\x99ll help.",line,"I liked that idea."};
    auto unchanged=English::repair(valid,true,[&]{++attempts;return English::Lines{};});
    assert(attempts==0 && unchanged.reason==valid.reason && unchanged.speech==line && unchanged.impression==valid.impression);
    assert(English::readable("Meet @Ian by the caf\xC3\xA9."));
    assert(English::readable("Put the grain in the bin."));
    assert(English::readable("Help Una with the water."));
    assert(English::readable("Keep non-food items separate."));
    assert(English::readable("I can do you a favor."));
    assert(English::combinedPrice(.25,.5)==.75);
    assert(English::combinedPrice(-1,.5)==-1 && English::combinedPrice(.5,-1)==-1);
    for(auto invalid:{"Hello, gracias!", "I\x01 need help", "I\x7F need help", "I need \xE6\xB0\xB4", "Hola amigo", "I need water, por favor", "I need water. Je suis fatigue.", "I need water. Ich bin durstig.", "I need agua.", "123", "test\nline", "{\"action\":1}", ""}){
        attempts=0;
        auto fixed=English::repair({invalid,invalid,invalid},true,[&]{
            ++attempts;
            return English::Lines{"...","Bonjour","\xFF"};
        });
        assert(attempts==1 && fixed.reason=="I need to think this through." && fixed.speech=="Sorry, give me a moment." && fixed.impression.empty());
    }
    auto corrected=English::repair({"Hola",line,""},true,[&]{return English::Lines{"I'm tired.","Altered.",""};});
    assert(corrected.reason=="I'm tired." && corrected.speech==line);
    auto silent=English::repair({"Drink.","",""},false,[]{assert(false);return English::Lines{};});
    assert(silent.speech.empty());
    auto fallback=English::repair({"Hola","Salut",""},true,[]{return English::Lines{};});
    assert(meeting.commit(actor,choice,snapshot,fallback.speech,0,0,fallback.reason));
    assert(meeting.transcript.size()==original+1 && meeting.transcript.back().words==fallback.speech);

    std::cout<<"English reply boundary passed\n";
}
