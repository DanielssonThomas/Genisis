bool replayBeforeDuties=false;
bool replayBeforeCare=false;
static constexpr int CareLimit=4;

// A duty is a current shortage, never a second inventory or a reservation.
// Re-evaluate the volunteer when work, health, proximity or stock changes.
bool readyForHome(int i,bool gettingFood=false) const {
    auto& p=people[i];
    return adult(i) && !p.offer.goods.units && (p.task==Think || (gettingFood && p.task==Eat)) && !scheduled(i) && !p.obligation &&
        p.consent && available(i) && maySwitch(i);
}
bool freeForHome(int i,bool gettingFood=false) const {
    return !controlled[i] && !waiting[i] && readyForHome(i,gettingFood) && !awaitingAnswer(i) &&
        (inbox[i].sender<0 || inbox[i].expires<time);
}
bool hasSurplus(int i,Good kind) const {
    auto& p=people[i];
    int reserve=0;
    if(kind==Good::Water && p.thirst>=.35) reserve=1;
    if(kind==Good::Food){
        if(p.foodExpiry && p.foodExpiry<=time) return false;
        if(p.hunger>=.35) reserve=1;
    }
    if(kind==Good::Stick && p.patching()) reserve=p.project.plan().patch;
    return p.availableStock(kind)>reserve;
}
bool canContribute(int i,int peer,Good kind) const {
    return hasSurplus(i,kind) && people[peer].canCarry(kind,1);
}
// A meal eaten during care never enters the recipient's pack. Older
// dependent visits also checked capacity when choosing a caregiver.
bool canFeed(int i,int peer) const {
    return hasSurplus(i,Good::Food) && (!replayBeforeMortality || people[peer].canStoreFood());
}
bool handOver(Agreement& home,int i,int peer,Good kind,const std::string& label){
    auto& p=people[i];
    auto& q=people[peer];
    if(!offerStock(p.id,{q.id},kind,1)) return false;
    if(!reserveStock(q.id,p.id) || !collectStock(q.id,p.id)){
        revokeStock(p.id);
        return false;
    }
    ++home.deliveriesMade;
    civicDuty(campOf(i));
    logEvent(i,Cooperation,"Household #"+std::to_string(home.id)+" / delivered "+label,peer);
    return true;
}
// Provider offers use only the contributor's own surplus. The partner can
// decline. Nothing is withdrawn until the final local action validates.
struct Contribution {
    const char* action;
    Good kind;
    const char* description;
};
static constexpr Contribution contributionsAtHome[]={
    {"home-water",Good::Water,"Water"},
    {"home-meal",Good::Food,"Meal"},
    {"home-repair",Good::Stick,"Repair sticks"}
};
const Contribution* homeOffer(int i,int peer,const std::string& verb) const {
    auto* home=household(i);
    if(replayBeforeDuties || !controlled[i] || !home || home!=household(peer) ||
       !readyForHome(i) || !readyForHome(peer) || (!controlled[peer] && people[peer].assist(i)<=.9)) return nullptr;
    for(auto& item:contributionsAtHome)
        if(verb==item.action && canContribute(i,peer,item.kind)) return &item;
    return nullptr;
}

struct HomeDuty {
    const char* label;
    Good kind;
    int supplier=-1;
};
HomeDuty homeDuty(int i,int peer,bool peerRecovering=false) const {
    auto& p=people[i];
    auto& q=people[peer];
    auto supply=[&](Good kind,const char* label){
        bool willing=!peerRecovering && freeForHome(i) && freeForHome(peer) &&
            q.assist(i)>.9 && p.pos.distance(q.pos)<=3;
        int supplier=-1;
        if(willing && canContribute(peer,i,kind)) supplier=peer;
        else if(freeForHome(i)){
            if(kind==Good::Water && p.known[0] && reachable(resources[0]) && !flooded(resources[0])) supplier=i;
            if(kind==Good::Food && p.known[1] && reachable(resources[1]) && !flooded(resources[1]) &&
               (!ecology() || harvest[Berries].units)) supplier=i;
            if(kind==Good::Stick && canWork(i,Study) && nearestWood(i)>=0) supplier=i;
        }
        return HomeDuty{label,kind,supplier};
    };
    if(!p.carriedStock(Good::Water) && p.thirst>=.35) return supply(Good::Water,"Water");
    if(!p.carriedStock(Good::Food) && p.hunger>=.35) return supply(Good::Food,"Meal");
    if(p.patching() && p.carriedStock(Good::Stick)<p.project.plan().patch) return supply(Good::Stick,"Repair sticks");
    if(p.gestation.started && !p.gestation.lost && !p.gestation.delivered){
        if(!p.gestation.shelter) return {"Need a safe bed",Good::Stick};
        if(!p.gestation.helper) return {"Need a caregiver",Good::Food};
    }
    return {"Supplied",Good::Food};
}

