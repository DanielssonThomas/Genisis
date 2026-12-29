struct DwellingOccupancy {
    int capacity=0,owner=-1,guest=-1,extra=-1;
    int mainBeds=0;
    bool flooded=false,bayUsable=false;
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
    if(!member(i) || host.project.fire.active() || host.work!=180 || room.flooded || (replayBeforeRestoration && !host.project.safe())) return room;
    if(host.project.safe()) room.mainBeds=plannedBeds(i);
    room.capacity=room.mainBeds;
    // Old single-bed promises give the guest first use, then the owner returns.
    if(room.capacity>0 && time>=host.priorityUntil) room.owner=i;
    if(room.capacity>room.occupants() && host.guest>=0 && people[host.guest].bed==i)
        room.guest=host.guest;
    auto& bay=host.project.extension;
    // The foundation carries both rooms. A local roof leak only affects its own sleepers.
    bool bayReady=replayBeforeSections?!host.patching():host.project.bayOpen();
    if(bay.side && bay.work==180 && bayReady &&
       !flooded(host.project.bay(host.site)) && kit[Roll].capacity>0){
        room.bayUsable=true;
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
Construction::Shelter shelter(int i,int resident=-1) const {
    return roomShelter(i,resident>=0 && people[i].project.extension.guest==resident);
}
Construction::Shelter roomShelter(int i,bool bayGuest) const {
    auto& p=people[i];
    auto& a=p.project;
    auto& def=kit[p.house];
    auto room=dwellingOccupancy(i);
    const bool bayRoom=bayGuest && (!replayBeforeRestoration || room.extra>=0);
    const auto& shell=bayRoom?static_cast<const Construction::RoomStructure&>(a.extension):a;
    if(replayBeforeRestoration && (!a.safe() || !p.work || room.flooded)) return {0,0,0,0,a.weakest()};
    if(!p.work || room.flooded ||
       (bayRoom && (a.condition<Construction::Project::evacuation || flooded(a.bay(p.site)))) ||
       (shell.weakest()<Construction::Project::evacuation && !shell.shored))
        return {0,0,0,0,shell.weakest(),room.occupants(),room.capacity};
    double roof=std::clamp((p.work-137)/31.,0.,1.);
    double enclosure=std::clamp((p.work-112)/25.,0.,1.)*a.plan().enclosure;
    double protection=roof*def.protection*(a.claimed()?.7+.3*enclosure:1.);
    if(room.capacity && (bayRoom || a.safe())) for(int k=Hearth;k<ItemCount;++k) if(p.furniture[k]) protection+=kit[k].protection;
    double insulation=a.plan().insulation*(p.work>=78)*(1-.4*shell.walls.moisture*shell.walls.mold-.25*shell.moldLevel());
    return {enclosure,roof,std::min(1.,protection),insulation,
            shell.weakest(),room.occupants(),room.capacity};
}
bool spareBed(int owner) const {
    auto& p=people[owner];
    auto room=assignedBeds(owner);
    // Keep the owner's place reserved during guest priority and stays elsewhere.
    return (p.guest<0 && room.mainBeds>=2) ||
        (p.project.extension.guest<0 && room.bayUsable);
}
bool replayBeforeSections=false;
static double sectionWear(const Construction::Project& a,bool wet,bool flood,double life,double risk,int defects){
    double load=risk*(a.reinforced?.19:1.)+.04*defects;
    double factor=1+.8*(timber(Unsorted).durability-life);
    return factor*(.00065+load*load*.11+wet*.002+flood*.04)/a.plan().strength;
}
static double wear(const Construction::Project& a,bool wet,bool flood,double life=timber(Unsorted).durability){
    return sectionWear(a,wet,flood,life,a.risk,a.defects);
}
static void ageRoom(const Construction::Project& a,Construction::RoomStructure& room,const Wood (&boards)[6],
                    const GroundAssessment& soil,double rainfall,bool flood,double risk,int defects,
                    double life=timber(Unsorted).durability){
    // At each inspection rain can enter at the footing or a leaking roof.
    // Drying releases stored water gradually. Rot persists after a dry spell.
    double drain=soil.drainage+(a.reinforced?.4*(1-soil.drainage):0.);
    double runoff=rainfall*(1-drain);
    double leaks=rainfall*unit((.9-room.roof.condition)/.3);
    // The fitted kit bears the common load. Species at each course controls
    // local decay once moisture has had time to accumulate.
    double loss=sectionWear(a,rainfall>0,flood,life,risk,defects);
    if(a.masonry && &room==&a) loss*=.55; // The bay has its own timber kit.
    auto age=[&](Construction::Section& part,Construction::Stage course,double water,double drying){
        double resistance=timber(boards[Construction::sequence[course].timber-1]).durability;
        part.weather(water,drying,loss,resistance);
    };
    age(room,Construction::Footing,.4*flood+.36*runoff+.04*soil.moisture,.12+.5*drain);
    age(room.supports,Construction::Frame,.2*room.moisture+.12*leaks,.25);
    age(room.walls,Construction::Walls,.12*rainfall+.15*leaks+.15*flood,.32);
    age(room.roof,Construction::Roof,.21*rainfall+.2*leaks,.42);
}
const char* warning(const Person& p) const {
    auto& a=p.project;
    if(!replayBeforeRestoration){
        if(a.repair()==Construction::Project::ShoreMain) return "Main unsafe / evacuate";
        if(a.repair()==Construction::Project::ShoreBay) return "Bay unsafe / evacuate";
    }
    if(a.shored || a.extension.shored) return "Temporary cover / restore";
    if(!a.safe()) return "Unsafe / evacuate";
    if(a.extension.work==180 && a.extension.weakest()<a.weakest()){
        if(a.extension.weakest()<Construction::Project::evacuation) return "Bay unsafe / evacuate";
        if(a.extension.weakest()<Construction::Project::leakingAt) return "Bay leaking / urgent";
        if(a.extension.weakest()<Construction::Project::braceAt) return "Bay cracks / brace";
    }
    if(a.repairCondition()<Construction::Project::leakingAt) return "Leaking / urgent";
    if(a.repairCondition()<Construction::Project::braceAt) return "Cracks / brace";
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
    double old=a.repairCondition();
    auto& bay=a.extension;
    if(replayBeforeSections){
        a.condition-=wear(a,rain(),flooded(p.site) || (bay.side && flooded(a.bay(p.site))),durability(p));
    }else{
        double water=rain()?intensity:0.;
        ageRoom(a,a,p.deliveries,assessGround(p.site),water,flooded(p.site),a.risk,a.defects-bay.defects,durability(p,false));
        if(bay.side && bay.work==180){
            auto lot=a.bay(p.site);
            auto soil=assessGround(lot);
            double life=0;
            for(auto board:bay.deliveries) life+=timber(board).durability;
            ageRoom(a,bay,bay.deliveries,soil,water,flooded(lot),soil.hazard(),bay.defects,life/std::size(bay.deliveries));
        }
    }
    if(a.condition<=0 || (replayBeforeRestoration && a.weakest()<=0)){retireSite(i,true);return;}
    if(!replayBeforeRestoration && a.repairJob!=a.repair()) a.mending=a.repairJob=0;
    using Construction::Project;
    for(double limit:{Project::braceAt,Project::leakingAt,Project::evacuation}) if(old>=limit && a.repairCondition()<limit)
        logEvent(i,Shelter,std::string(warning(p))+" / repair with "+std::to_string(a.plan().patch)+" sticks");
}
void historicalMend(int i){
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
    if(a.weakest()<Construction::Project::braceAt || replayBeforeSections) a.brace();
    if(a.extension.work==180 && a.extension.weakest()<Construction::Project::braceAt) a.extension.brace();
    a.mending=a.defects=a.extension.defects=0;a.repaired=a.reinforced=true;
    p.task=Think;
    logEvent(i,Shelter,"Braced foundation and sealed leaks");
}
