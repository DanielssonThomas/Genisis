#pragma once
#include "../Storm.h"

namespace Motion {
// Render-only interpretation of the current simulation second. No phase clock
// to restore, no inference from a name, a relationship or an inspector label.
struct Appearance {
    double scale=1,youth=0,curl=0,fit=0,hurt=0,fatigue=0,mourning=0;
    bool child=false,expecting=false,recovering=false,wounded=false,bandaged=false;
    int patient=-1;
    Clearing::Outfit outfit(Clearing::Outfit selected) const {
        using Clearing::Outfit;
        return variant() && selected==Outfit::Unclothed?Outfit::Summer:selected;
    }
    // A paused birthday changes the mesh, but the outgoing look toward
    // the caregiver must ease back to ordinary facing only on playback.
    double turnWeight(const Appearance& previous,int rate,double normal) const {
        return !rate && previous.child && !child?0.:normal;
    }
    bool variant() const {return child || expecting || recovering;}
};

// Build once per sync, including while paused. The one-based IDs match
// lastHelper and carer, with zero meaning no visit in this second.
struct Visits {
    struct Targets {int treatment=0,dependent=0;};
    std::array<Targets,Clearing::RosterReadLimit> byHelper;
    explicit Visits(const Clearing::Storm& s){
        s.eachTreatment([&](int i,int patient){byHelper[i].treatment=patient+1;});
        for(int j=0;j<s.size();++j){
            const auto& q=s.people[j];
            if(q.lastCare==s.time && q.carer==q.lastHelper && s.member(q.carer-1) && s.member(j))
                byHelper[q.carer-1].dependent=j+1;
        }
    }
};

inline int attending(const Clearing::Storm& s,int i,const Visits& visits){
    using namespace Clearing;
    const auto& p=s.people[i];
    if(!s.adult(i) || p.collapse || (p.task!=Think && p.task!=Rest) || p.load || p.job.type>=0) return -1;
    const auto& targets=visits.byHelper[i];
    if(targets.treatment) return targets.treatment-1;
    // Require a recorded offer in progress. A household bond or past seconds
    // of treatment alone cannot identify the current helper.
    if(p.task==Rest && s.member(p.helped) && s.time>=p.helpedAt &&
       s.time-p.helpedAt<=Storm::CareLimit){
        const auto& patient=s.people[p.helped];
        if(patient.collapse && (patient.careSeconds || patient.dressed || p.helpedAt==s.time) &&
           s.nearPatient(i,p.helped)) return p.helped;
    }
    return targets.dependent-1;
}

inline int attending(const Clearing::Storm& s,int i){
    return attending(s,i,Visits{s});
}

inline Appearance appearance(const Clearing::Storm& s,int i,const Visits* visits=nullptr){
    using namespace Clearing;
    Appearance a;
    if(!s.member(i)) return a;
    const auto& p=s.people[i];
    auto smooth=[](double t){
        t=std::clamp(t,0.,1.);
        return t*t*(3-2*t);
    };
    a.child=!s.adult(i);
    if(a.child){
        const double years=double(s.ageSeconds(i))/Storm::yearSeconds;
        a.scale=.38+.62*std::clamp(years/18.,0.,1.);
        a.youth=1-smooth((years-9)/9);
        a.curl=1-smooth((years-.25)/1.5);
    }
    const int stage=s.familyStage(i);
    if(stage){
        const double progress=double(s.time-p.gestation.at)/Storm::gestationStageSeconds;
        a.recovering=stage==4;
        a.expecting=!a.recovering;
        a.fit=smooth(a.recovering?4-progress:progress/3);
    }
    a.fatigue=smooth((p.tired-.66)/.34);
    a.wounded=s.wound[i]!=0;
    a.bandaged=a.wounded && p.dressed;
    a.hurt=std::min(1.,p.injury/8.);
    if(s.grieving(i)) a.mourning=smooth(double(Storm::mourningWindow-(s.time-p.learnedAt))/30);
    a.patient=visits?attending(s,i,*visits):attending(s,i);
    return a;
}
}
