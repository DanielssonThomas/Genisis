#pragma once
#include "Intent.h"

namespace Motion {
// Seconds in the presentation clock. Stronger reactions have a shorter attack.
struct Phrasing {
    double delay,duration,strength;
    bool gesture,answer;
};
inline Phrasing phrasing(const Clearing::Storm& s,int i,Feeling mood){
    const auto& l=s.transcript.back();
    const auto& p=s.people[i];
    const bool speaker=l.actor==i;
    const int peer=speaker?l.other:l.actor;
    const double anger=peer>=0?p.ties[peer].anger:0.;
    const double energy=1.-.39*p.tired-.12*(p.injury>0);
    const double open=std::clamp(.65*p.social+.35*p.giving,0.,1.);
    const bool firm=mood==Feeling::Anger || mood==Feeling::Disagree;
    const int slot=(p.id*7+s.turn*3+s.session)%11;
    const double delay=speaker?.04+.21*(1-open):.31+.064*slot;
    const double strength=(.68+.37*open)*energy*(speaker?1.:.7);
    const double duration=firm?1.68+.34*p.forgive:2.08+.38*(1-open)+.35*p.tired;
    const bool quiet=mood==Feeling::Neutral || mood==Feeling::Sad;
    const bool hands=speaker && (!quiet || slot<open*7) &&
        (open>.32 || slot<7 || firm || mood==Feeling::Disbelief || mood==Feeling::Fear);
    // Audiences do not vote by nodding in unison. Give direct partners priority.
    const bool answer=speaker || l.other==i || slot<(mood==Feeling::Neutral?2:5);
    return {delay,std::min(duration,std::max(1.1,s.hold-.2-delay)),
        strength*(firm?.87+.32*anger:1.),hands,answer};
}

inline double rise(double t,double a,double b){
    const double x=std::clamp((t-a)/(b-a),0.,1.);
    return x*x*(3-2*x);
}
inline double accent(double t,double a,double b,double hold,double end){
    return rise(t,a,b)*(1-rise(t,hold,end));
}

// Grip is the origin of Grove's axe. Its edge is 13 cm forward and 26 cm up.
// Match the anticipation and contact intervals of the corresponding Blender keys.
inline double toolPitch(Action action,double t){
    if(action==Action::Hammer)
        return -8+36*accent(t,.02,.26,.30,.48)-20*accent(t,.31,.49,.55,.81);
    const double impact=action==Action::Mine?-111.:-53.;
    return -20+44*accent(t,0,.28,.32,.5)+(impact+20)*accent(t,.3,.49,.55,.91);
}
}
