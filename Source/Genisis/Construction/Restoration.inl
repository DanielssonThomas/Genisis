bool replayBeforeRestoration=false;
void migrateRepairs(){
    for(auto& resident:people){
        auto& a=resident.project;
        if(!a.claimed() || resident.work!=180) continue;
        // A pre-28 permanent brace occupied a single slot on the original building.
        if(a.repaired && a.fitted>=a.plan().patch) a.braces=1;
        if(!a.mending) continue;
        a.repairJob=a.repair();
        a.mending=a.repairJob?std::min(a.mending,a.effort()-1):0;
    }
}
void historicalRestoration(bool historical){
    const bool exiting=replayBeforeRestoration && !historical;
    replayBeforeRestoration=historical;
    for(auto& resident:people) resident.project.historicalRepairs=historical;
    if(exiting) migrateRepairs();
}
// Keep the invitation. A displaced sleeper walks through the door before
// taking a new task, and can use the same bed again after inspection.
bool evacuate(int i,double speed){
    auto& p=people[i];
    auto& host=people[p.bed>=0?p.bed:i];
    auto& a=host.project;
    if(!a.claimed() || host.work!=180) return false;
    bool bay=a.extension.guest==i;
    if(a.safe() && (!bay || a.bayOpen())) return false;
    auto lot=host.sleepSite(i);
    if(p.pos.distance(lot)>=houseRadius+.2) return false;
    destination[i]=a.local(lot,a.plan().door+1.);
    p.task=Walk;
    p.reason="Evacuating unsafe room";
    return !navigate(p,destination[i],speed);
}
void mend(int i){
    if(replayBeforeRestoration){historicalMend(i);return;}
    auto& p=people[i];
    auto& a=p.project;
    auto job=a.repair();
    if(!p.patching() || !ready(p)){p.task=Think;return;}
    if(p.pos.distance(a.entry(p.workSite()))>.38) return;
    if(a.repairJob!=job){
        a.repairJob=job;
        a.mending=0;
    }
    const int ticks=a.effort();
    if(++a.mending<ticks) return;
    const bool bay=a.atBay();
    Construction::RoomStructure& room=bay?static_cast<Construction::RoomStructure&>(a.extension):a;
    const int bill=a.plan().patch;
    auto timberUsed=p.spendSticks(bill,Oak);
    // Each stage installs a brace once. Later replacements consume lashings
    // without increasing the amount of timber recoverable at demolition.
    const bool temporary=a.needsShore();
    const int required=!temporary && room.shored?2:1;
    if(room.braces<required){
        ++room.braces;
        a.fitted+=bill;
        a.fittings.merge(timberUsed);
    }
    if(temporary){
        for(Construction::Section* part:{static_cast<Construction::Section*>(&room),&room.supports,&room.walls,&room.roof})
            part->condition=std::max(.5,part->condition);
    }else{
        room.brace();
        if(bay){
            a.defects-=a.extension.defects;
            a.extension.defects=0;
        }else a.defects=a.extension.defects;
        // A bay fitting cannot improve drainage or wear at the main footing.
        if(!bay) a.reinforced=true;
        a.repaired=true;
    }
    room.shored=temporary;
    a.mending=a.repairJob=0;
    p.task=Think;
    logEvent(i,Shelter,std::string(bay?"Bay":"Main room")+(temporary?" shored / no beds":" restored")+
             " / "+std::to_string(ticks)+" work / "+std::to_string(bill)+" sticks");
}
