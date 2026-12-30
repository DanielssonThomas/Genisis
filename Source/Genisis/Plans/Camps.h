#pragma once
#include "../Watershed.h"
#include "../Civilization/Market.h"
#include "../Civilization/Charter.h"
#include "../Civilization/Survey.h"
#include <vector>
#include <string>

namespace Clearing {
// The original council remains the first camp, including its legacy save fields.
struct CampCouncil : CampMarket {
    // Person::id identifies the worker. Never trust a provider's index or role.
    struct Assignment {
        int actor=0,kind=0,node=-1,start=0,priority=0;
        Point target{};
        bool running=false,paused=false,finished=false;
    };
    struct GroupPlan {
        int planner=0,goal=0;
        std::vector<Assignment> members;
        bool civic=false;
    };
    GroupPlan groupPlan;
    Charter charter;
    Survey trailSurvey;
    struct HuntingVote : WorkBallot {
        ActorSet witnesses;
        int duration=0;
    } gameLimit;
    int leader=-1,nextParty=0;
    std::string government;
};
}
