// The only sources are a paid treatment and a cook actually working on site.
using Blaze=Construction::HearthFire;
bool replayBeforeFire=false;
bool hearthHazard(const Person& p) const {
    // At 63 cm the hearth's outer stones end 67 cm short of the exterior rack.
    auto& a=p.project;
    return !replayBeforeFire && a.claimed() && !a.fire.mainDamage && !a.fire.bayDamage && installed(p,Hearth) &&
        installed(p,Rack) && p.rack.sticks>0 && a.walls.condition<Construction::Project::braceAt &&
        a.walls.moisture<.4 && !rain();
}
void igniteRack(int i,Blaze::Source source,int worker=-1){
    auto& p=people[i];
    auto& actor=people[worker<0?i:worker];
    if(actor.collapse || !hearthHazard(p) || !atFitting(actor,p)) return;
    auto& a=p.project;
    auto& f=a.fire;
    p.rack.takeStock(Good::Stick,1);
    ++stockRevision;
    ++f.number;
    f.source=source;
    f.phase=Blaze::RackFlame;
    f.seconds=0;
    f.mainDamage=true;
    a.walls.condition=std::max(.1,a.walls.condition-.1);
    a.repairJob=a.mending=0;
    for(int j=0;j<size();++j)
        if(member(j) && !people[j].collapse && (j==i || hears(i,j)))
            people[j].remember(f.label(p.id)+" / hearth warning / evacuate");
    logEvent(i,Shelter,f.label(p.id)+(source==Blaze::Cooking?" / cooking":" / boiling")+
             " hearth ignited rack / main wall / warned neighbours to evacuate");
}
void stopFire(int i,int worker){
    auto& p=people[i];
    auto& f=p.project.fire;
    f.phase=Blaze::Out;
    logEvent(i,Shelter,f.label(p.id)+(worker<0?" / burned out":" / suppressed outside / one bucket"),worker);
    ++stockRevision;
}
void fireResponse(int i,DecisionFlags& busy){
    auto& p=people[i];
    auto& a=p.project;
    auto& f=a.fire;
    auto& bay=a.extension;
    bool attached=bay.work==180;
    auto extra=a.bay(p.site);
    // The pinned observer is the cook who raised the alarm on site.
    int responder=-1;
    for(int j=0;j<size();++j){
        auto& q=people[j];
        if(!member(j) || q.collapse || (busy[j] && q.partner<0)) continue;
        double mainRange=q.pos.distance(p.site);
        double bayRange=attached?q.pos.distance(extra):100.;
        if(std::min(mainRange,bayRange)<houseRadius+.2){
            cancelJob(j);
            release(q.partner>=0 && q.source<0?q.partner:j);
            auto room=bayRange<mainRange?extra:p.site;
            destination[j]=a.local(room,a.plan().door+1.,(j%3-1)*.85);
            q.reason="Evacuating "+f.label(p.id);
            q.task=navigate(q,destination[j],1.2)?Think:Walk;
            busy[j]=true;
        }else if(adult(j) && !restrictedWork(j) && responder<0 && f.phase==Blaze::RackFlame && mainRange<4 && q.water && q.skills[Bucket] &&
                 q.consent && q.partner<0 && !busy[j] && !q.obligation &&
                 (sees(q,p.site) || (member(i) && !p.collapse && hears(i,j))) &&
                 q.job.type<0 && q.thirst<.96 && !flooded(q.pos) &&
                 q.pos.distance(a.entry(p.site))<1.6){
            responder=j;
        }
    }
    // Even a successful first response must leave everyone a turn to escape.
    if(responder>=0){
        auto& q=people[responder];
        q.takeStock(Good::Water,1);
        q.reason="Dousing the rack from outside";
        busy[responder]=true;
        stopFire(i,responder);
        return;
    }
    ++f.seconds;
    if(f.seconds==Blaze::roofAt){
        f.phase=Blaze::RoofFlame;
        a.walls.condition=std::min(.1,a.walls.condition);
        a.roof.condition=std::min(.2,a.roof.condition);
        logEvent(i,Shelter,f.label(p.id)+" / main roof caught / too dangerous to approach");
    }
    if(f.seconds==Blaze::bayAt && attached && bay.walls.moisture<.4){
        f.phase=Blaze::BayFlame;
        f.bayDamage=true;
        bay.walls.condition=std::min(.2,bay.walls.condition);
        logEvent(i,Shelter,f.label(p.id)+" / sleeping bay walls caught");
    }
    if(f.seconds>=Blaze::burnout) stopFire(i,-1);
}
static bool validHearthFire(const Person& p){
    auto& a=p.project;
    auto& f=a.fire;
    if(!f.number) return !f.source && !f.seconds && !f.phase && !f.mainDamage && !f.bayDamage;
    if(!a.claimed() || p.work!=180 || f.number<0 || f.number>1000000000 ||
       (f.source!=Blaze::Boiling && f.source!=Blaze::Cooking) || !p.furniture[Hearth] || !p.furniture[Rack] ||
       f.seconds<0 || f.seconds>Blaze::burnout || (f.bayDamage && a.extension.work!=180)) return false;
    if(!f.active()) return (f.seconds<Blaze::roofAt && !f.bayDamage) || f.seconds==Blaze::burnout;
    if(!f.mainDamage || f.seconds>=Blaze::burnout) return false;
    if(f.bayDamage) return f.seconds>=Blaze::bayAt && f.phase==Blaze::BayFlame;
    return f.phase==(f.seconds<Blaze::roofAt?Blaze::RackFlame:Blaze::RoofFlame);
}
