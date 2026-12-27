Construction::Shelter shelter(int i) const {
    auto& p=people[i];
    auto& a=p.project;
    auto& def=kit[p.house];
    if(!a.safe() || !p.work) return {0,0,0,0,a.condition};
    double roof=std::clamp((p.work-137)/31.,0.,1.);
    double enclosure=std::clamp((p.work-112)/25.,0.,1.)*a.plan().enclosure;
    int capacity=p.work==180?def.capacity:0;
    int occupants=int(p.bed<0 && time>=p.priorityUntil)+int(p.guest>=0);
    double protection=roof*def.protection*(a.claimed()?.7+.3*enclosure:1.);
    if(capacity) for(int k=Hearth;k<ItemCount;++k) if(p.furniture[k]) protection+=kit[k].protection;
    return {enclosure,roof,std::min(1.,protection),a.plan().insulation*(p.work>=78),
            a.condition,std::min(capacity,occupants),capacity};
}
bool spareBed(int owner) const {
    auto& host=people[owner];
    auto room=shelter(owner);
    return host.guest<0 && room.capacity>room.occupants && !flooded(host.site);
}
static double wear(const Construction::Project& a,bool wet,bool flood,double life=timber(Unsorted).durability){
    double load=a.risk*(a.reinforced?.19:1.)+.04*a.defects;
    double factor=1+.8*(timber(Unsorted).durability-life);
    return factor*(.00065+load*load*.11+wet*.002+flood*.04)/a.plan().strength;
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
    a.condition-=wear(a,rain(),flooded(p.site),durability(p));
    if(a.condition<=0){retireSite(i,true);return;}
    for(double limit:{.72,.42,Construction::Project::evacuation}) if(old>=limit && a.condition<limit)
        logEvent(i,Shelter,std::string(warning(p))+" / repair with "+std::to_string(a.plan().patch)+" sticks");
}
void mend(int i){
    auto& p=people[i];
    auto& a=p.project;
    if(!ready(p)){p.task=Think;return;}
    if(++a.mending<24) return;
    auto brace=p.spendSticks(a.plan().patch,Oak);
    // The stick becomes a permanent brace. Subsequent patches replace worn lashings.
    if(!a.repaired){
        a.fitted+=a.plan().patch;
        a.fittings.merge(brace);
    }
    a.condition=.98;a.mending=a.defects=0;a.repaired=a.reinforced=true;
    p.task=Think;
    logEvent(i,Shelter,"Braced foundation and sealed leaks");
}
