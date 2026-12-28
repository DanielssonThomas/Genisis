struct DwellingOccupancy {
    int capacity=0,owner=-1,guest=-1,extra=-1;
    bool flooded=false;
    int occupants() const {return int(owner>=0)+int(guest>=0)+int(extra>=0);}
};
int plannedBeds(int i) const {
    auto& p=people[i];
    int house=p.work<180 && p.project.claimed()?p.project.plan().room:p.house;
    return kit[house].capacity;
}
DwellingOccupancy assignedBeds(int i) const {
    auto& host=people[i];
    DwellingOccupancy room;
    room.flooded=flooded(host.site);
    if(host.work!=180 || !host.project.safe() || room.flooded) return room;
    room.capacity=plannedBeds(i);
    // Old single-bed promises give the guest first use, then the owner returns.
    if(room.capacity>0 && time>=host.priorityUntil) room.owner=i;
    if(room.capacity>room.occupants() && host.guest>=0 && people[host.guest].bed==i)
        room.guest=host.guest;
    auto& bay=host.project.extension;
    if(bay.side && bay.work==180 && !host.patching() &&
       !flooded(host.project.bay(host.site)) && kit[Roll].capacity>0){
        ++room.capacity;
        if(bay.guest>=0 && people[bay.guest].bed==i) room.extra=bay.guest;
    }
    return room;
}
bool hosts(int i,int guest) const {
    auto& p=people[i];
    return p.guest==guest || p.project.extension.guest==guest;
}
void leaveBed(int i){
    auto& p=people[i];
    auto& host=people[p.bed];
    if(host.guest==i) host.guest=-1;
    else host.project.extension.guest=-1;
    p.bed=-1;
}
int guestPlace(int i) const {
    int host=people[i].bed;
    if(host<0) return -1;
    auto room=assignedBeds(host);
    return room.guest==i || room.extra==i?host:-1;
}
DwellingOccupancy dwellingOccupancy(int i) const {
    auto room=assignedBeds(i);
    if(room.owner>=0 && guestPlace(i)>=0) room.owner=-1;
    return room;
}
Construction::Shelter shelter(int i) const {
    auto& p=people[i];
    auto& a=p.project;
    auto& def=kit[p.house];
    auto room=dwellingOccupancy(i);
    if(!a.safe() || !p.work || room.flooded) return {0,0,0,0,a.condition};
    double roof=std::clamp((p.work-137)/31.,0.,1.);
    double enclosure=std::clamp((p.work-112)/25.,0.,1.)*a.plan().enclosure;
    double protection=roof*def.protection*(a.claimed()?.7+.3*enclosure:1.);
    if(room.capacity) for(int k=Hearth;k<ItemCount;++k) if(p.furniture[k]) protection+=kit[k].protection;
    return {enclosure,roof,std::min(1.,protection),a.plan().insulation*(p.work>=78),
            a.condition,room.occupants(),room.capacity};
}
bool spareBed(int owner) const {
    auto& p=people[owner];
    auto room=assignedBeds(owner);
    // Keep the owner's place reserved during guest priority and stays elsewhere.
    int base=plannedBeds(owner);
    return (p.guest<0 && base>=2 && room.capacity>=2) ||
        (p.project.extension.guest<0 && room.capacity>base);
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
    a.condition-=wear(a,rain(),flooded(p.site) || (a.extension.side && flooded(a.bay(p.site))),durability(p));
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
