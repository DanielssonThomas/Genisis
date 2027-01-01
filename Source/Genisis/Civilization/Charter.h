#pragma once
#include <algorithm>
#include <vector>

namespace Clearing {
// One charter per settlement. Officers use stable roster slots. The opening
// meeting's spokesperson and endorsements never appear in these grants.
struct Charter {
    enum Motion : int {
        Assembly=1,Council,Nominee,Crown,Appoint,Work,Stock,ContestWork,ContestStock,Recall,Resolve,Pledge,SurveyVote,GameReport,HuntLimit,
        Cooperate,Federate,Unite,JointSurvey,Recognize
    };
    static const char* label(int action){
        constexpr const char* labels[]={"No charter","Assembly","Elected council","Nominated leader","Crown",
            "Confirm office","Grant work","Grant stock","Challenge work","Challenge stock","Recall officer","Resolve challenge","Pledge marker","Survey trails","Report poor hunting returns","Rest hare snares",
            "Cooperate once","Federate","Unite under chair","Joint survey","Recognize host claim"};
        return action>=Assembly && action<=Recognize?labels[action]:labels[0];
    }
    int duties=0,firstDuty=-1;
    int form=0,yes=0,enrolled=0,question=0;
    bool unanimous=false,pause=false,work=false,stock=false;
    std::vector<int> officers;
    static constexpr int term=720;
    int workUntil=0,stockUntil=0;
    int dispute=0,target=-1;
    int recallCandidate(unsigned selection) const {
        return officers.empty()?-1:officers[selection%officers.size()];
    }
    bool seated(int i) const {
        return std::find(officers.begin(),officers.end(),i)!=officers.end();
    }
    bool suspended(int subject) const {
        return pause && dispute==subject;
    }
};
}
