// Additional decisions in the paused 30-person opening. Use normal ballots,
// work authorization, offer permissions and disk slots in the isolated world.
static const TCHAR* CheckCampCouncils(Clearing::Storm& s){
    using namespace Clearing;
    if(s.size()!=30 || s.campCount()!=3 || s.meetingCamp!=0) return TEXT("council opening");
    constexpr int water=2,scout=4;
    int chairs[3]={-1,-1,-1};
    for(int tick=0;tick<400 && s.talking();++tick){
        if(s.listener>=0) return TEXT("unexpected private conversation");
        const int i=s.speaker();
        // Let the final offline speech and its hold open the next meeting.
        if(i<0 || s.turns==1){s.step();continue;}
        const int c=s.meetingCamp;
        if(c<0 || c>=3 || s.campOf(i)!=c) return TEXT("council speaker");
        if(chairs[c]<0) chairs[c]=i;
        const int vote=s.people[chairs[c]].id;
        const char* action=s.turn?"delegate":(c?"propose-scout":"propose-water");
        if(!s.commit(i,{action,c?scout:water},s.options(i),"",vote)) return TEXT("council ballot");
    }
    if(s.talking() || s.modelDecisions) return TEXT("council voting incomplete");
    for(int c=0;c<3;++c){
        if(chairs[c]<0 || s.council(c).leader!=chairs[c] || s.campOf(chairs[c])!=c)
            return TEXT("foreign or missing chair");
    }
    for(int c=0;c<2;++c){
        const int chair=chairs[c],foreign=chairs[1-c];
        // Both chairs can assign themselves a survey. Their councils select
        // different objectives for that work, water and general exploration.
        int node=0;
        while(node<8 && (!s.reachable(s.waypoint(chair,node)) || s.flooded(s.waypoint(chair,node)))) ++node;
        if(node==8) return TEXT("no reachable survey");
        const int planner=s.people[chair].id;
        Storm::GroupPlan plan{planner,c?scout:water,{{planner,scout,node,s.time,2}}};
        auto invalid=plan;
        invalid.members.front().actor=s.people[foreign].id;
        if(s.proposePlan(chair,invalid) || !s.council(c).groupPlan.members.empty())
            return TEXT("foreign assignment accepted");
        if(s.proposePlan(foreign,plan) || !s.council(c).groupPlan.members.empty()) return TEXT("foreign chair accepted");
        if(!s.proposePlan(chair,plan) || !s.scheduled(chair)) return TEXT("local assignment missing");
    }

    auto& owner=s.people[chairs[1]];
    const int outsider=s.people[chairs[0]].id;
    int ally=-1;
    for(int i=0;i<s.size();++i) if(i!=chairs[1] && s.sameCamp(i,chairs[1]) &&
        s.adult(i) && s.people[i].consent && s.people[i].pos.distance(owner.pos)<=3){
        ally=s.people[i].id;
        break;
    }
    if(ally<0) return TEXT("no local recipient");
    // Seed one unit of personal inventory. All movement goes through the offer API.
    ++owner.stone;
    const int stock=owner.stone;
    const int previous=s.people[ally-1].stone;
    const int foreignStock=s.people[chairs[0]].stone;
    if(s.offerStock(owner.id,{outsider},Storm::Good::Stone,1) || owner.stone!=stock ||
       !s.offerStock(owner.id,{ally},Storm::Good::Stone,1)) return TEXT("offer permissions");
    if(s.reserveStock(outsider,owner.id) || owner.offer.claimant || !s.reserveStock(ally,owner.id) ||
       owner.offer.claimant!=ally || owner.offer.goods.units!=1 || owner.stone!=stock-1 ||
       s.people[chairs[0]].stone!=foreignStock)
        return TEXT("claim permissions");
    VillageFiles::identify(s);
    const FString key=UTF8_TO_TCHAR(s.profileId.c_str());
    auto restored=MakeUnique<Storm>();
    if(VillageFiles::save(s)!=TEXT("Camp saved") || VillageFiles::load(*restored,false,key)!=TEXT("Camp restored") ||
       restored->profileId!=s.profileId || restored->snapshot()!=s.snapshot() || restored->homeCamp!=s.homeCamp)
        return TEXT("council disk round trip");
    for(int c=0;c<2;++c){
        const auto& board=restored->council(c);
        const auto& plan=board.groupPlan;
        if(board.leader!=chairs[c] || board.government!="Elected leader" ||
           plan.goal!=(c?scout:water) || plan.planner!=s.people[chairs[c]].id ||
           plan.members.size()!=1 || plan.members.front().actor!=plan.planner || !restored->scheduled(chairs[c]))
            return TEXT("independent council plan lost");
        UE_LOG(LogTemp,Display,TEXT("CampCouncil camp=%d leader=%d goal=%d actor=%d x=%.2f y=%.2f"),
            c+1,plan.planner,plan.goal,plan.members.front().actor,s.people[chairs[c]].pos.x,s.people[chairs[c]].pos.y);
    }
    const auto& held=restored->people[chairs[1]];
    if(held.offer.goods.kind!=Storm::Good::Stone || held.offer.claimant!=ally ||
       held.stone!=stock-1 || held.offer.goods.units!=1 ||
       restored->reserveStock(outsider,owner.id) || restored->collectStock(outsider,owner.id) ||
       restored->snapshot()!=s.snapshot()) return TEXT("foreign stock mutation after reload");
    // Positive control on the restored copy. Keep the reservation visible in
    // the original inspector until the capture completes.
    if(!restored->collectStock(ally,owner.id) || held.offer.goods.units ||
       restored->people[ally-1].stone!=previous+1 || held.stone!=stock-1)
        return TEXT("local collection after reload");
    UE_LOG(LogTemp,Display,TEXT("CampCouncil owner=%d local=%d outsider=%d foreignAssignment=DENIED foreignOffer=DENIED foreignClaim=DENIED localCollection=PASS disk=PASS"),
        owner.id,ally,outsider);
    return nullptr;
}