bool supplyHome(Agreement& home,int i,int peer,bool recoveringPeer){
    auto& resident=people[i];
    if(freeForHome(i) && !resident.carriedStock(Good::Food) && resident.hunger>=.35){
        if(canMoveHarvest(i,peer,false) && moveHarvest(i,peer,false)) return true;
        if(moveMeal(i,i,false)) return true;
        if(!recoveringPeer && moveMeal(i,peer,false)){
            ++home.deliveriesMade;
            return true;
        }
    }
    auto dutyNow=homeDuty(i,peer,recoveringPeer);
    if(dutyNow.supplier<0) return false;
    auto& p=people[i];
    if(dutyNow.supplier==i){
        // The supplier can no longer cover this need. Use the resident's
        // normal travel, harvesting, survival and repair handlers.
        if(dutyNow.kind==Good::Water) p.task=Drink;
        else if(dutyNow.kind==Good::Food) p.task=Eat;
        else study(i,4,nearestWood(i));
        return true;
    }
    return handOver(home,peer,i,dutyNow.kind,dutyNow.label);
}

const char* homeStatus(int i,int peer) const {
    for(int actor:{i,peer}){
        auto& f=people[actor].gestation;
        if(f.started && !f.lost && !f.delivered && !f.shelter) return people[actor].patching()?"Repair for family":"Seek safe bed";
    }
    if(place(i)>=0 && place(i)==place(peer)) return "Together";
    if(people[i].extending() || people[peer].extending()) return "Building bay";
    if(people[i].patching() || people[peer].patching()) return "Repair";
    if(place(i)>=0 && place(peer)>=0) return "Separate roofs";
    if(spareBed(i) || spareBed(peer)) return "Can invite";
    if(place(i)>=0 || place(peer)>=0){
        int host=place(i)>=0?i:peer;
        return surveyBay(host,host==i?peer:i).reason;
    }
    return "Need shelter";
}

bool arrangeHousing(int host,int guest){
    if(separateHome(host) || separateHome(guest)) return false;
    if(restrictedWork(host) && !spareBed(host)) return false;
    auto& owner=people[host];
    auto& visitor=people[guest];
    if(owner.work<180 || owner.extending() ||
       !willingToShare(host,guest) || !willingToShare(guest,host)) return false;
    // Reciprocal invitations can leave two partners sleeping apart.
    // Return to the reserved owner bed only when both places are safe.
    if(owner.bed>=0 && guestPlace(guest)==host && assignedBeds(host).owner==host){
        interact(host,owner.bed,Depart);
        leaveBed(host);
        logEvent(host,Shelter,"Household agreed to return to a shared roof",guest);
        return true;
    }
    if(visitor.bed>=0 || owner.bed>=0) return false;
    if(canOffer(host,guest,"invite")) return executeOffer(host,guest,"invite");
    if(place(guest)>=0 || owner.patching() || visitor.work>=180 || !startExtension(host,guest)) return false;
    recordLocalExpansion(guest,host);
    logEvent(host,Shelter,"Household agreed to build a sleeping bay",guest);
    return true;
}
bool nearPatient(int caregiver,int patient) const {
    auto& p=people[patient];
    auto& q=people[caregiver];
    bool rescue=!replayBeforeMortality && criticalCondition(patient);
    return (rescue || (p.collapse>=2 && p.careSeconds<CareLimit)) &&
        p.collapse && q.pos.distance(p.pos)<=3 && sees(q,p.pos);
}
bool urgentCare(int i) const {
    auto& q=people[i];
    return q.task==Rest && member(q.helped) && q.helpedAt<=time && time-q.helpedAt<=CareLimit &&
        nearPatient(i,q.helped);
}
bool mayOfferCare(int caregiver,int patient) const {
    return !replayBeforeCare && member(caregiver) && member(patient) && caregiver!=patient &&
        controlled[caregiver] && household(caregiver) && household(caregiver)==household(patient) &&
        readyForHome(caregiver) && nearPatient(caregiver,patient);
}
void startCare(int caregiver,int patient){
    auto& q=people[caregiver];
    q.task=Rest;
    q.helped=patient;
    q.helpedAt=time;
    note(caregiver,"volunteered for household care");
}

