static void profile(Record& r,Identity& p){
    r(p.id,p.style,p.rolls,p.name,p.female,p.locked,p.strength,p.dexterity,p.stamina,p.skill,
      p.colour,p.giving,p.forgive);
}
static void individual(Record& r,Person& p){
    profile(r,p);
    r(p.pos.x,p.pos.y,p.site.x,p.site.y,p.wet,p.cold,p.task,p.helped,p.helpedAt,p.wood,
      p.source,p.partner,p.bed,p.until,p.retry,p.memory,p.work,p.seen,p.known,p.discovered,
      p.guest,p.priorityUntil,p.firstUse,p.mealAt,p.taste,p.reason,p.last);
    r(p.thirst,p.hunger,p.tired,p.social,p.trust,p.load,p.slowUntil,p.provisions,p.divert,p.bankSide,
      p.skills,p.clues,p.trials,p.failures,p.teacher,p.stone,p.fibre,p.sticks,p.injury,p.collapse,
      p.detours,p.visits,p.house,p.host,p.proposal,p.trip,p.nextTalk,p.nextStudy,p.obligation,
      p.roomTime,p.riverTrips,p.styleRoof,p.styleWall,p.styleFloor,p.styleTrim,p.pack,p.tool,
      p.consent,p.localRain,p.mood,p.comfort,p.protection,p.crowding,p.joy,p.furniture,
      p.job.type,p.job.other,p.job.skill,p.job.remaining,p.story,p.status,p.goal,p.symptom);
    for(auto& link:p.ties) r(link.trust,link.thanks,link.anger,link.breach,link.apology,link.evidence);
}
void archive(Record& r,int schema=3){
    r(seed,biome,equal,legacy,regeneration,time,start,end,weather,intensity,mud,pairs,revision,feed,rng,trialsRng);
    for(auto& def:kit) r(def.id,def.wood,def.stone,def.fibre,def.capacity,def.footprint,def.protection,def.comfort,def.tag);
    for(auto& site:resources) r(site.x,site.y);
    r.list(trees,[&](Tree& t){r(t.pos.x,t.pos.y,t.stock,t.owner);});
    r.list(agreements,[&](Agreement& a){r(a.id,a.kind,a.from,a.to,a.started,a.finished,a.outcome);});
    r.list(people,[&](Person& p){individual(r,p);});
    if(schema>=2){
        r(decisions,modelDecisions);
        for(int i=0;i<size();i++){
            auto& offer=inbox[i];
            r(sourceLabel[i],publicReason[i],offer.sender,offer.expires,offer.choice.action,offer.choice.target);
        }
        r.list(events,[&](Event& e){r(e.at,e.actor,e.other,e.topic,e.count,e.location.x,e.location.y,e.text);});
    }
    if(schema>=3){
        r(lastAgreement,phaseIndex);
        for(auto& d:digest) r(d.day,d.counts);
        for(auto& p:people) for(auto& landmark:p.landmarks) r(landmark);
    } else if(r.reading){
        lastAgreement=int(agreements.size());
        for(auto& e:events) if(e.at>=0 && e.topic>=0 && e.topic<8) countReport(e.at,e.topic,e.count);
        trimReports();
    }
}
std::string snapshot(){
    Record out;
    out.data<<"Genisis 2 3 0 0 ";
    archive(out);
    return out.data.str()+" EndOfCamp";
}
// Check cross-references only after all indices are known to be safe.
bool validWork(int i) {
    auto& p=people[i];
    auto& job=p.job;
    if(p.partner==i || p.guest==i || p.bed==i || job.other==i) return false;
    if(p.collapse<0 || p.collapse>18 || (p.collapse>0 && p.task!=Rest)) return false;
    if(p.work<180 && p.work>0 && p.wood!=6) return false;
    if(p.task==Build && (p.wood!=6 || p.work>=180)) return false;
    if(p.wood<0 || p.wood>6 || p.sticks<0 || p.fibre<0 || p.stone<0 || p.provisions<0) return false;
    if(p.task==Gather && (p.wood>=6 || p.work==180)) return false;
    if(p.task==Deliver && p.wood>=6) return false;
    if(p.guest>=0 && people[p.guest].bed!=i) return false;
    if(p.bed>=0 && people[p.bed].guest!=i) return false;
    if(p.task==Study && (p.trip<2 || p.trip>4)) return false;
    bool joint=p.task==Lift || p.task==Carry;
    if(joint!=(p.partner>=0)) return false;
    if(joint){
        auto& q=people[p.partner];
        if(q.partner!=i || q.task!=p.task || (p.source>=0)==(q.source>=0)) return false;
        if(p.source>=0 && (p.wood>3 || p.work==180 || p.guest!=p.partner || q.bed!=i || !p.obligation ||
            (p.task==Lift && trees[p.source].stock<3))) return false;
    }
    const bool solo=p.task==Gather || (p.task==Study && p.trip==4);
    if((p.source>=0)!=(solo || (joint && p.guest==p.partner))) return false;
    if(solo && trees[p.source].stock<=0) return false;
    int expected=p.task==Deliver?1:p.task==Carry && p.source>=0?3:0;
    if(p.load!=expected) return false;
    if(p.obligation){
        auto* a=fact(p.obligation);
        if(!a || a->outcome || a->from==a->to || (a->from!=i && a->to!=i)) return false;
        if(a->kind==Ask){
            if(a->from!=i || (joint && a->to!=p.partner)) return false;
        } else if(job.other<0 || a->kind!=job.type ||
                  (a->from==i?a->to:a->from)!=job.other) return false;
    }
    if(job.type==-1) return job.other==-1 && !job.remaining && job.skill==-1;
    if(job.remaining<=0 || p.partner>=0 || p.source>=0 || p.load || p.collapse || p.task==Study) return false;
    if(job.other>=0){
        auto& q=people[job.other];
        return (job.type==Lesson || job.type==Design) && p.obligation &&
            q.obligation==p.obligation && q.job.type==job.type && q.job.other==i &&
            q.job.remaining==job.remaining && q.job.skill==job.skill &&
            (job.type==Design?job.skill==Footings:job.skill>=Rope && job.skill<Footings);
    }
    if(job.type==77) return job.skill>=Rope && job.skill<Footings && job.remaining<=recipes[job.skill].seconds;
    if(job.type==79) return job.skill==0 && job.remaining<=4;
    if(job.type==80) return job.skill==Meal && job.remaining<=9;
    return job.type>100 && job.type<100+ItemCount && job.skill==0;
}
bool restore(const std::string& raw){
    Record in(raw);
    std::string title;
    int version=0;
    in(title,version);
    if(title!="Genisis" || version<1 || version>2) return false;
    int schema=1;
    if(version==2){
        int optimized=0,graph=0;
        in(schema,optimized,graph);
        if((schema<1 || schema>3) || optimized || graph) return false;
    }
    if(!raw.ends_with(" EndOfCamp")) return false;
    Storm next;
    next.archive(in,schema);
    if(!in.data || next.size()<1 || next.size()>30 || next.trees.size()<90 ||
       next.biome>Marsh || next.weather>Frost) return false;
    auto valid=[&](int j){return j>=-1 && j<next.size();};
    if(next.time<0 || next.phaseIndex<0 || next.phaseIndex>5 || next.events.size()>960) return false;
    int previous=0;
    for(auto& a:next.agreements){
        if(a.id<=previous || a.id>next.lastAgreement) return false;
        previous=a.id;
    }
    if(next.modelDecisions<0 || next.decisions<next.modelDecisions) return false;
    for(auto& e:next.events) if(e.at<0 || e.at>next.time || e.actor<0 || !valid(e.actor) ||
        !valid(e.other) || e.topic<Shelter || e.topic>Strategy || e.count<1 ||
        !std::isfinite(e.location.x) || !std::isfinite(e.location.y)) return false;
    for(auto& evt:next.agreements) if(evt.kind<Kept || evt.kind>Lesson || evt.outcome< -2 || evt.outcome>1 ||
       evt.from<0 || evt.to<0 || !valid(evt.from) || !valid(evt.to)) return false;
    for(int i=0;i<next.size();i++){
        auto& p=next.people[i];
        auto& pending=next.inbox[i];
        if(!valid(pending.sender) || pending.sender==i || pending.choice.action.size()>64 ||
           (pending.sender>=0 && pending.choice.target!=i+1)) return false;
        if(p.id!=i+1 || p.style<0 || p.style>7 || p.task<Think || p.task>Study || p.work<0 || p.work>180 || p.house<Lean || p.house>Cabin ||
           !valid(p.partner)||!valid(p.guest)||!valid(p.bed)||!valid(p.job.other)||
           p.source< -1 || p.source>=int(next.trees.size()) || p.obligation<0 ||
           (p.obligation && !next.fact(p.obligation)) || p.story.size()>12) return false;
        for(auto& link:p.ties){
            if((link.breach && !next.fact(link.breach)) || (link.apology && !next.fact(link.apology)) || link.evidence.size()>4) return false;
            for(int id:link.evidence) if(!next.fact(id)) return false;
        }
        if(!std::isfinite(p.pos.x) || !std::isfinite(p.pos.y) || std::abs(p.pos.x)>600 || std::abs(p.pos.y)>600) return false;
        if(p.trip<0||p.trip>4 || (p.trip==4 && p.task==Study && p.source<0)) return false;
        if(p.job.other>=0 && (p.obligation<=0 || next.people[p.job.other].job.other!=i)) return false;
        if(p.job.type>=100+ItemCount || p.job.skill< -1 || p.job.skill>=TechniqueCount) return false;
        if(p.partner>=0 && next.people[p.partner].partner!=i) return false;
        if(p.source>=0 && next.trees[p.source].owner!=i) return false;
        for(int k:p.discovered) if(k<0 || k>=int(next.trees.size())) return false;
    }
    for(auto& t:next.trees) if(!valid(t.owner) || t.stock<0 || t.stock>9 || !std::isfinite(t.pos.x) ||
        !std::isfinite(t.pos.y) || std::abs(t.pos.x)>600 || std::abs(t.pos.y)>600) return false;
    for(int k=0;k<int(next.trees.size());k++){
        int owner=next.trees[k].owner;
        if(owner>=0 && next.people[owner].source!=k) return false;
    }
    for(int i=0;i<next.size();i++) if(!next.validWork(i)) return false;
    next.rebuild();
    *this=std::move(next);
    return true;
}
