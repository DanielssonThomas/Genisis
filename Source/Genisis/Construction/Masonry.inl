// Both stages use the owner's doorway. Inputs remain available for other
// needs until the last work second, so recheck the free pack every tick.
bool replayBeforeMasonry=false;
static constexpr int DressStone=87,FitMasonry=88;
static bool masonryJob(int kind){return kind==DressStone || kind==FitMasonry;}
static const char* masonryAction(int kind){return kind==DressStone?"dress-stone":"fit-masonry";}
static int masonrySeconds(int kind){return kind==DressStone?12:24;}
int repairSeconds(const Person& p) const {
    int work=p.project.effort();
    return !replayBeforeMasonry && p.bronzeAxes?work*2/3:work;
}
bool masonryReady(int i,int kind) const {
    auto& p=people[i];
    auto& a=p.project;
    if(replayBeforeMasonry || !permits(i,i,Alter) || !a.claimed() || p.work!=180 || a.masonry || p.patching() ||
       p.extending() || a.fire.active() || flooded(p.site) || !p.skills[Masonry] ||
       !adult(i) || !canWork(i,Build) || !p.consent || p.rescue || p.collapse ||
       p.payer || p.obligation || p.load || p.task!=Think || scheduled(i) || urgent(p) ||
       (talking() && participant(i))) return false;
    if(kind==DressStone) return !p.dressedStone && p.stone>=2 && (p.tool || p.bronzeAxes);
    return kind==FitMasonry && p.dressedStone==1 && p.sticks>=1;
}
bool canMason(int i,int kind) const {
    return i>=0 && i<size() && available(i) && !awaitingAnswer(i) && trips[i].guide<0 && masonryReady(i,kind);
}
bool startMasonry(int i,int kind){
    if(!canMason(i,kind)) return false;
    auto& p=people[i];
    p.job={kind,-1,0,masonrySeconds(kind)};
    p.reason=kind==DressStone?"Dress two stones at the doorway":"Fit stone with a timber tie";
    return true;
}
bool dressStone(int i){return startMasonry(i,DressStone);}
bool fitMasonry(int i){return startMasonry(i,FitMasonry);}
bool planMasonry(int i){
    auto& p=people[i];
    if(replayBeforeMasonry || controlled[i] || !fireside || !p.skills[Masonry] || p.project.masonry) return false;
    return p.dressedStone?fitMasonry(i):dressStone(i);
}
bool advanceMasonry(int i){
    auto& p=people[i];
    int kind=p.job.type;
    if(!masonryReady(i,kind)){
        cancelJob(i);
        return true;
    }
    auto entry=p.project.entry(p.site);
    if(p.pos.distance(entry)>.38){
        navigate(p,entry,1.1);
        return true;
    }
    if(--p.job.remaining) return true;
    p.job={};
    if(kind==DressStone){
        p.takeStock(Good::Stone,2);
        ++p.dressedStone;
        if(p.bronzeAxes) bronzeJob(i,History::Block);
        logEvent(i,Shelter,"Dressed 2 stone into 1 masonry block");
    }else{
        --p.dressedStone;
        p.spendSticks(1);
        p.project.masonry=true;
        logEvent(i,Shelter,"Masonry fitted / 1 block + 1 stick / slower main room wear");
    }
    return true;
}
