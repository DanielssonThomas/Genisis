struct Ledger {
    int reserved,transit,loose,used,recoverable;
};
Ledger materials(int i) const {
    auto& p=people[i];
    int installed=p.project.claimed()?Construction::used(p.progress()):std::min(p.stock(),p.progress()/30);
    int reserved=p.task==Gather && p.source>=0?haulUnits(p,trees[p.source]):
        p.task==Lift && p.source>=0?3:0;
    return {reserved,p.load,p.stock()-installed,installed,
        p.stock()-installed+int(installed*p.project.plan().salvage)};
}
int haulUnits(const Person& p,const Tree& t) const {
    bool experienced=p.project.trips>=3 && p.effective()>24;
    return (p.skills[StoneAxe] || (p.project.claimed() && experienced)) && p.stock()<=4 && t.stock>=2?2:1;
}
bool needsDelivery(const Person& p) const {
    return p.stock()<6 && p.progress()<180 && !bayPaused(p);
}
bool ready(const Person& p) const {
    if(p.patching()) return p.sticks>=p.project.plan().patch;
    if(p.progress()>=180) return false;
    if(!p.project.claimed()) return p.stock()==6;
    if(bayPaused(p)) return false;
    return p.stock()>=Construction::sequence[Construction::stage(p.progress())].timber;
}
// An advanced first build brings its extra kit from the existing personal pack.
// No charge until the worker reaches the site.
bool stageKit(Person& p){
    auto& site=p.project;
    int room=site.plan().room;
    if(room==Lean || site.fitted) return true;
    auto& bill=kit[room];
    if(!p.hasMaterials(bill.wood,bill.stone,bill.fibre)) return false;
    site.fitted=bill.wood;site.stone=bill.stone;site.cord=bill.fibre;
    site.fittings=p.spendMaterials(bill.wood,bill.stone,bill.fibre,Construction::fittingWood(room));
    return true;
}
// Installed boards are a prefix. A new course can only reorder loose stock.
// If the preferred wood is absent, use the next board already at the site.
int boardFor(const Person& p,const Construction::Course& course) const {
    int slot=course.timber-1;
    if(slot<0 || slot>=p.stock()) return -1;
    if(slot>=Construction::used(p.progress())){
        for(int n=slot;n<p.stock();++n) if(p.boards()[n]==course.preferred) return n;
    }
    return slot;
}
double durability(const Person& p,bool includeBay=true) const {
    int n=Construction::used(p.work);
    auto& a=p.project;
    double neutral=timber(Unsorted).durability,sum=0;
    for(int k=0;k<n;++k) sum+=timber(p.deliveries[k]).durability-neutral;
    for(int k=0;k<Unsorted;++k) sum+=a.fittings.count[k]*(timber(Wood(k)).durability-neutral);
    auto& bay=a.extension;
    int extra=includeBay?Construction::used(bay.work):0;
    for(int k=0;k<extra;++k) sum+=timber(bay.deliveries[k]).durability-neutral;
    n+=extra;
    return neutral+sum/std::max(1,n+a.fitted);
}
void retireSite(int i,bool failed){
    auto& p=people[i];
    auto& a=p.project;
    if(!a.claimed()) return;
    releaseDoor(i);
    titles.erase(i);
    if(p.job.type>=100 || masonryJob(p.job.type)) cancelJob(i);
    if(p.partner>=0) release(p.source>=0?i:p.partner);
    else if(p.task==Gather || p.task==Build || p.task==Deliver || p.task==Sleep) release(i);
    for(int id:{p.guest,a.extension.guest}) if(id>=0){
        auto& guest=people[id];
        if(guest.task==Sleep) guest.task=Think;
        leaveBed(id);
    }
    // Keep every loose delivery, then recover the first sound installed
    // boards in construction order. The existing salvage fraction owns quantity.
    p.stone+=p.rack.stone;
    p.fibre+=p.rack.fibre;
    int returned=p.rack.sticks;
    TimberBatch salvaged=p.rack.packWood;
    if(p.rack.provisions) p.receiveStock(p.rack.takeStock(Good::Food,p.rack.provisions));
    // Leave salvaged bins at the demolished building under the depositor's
    // custody. At the placement limit use the existing teardown refund rule.
    for(auto& bin:p.granary){
        auto& owner=people[bin.owner];
        if(owner.deposits.size()<maxPlacements){
            owner.scheduleExpiry(bin.goods.expiry);
            owner.deposits.push_back({std::move(bin.goods),p.site});
        }else owner.receiveStock(bin.goods);
    }
    p.granary.clear();
    p.mealAgreement=0;
    p.rack={};
    auto recover=[&](int work,int wood,auto& boards){
        int installed=Construction::used(work);
        int sound=int(installed*a.plan().salvage);
        for(int k=0;k<wood;++k){
            if(k<sound || k>=installed) salvaged.add(boards[k],1);
            boards[k]=Unsorted;
        }
        returned+=sound+wood-installed;
    };
    recover(p.work,p.wood,p.deliveries);
    recover(a.extension.work,a.extension.wood,a.extension.deliveries);
    double yield=p.work<54?1.:a.plan().salvage;
    int reclaimed=int(yield*a.fitted);
    salvaged.merge(a.fittings.take(reclaimed,Oak));
    int unknown=returned+reclaimed;
    for(int k=0;k<Unsorted;++k){
        putTimber(a.pile(p.site),salvaged.count[k],Wood(k));
        unknown-=salvaged.count[k];
    }
    putTimber(a.pile(p.site),unknown,Unsorted);
    p.stone+=int(yield*a.stone);
    p.fibre+=int(yield*a.cord);
    logEvent(i,Shelter,std::string(failed?"Collapse":"Site abandoned")+" / "+
        std::to_string(returned+reclaimed)+" wood recovered at pile");
    int practice=a.practice,completedTrips=a.trips;
    a={};a.practice=practice;a.trips=completedTrips;a.revisit=time+45;
    p.work=p.wood=0;p.house=Lean;p.furniture.reset();p.site={};
    p.firstUse=false;p.priorityUntil=0;
}
