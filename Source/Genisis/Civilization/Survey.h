#pragma once
#include "../Environment/Timber.h"
#include "../Roster.h"

namespace Clearing {
// The schedule is always GroupPlan. This is its camp's latest appropriation,
// retained after the volunteers finish so spent markers cannot be refunded.
struct WorkBallot {
    int yes=0,voters=0,until=0;
    ActorSet workVotes;
    bool passed(bool unanimous,int votes) const {
        return voters>0 && (unanimous?votes==voters:votes>voters/2);
    }
};
struct Survey : WorkBallot {
    static constexpr int preparation=5,duration=30,crewLimit=5;
    int limit=0;
    int stockYes=0,allowance=0,reserved=0,used=0;
    ActorSet stockVotes;
    int installed=0;
    TimberBatch markers;
};
}