// Presentation only. A completed household action is visible this second.
// It expires as time advances, and is never part of a save or replay input.
int careAt=-1;
std::vector<std::pair<int,int>> careActions;
template<class Visit> void eachTreatment(Visit visit) const {
    if(careAt!=time) return;
    for(auto [giver,patient]:careActions)
        if(member(giver) && member(patient) && people[patient].collapse) visit(giver,patient);
}

// A volunteer gives up one work second per second of assisted rest.
// Leave the final tick to emergency() so recovery has one completion path.
bool provideCare(int caregiver,int patient,DecisionFlags& recovering){
    auto& p=people[patient];
    auto& q=people[caregiver];
    if(!adult(caregiver) || !p.collapse || recovering[caregiver]) return false;
    bool volunteered=q.task==Rest && q.helped==patient && q.helpedAt<=time && time-q.helpedAt<=CareLimit;
    bool fit=nearPatient(caregiver,patient) &&
        q.consent && available(caregiver) && maySwitch(caregiver) && !scheduled(caregiver) && !q.obligation;
    if(!fit){
        if(volunteered) q.task=Think;
        return false;
    }
    if(!volunteered && (!freeForHome(caregiver) || q.assist(patient)<=.9)) return false;
    recovering[caregiver]=true;
    auto recordAid=[&]{
        if(careAt!=time){
            careAt=time;
            careActions.clear();
        }
        careActions.emplace_back(caregiver,patient);
    };
    if(!replayBeforeMortality && criticalCondition(patient)){
        bool supplied=true;
        if(p.thirst>1.18 && hasSurplus(caregiver,Good::Water)){
            p.consumeWater(q.takeStock(Good::Water,1).drinks.first());
            ++stockRevision;
            logEvent(caregiver,Cooperation,"Brought a drink during collapse",patient);
        }else if(p.hunger>1.18 && canFeed(caregiver,patient)){
            p.eatFrom(q,time);
            ++stockRevision;
            logEvent(caregiver,Cooperation,"Brought a meal during collapse",patient);
        }else if(wound[patient] && !p.dressed){
            p.dressed=true;
            logEvent(caregiver,Cooperation,"Dressed a severe wound",patient);
        }else supplied=false;
        if(p.collapse==1 || p.careSeconds==CareLimit){
            if(supplied) recordAid();
            if(volunteered) q.task=Think;
            return true;
        }
    }
    recordAid();
    ++p.careSeconds;
    --p.collapse;
    p.tired=std::max(0.,p.tired-.025);
    q.reason="Household care / "+p.name;
    if(volunteered && (p.careSeconds==CareLimit || p.collapse==1)) q.task=Think;
    if(p.careSeconds==1 || p.careSeconds==CareLimit)
        logEvent(caregiver,Cooperation,"Household care / "+std::to_string(p.careSeconds)+" seconds",patient);
    return true;
}

void dispatchHouseholds(DecisionFlags& recovering){
    // Invitations append facts and may retire old ones. Resolve a pair's
    // agreement by ID again after any housing negotiation.
    std::vector<int> active;
    for(auto& home:agreements)
        if(home.kind==SharedHome && member(home.from) && member(home.to)) active.push_back(home.id);
    for(int id:active){
        auto& home=*fact(id);
        int i=home.from,j=home.to;
        if(!replayBeforeCare && (provideCare(i,j,recovering) || provideCare(j,i,recovering))) continue;
        if(!recovering[i] && freeForHome(i) && supplyHome(home,i,j,recovering[j])) continue;
        if(!recovering[j] && freeForHome(j) && supplyHome(home,j,i,recovering[i])) continue;
        if(recovering[i] || recovering[j] || !freeForHome(i) || !freeForHome(j) ||
           people[i].pos.distance(people[j].pos)>3) continue;
        if(!arrangeHousing(i,j)) arrangeHousing(j,i);
    }
}
