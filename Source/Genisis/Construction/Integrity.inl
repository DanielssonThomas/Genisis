Construction::Shelter shelter(int i) const {
    auto& p=people[i];
    auto& a=p.project;
    auto& def=kit[p.house];
    double roof=a.safe()?std::clamp((p.work-137)/31.,0.,1.):0.;
    double integrity=a.condition<.35?.44*a.condition:a.condition;
    double enclosure=std::clamp((p.work-112)/25.,0.,1.)*a.plan().enclosure;
    int capacity=p.work==180 && a.safe()?def.capacity:0;
    return {enclosure,roof,roof*def.protection*integrity*(a.claimed()?.7+.3*enclosure:1.),
        a.plan().insulation*integrity*(p.work>=78),a.condition,
        capacity?int(p.bed<0)+int(p.guest>=0):0,capacity};
}
static double wear(const Construction::Project& a,bool wet,bool flood){
    double load=a.risk*(a.reinforced?.19:1.)+.04*a.defects;
    return (.00065+load*load*.11+wet*.002+flood*.04)/a.plan().strength;
}
const char* warning(const Person& p) const {
    auto& a=p.project;
    if(!a.safe()) return "Unsafe / evacuate";
    if(a.condition<.42) return "Leaking / urgent";
    if(a.condition<.72) return "Cracks / brace";
    if(a.defects) return "Poor fit";
    if(a.risk>.26 && !a.reinforced) return a.prepare?"Needs drainage":"Settlement risk";
    return a.repaired?"Braced":a.reinforced?"Reinforced":"Sound";
}
void inspectStructure(int i){
    auto& p=people[i];
    auto& a=p.project;
    if(!a.claimed() || (time+i)%30) return;
    if(p.work<180){
        if(time-a.lastChange>420 && !controlled[i] && p.partner<0 && p.job.type<0 &&
           (flooded(p.site) || p.bed>=0 || time-a.lastChange>900)) retireSite(i,false);
        return;
    }
    double old=a.condition;
    a.condition-=wear(a,rain(),flooded(p.site));
    if(a.condition<=0){retireSite(i,true);return;}
    for(double limit:{.72,.42,Construction::Project::evacuation}) if(old>=limit && a.condition<limit)
        logEvent(i,Shelter,std::string(warning(p))+" / repair with "+std::to_string(a.plan().patch)+" sticks");
}
void mend(int i){
    auto& p=people[i];
    auto& a=p.project;
    if(!ready(p)){p.task=Think;return;}
    if(++a.mending<24) return;
    p.sticks-=a.plan().patch;
    // The stick becomes a permanent brace. Subsequent patches replace worn lashings.
    if(!a.repaired) a.fitted+=a.plan().patch;
    a.condition=.98;a.mending=a.defects=0;a.repaired=a.reinforced=true;
    p.task=Think;
    logEvent(i,Shelter,"Braced foundation and sealed leaks");
}
