// Persist only ownership, direction and time. The material still belongs to
// the fitting bill. Derive the aperture and side so they cannot disagree.
void archivePassages(Record& r){
    r.list(doorDecks,[&](int& owner){r(owner);},unsigned(size()));
    r.list(passages,[&](Passage& d){
        r(d.owner,d.actor,d.beat,d.leaving);
    },unsigned(size()));
}
bool validPassages() const {
    DecisionFlags seen(size()),operating(size());
    for(int owner:doorDecks){
        if(owner<0 || owner>=size() || seen[owner]) return false;
        auto& host=people[owner];
        if(!host.project.spacious || !host.furniture[PivotDoor]) return false;
        seen[owner]=true;
    }
    seen.fill(false);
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
    for(int owner=0;owner<size();++owner) if(member(owner)) admitPriorSleepers(owner);
}
