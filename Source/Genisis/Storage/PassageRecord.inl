// Persist only ownership, direction and time. The material still belongs to
// the fitting bill. Derive the aperture and side so they cannot disagree.
void archivePassages(Record& r){
    r.list(passages,[&](Passage& d){
        r(d.owner,d.actor,d.beat,d.leaving);
    },unsigned(size()));
}
bool validPassages() const {
    DecisionFlags seen(size()),operating(size());
    for(auto& d:passages){
        if(d.owner<0 || d.actor<0 || !member(d.owner) || !member(d.actor) || seen[d.actor] ||
           d.beat<0 || d.beat>Doorway::total || (!d.moving() && d.leaving)) return false;
        auto& host=people[d.owner];
        auto& actor=people[d.actor];
        if(!hasEntrance(host) || !host.project.claimed() || host.project.orientation<0 || host.project.orientation>3 ||
           actor.pos.distance(host.project.entry(host.site))>=.32 ||
           (d.moving() && operating[d.owner])) return false;
        seen[d.actor]=true;
        if(d.moving()) operating[d.owner]=true;
    }
    return true;
}
// Before schema 80 a sleeper at the assigned entry was already shown
// in bed. Preserve that side on an ordinary load. Tapes retain the old walk.
void migrateSleepers(){
    for(int i=0;i<size();++i){
        auto& p=people[i];
        if(!member(i) || p.task!=Sleep) continue;
        int site=place(i);
        if(usesDoor(i,site) && p.pos.distance(fittingSite(people[site]))<.32){
            passages.push_back({site,i,Doorway::total,false});
        }
    }
}
