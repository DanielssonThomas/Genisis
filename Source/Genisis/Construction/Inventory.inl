struct Ledger {
    int reserved,transit,loose,used,recoverable;
};
Ledger materials(int i) const {
    auto& p=people[i];
    int installed=p.project.claimed()?Construction::used(p.work):std::min(p.wood,p.work/30);
    int reserved=p.task==Gather && p.source>=0?haulUnits(p,trees[p.source]):
        p.task==Lift && p.source>=0?3:0;
    return {reserved,p.load,p.wood-installed,installed,
        p.wood-installed+int(installed*p.project.plan().salvage)};
}
int haulUnits(const Person& p,const Tree& t) const {
    bool experienced=p.project.trips>=3 && p.effective()>24;
    return (p.skills[StoneAxe] || (p.project.claimed() && experienced)) && p.wood<=4 && t.stock>=2?2:1;
}
bool ready(const Person& p) const {
    if(p.work>=180) return p.project.claimed() && p.project.condition<.72 && p.sticks>=p.project.plan().patch;
    if(!p.project.claimed()) return p.wood==6;
    return p.wood>=Construction::sequence[Construction::stage(p.work)].timber;
}
// An advanced first build brings its extra kit from the existing personal pack.
// No charge until the worker reaches the site.
bool stageKit(Person& p){
    auto& site=p.project;
    int room=site.plan().room;
    if(room==Lean || site.fitted) return true;
    auto& bill=kit[room];
    if(p.sticks<bill.wood || p.stone<bill.stone || p.fibre<bill.fibre) return false;
    site.fitted=bill.wood;site.stone=bill.stone;site.cord=bill.fibre;
    p.sticks-=bill.wood;p.stone-=bill.stone;p.fibre-=bill.fibre;
    return true;
}
void retireSite(int i,bool failed){
    auto& p=people[i];
    auto& a=p.project;
    if(!a.claimed()) return;
    if(p.job.type>=100) cancelJob(i);
    if(p.partner>=0) release(p.source>=0?i:p.partner);
    else if(p.task==Gather || p.task==Build || p.task==Deliver || p.task==Sleep) release(i);
    if(p.guest>=0){
        auto& guest=people[p.guest];
        guest.bed=-1;
        if(guest.task==Sleep) guest.task=Think;
        p.guest=-1;
    }
    int returned=materials(i).recoverable;
    if(returned){
        trees.push_back({a.pile(p.site),returned,-1});
        indexStand(int(trees.size())-1);
        ++stockRevision;
    }
    // Loose timber remains at the lot. Reusable small fittings return to inventory.
    double yield=p.work<54?1.:a.plan().salvage;
    int reclaimed=int(yield*a.fitted);
    for(int left=reclaimed;left>0;left-=9){
        trees.push_back({a.pile(p.site),std::min(9,left),-1});
        indexStand(int(trees.size())-1);
        ++stockRevision;
    }
    p.stone+=int(yield*a.stone);
    p.fibre+=int(yield*a.cord);
    logEvent(i,Shelter,std::string(failed?"Collapse":"Site abandoned")+" / "+
        std::to_string(returned+reclaimed)+" wood recovered at pile");
    int practice=a.practice,completedTrips=a.trips;
    a={};a.practice=practice;a.trips=completedTrips;a.revisit=time+45;
    p.work=p.wood=0;p.house=Lean;p.furniture.reset();p.site={};
    p.firstUse=false;p.priorityUntil=0;
}
