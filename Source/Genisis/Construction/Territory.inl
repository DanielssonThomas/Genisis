// Append-only actor slots preserve evidence across household and council changes.
// Index completed work by resource cell. Rebuild occupancy and consent on demand
// so a departure, unsafe room or expired agreement takes effect immediately.
using Cell=std::pair<int,int>;
struct RegionalUse {
    int worker=-1,visits=0;
};
std::map<Cell,std::vector<RegionalUse>> regionalUse;
std::map<Cell,std::set<std::pair<int,int>>> acknowledgements;
bool historicalTerritory=false;
static Cell claimCell(Point spot){return {resourceCell(spot.x),resourceCell(spot.y)};}
void recordExtraction(int actor,Point spot,int authorizedSite=-1){
    if(historicalTerritory || !member(actor)) return;
    witnessWork(actor,spot,Extract,authorizedSite);
    auto& rows=regionalUse[claimCell(spot)];
    for(auto& row:rows) if(row.worker==actor){
        row.visits=2;
        return;
    }
    rows.push_back({actor,1});
}

struct RegionClaim {
    std::map<int,std::vector<int>> homes,workers;
    std::set<int> camps,recognized;
    std::vector<std::pair<int,int>> signatures;
    std::set<std::array<int,3>> agreements;
    bool disputed=false;
    std::string status() const {
        if(camps.empty()) return "Unclaimed";
        if(disputed) return "Disputed";
        return camps.size()>1?"Shared":"Claimed";
    }
};
RegionClaim regionClaim(int x,int y) const {
    RegionClaim result;
    for(int site=0;site<size();++site){
        auto& p=people[site];
        if(p.work!=180 || !inResourceChunk(p.site,x,y)) continue;
        auto room=assignedBeds(site);
        std::set<int> residents;
        for(int who:{room.owner,room.guest,room.extra}) if(member(who)) residents.insert(campOf(who));
        for(int camp:residents){
            result.homes[camp].push_back(site);
            result.camps.insert(camp);
        }
    }
    auto uses=regionalUse.find({x,y});
    if(uses!=regionalUse.end()) for(auto& row:uses->second) if(row.visits>=2 && member(row.worker)){
        int camp=campOf(row.worker);
        result.workers[camp].push_back(row.worker);
        result.camps.insert(camp);
    }
    auto formal=acknowledgements.find({x,y});
    if(formal!=acknowledgements.end()) for(auto [signer,party]:formal->second)
        if(member(signer) && result.camps.contains(party)){
            result.recognized.insert(party);
            result.signatures.emplace_back(signer,party);
        }
    if(result.homes.empty() && result.workers.size()>1){
        // A meeting on open ground requires reciprocal acknowledgement.
        for(int camp:result.camps) for(int peer:result.camps) if(camp!=peer){
            bool agreed=false;
            if(formal!=acknowledgements.end()) for(auto [signer,party]:formal->second)
                if(member(signer) && campOf(signer)==camp && party==peer) agreed=true;
            if(!agreed) result.disputed=true;
        }
    }
    for(auto& [camp,sites]:result.homes) for(int site:sites){
        for(auto& [other,workers]:result.workers) if(other!=camp)
            for(int worker:workers){
                if(permits(site,worker,Extract)) result.agreements.insert({site,worker,Extract});
                else result.disputed=true;
            }
        for(auto& [other,homes]:result.homes) if(other!=camp)
            for(int home:homes) if(site<home){
                if(permits(site,home,Alter)) result.agreements.insert({site,home,Alter});
                else if(permits(home,site,Alter)) result.agreements.insert({home,site,Alter});
                else result.disputed=true;
            }
    }
    return result;
}
bool canRecognize(int signer,int actor) const {
    return member(signer) && controlled[signer] && localClaimEvidence(signer,actor);
}
bool localClaimEvidence(int signer,int actor) const {
    if(!member(signer) || !member(actor)) return false;
    if(historicalTerritory || !nearby(signer,actor) || sameCamp(signer,actor)) return false;
    auto key=claimCell(people[actor].pos);
    if(claimCell(people[signer].pos)!=key) return false;
    auto it=acknowledgements.find(key);
    if(it!=acknowledgements.end() && it->second.contains({signer,campOf(actor)})) return false;
    // The local party can point to their own bed or completed jobs. The
    // observer's list of neighbours, competing camps and rights stays private.
    int site=place(actor);
    if(site>=0 && claimCell(people[site].site)==key) return true;
    auto use=regionalUse.find(key);
    if(use!=regionalUse.end()) for(auto& row:use->second)
        if(row.worker==actor && row.visits==2) return true;
    return false;
}
bool recognizeClaim(int signer,int actor){
    return canRecognize(signer,actor) && acknowledgeClaim(signer,actor);
}
private:
bool acknowledgeClaim(int signer,int actor){
    acknowledgements[claimCell(people[actor].pos)].emplace(signer,campOf(actor));
    logEvent(signer,Cooperation,"recognized local camp claim",actor);
    return true;
}
public:
