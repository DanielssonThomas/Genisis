// A work decision is personal. A place is founded by a builder's permanent
// ID, independent of the builder's council, rights, household and guest list.
enum class Residence { Expand, Commute, Camp, Relocate, Village, Stay };
struct ResidencePlan {
    Residence choice=Residence::Commute;
    int seam=-1,origin=-1,peer=-1,founder=0;
    int decided=0,units=0,timber=0;
    long long travel=0;
    int collected=0;
    bool supplied=false;
    std::string name;
    int batchLimit() const {return choice==Residence::Camp?3:choice==Residence::Commute?1:0;}
    bool building() const {return choice==Residence::Relocate || choice==Residence::Village;}
    const char* label() const {
        switch(choice){
            case Residence::Expand:return "Expand home";
            case Residence::Commute:return "Daily commute";
            case Residence::Camp:return "Temporary camp";
            case Residence::Relocate:return "Relocate";
            case Residence::Village:return "Found village";
            case Residence::Stay:return "Declined move";
        }
        return "";
    }
    std::string comparison() const {
        return "commute "+std::to_string(travel)+"s / "+std::to_string(units)+" loads / "+
            std::to_string(timber)+" timber"+(supplied?" / supplied":" / short supplies");
    }
};
std::map<int,ResidencePlan> residences;
bool historicalResidences=false;

const ResidencePlan* residence(int i) const {
    auto entry=residences.find(i);
    return entry==residences.end()?nullptr:&entry->second;
}
bool separateHome(int i) const {
    auto* choice=residence(i);
    return choice && choice->building() && people[i].project.claimed();
}
bool renameVillage(int founder,const std::string& word){
    auto entry=residences.find(founder);
    if(entry==residences.end() || entry->second.choice!=Residence::Village ||
       entry->second.founder!=founder+1 || !adult(founder) || !people[founder].consent ||
       word.empty() || !NameOffer{word,word}.valid()) return false;
    entry->second.name=word;
    return true;
}
bool canNameVillage(int i) const {
    auto* move=residence(i);
    return move && move->founder==people[i].id && adult(i) && people[i].consent &&
        separateHome(i) && people[i].pos.distance(people[i].site)<=sightRange;
}
std::string villageName(int i) const {
    auto* move=residence(i);
    if(!move || !move->founder) return {};
    return residences.at(move->founder-1).name;
}

// Avoid consulting unseen stock. The stand survey and the seam must both
// belong to this resident. A roof needs six logs even for the simplest plan.
int localTimber(const Person& actor,Point centre) const {
    int units=0;
    for(int k:actor.discovered){
        const auto& tree=trees[k];
        if(tree.pos.distance(centre)<=sightRange && visibleStock(actor,k))
            units+=tree.stock;
        if(units>=6) return 6;
    }
    return units;
}
ResidencePlan compareResidence(int i,int peer,int origin,int seam) const {
    if(!adult(i) || !adult(peer) || !member(origin) || seam<0 || seam>=int(deposits.size())) return {};
    auto& p=people[i];
    auto& vein=deposits[seam];
    auto source=vein.pos;
    if(!knowsSeam(p,seam) || !vein.units || flooded(source)) return {};
    const int loads=std::min(vein.units,vein.kind==Good::Copper?9:1);
    // No cart, horse or graded route has been supplied by this household.
    auto estimate=compareHaul(p,people[origin].site,source,loads,{});
    const auto cost=estimate.walk.labour();
    ResidencePlan plan{Residence::Commute,seam,origin,peer,0,time,loads,localTimber(p,source),cost};
    plan.supplied=(p.water || (p.known[0] && source.distance(resources[0])<=sightRange)) &&
        (p.provisions || nearbyFruit(p)>=0 || (p.known[1] && source.distance(resources[1])<=sightRange));
    if(!p.consent){plan.choice=Residence::Stay;return plan;}
    if(!cost || loads<2 || !plan.supplied || source.distance(people[origin].site)<=sightRange) return plan;

    // Compare one journey plus construction and six local timber hauls
    // with hauling each load from home. A short stay keeps the original bed.
    const auto single=cost/loads;
    constexpr auto roof=Construction::sequence[Construction::Inspect];
    if(cost-single<roof.end) return plan;
    plan.choice=Residence::Camp;
    if(plan.timber<roof.timber || !p.skills[Branches] || p.project.claimed() || p.work || p.wood ||
       p.guest>=0 || (p.bed>=0 && !hosts(p.bed,i)) || !canWork(i,Build)) return plan;
    int stand=nearestWood(i);
    if(stand<0) return plan;
    auto build=compareHaul(p,p.pos,trees[stand].pos,roof.timber,{}).walk;
    if(!build.trips || cost-single<=roof.end+build.labour()) return plan;
    // A visible, named village can accept another voluntary builder. Local
    // affiliation carries no vote and gives no access to another person's rack.
    for(auto& [j,other]:residences){
        if(!other.founder || !adult(j) || !people[j].consent || !people[j].project.claimed() ||
           people[j].site.distance(source)>sightRange || people[j].pos.distance(p.pos)>6 ||
           !sees(p,people[j].pos) || !sees(people[j],p.pos) || !willingToShare(j,i) ||
           !willingToShare(i,j) || controlled[j]) continue;
        plan.choice=Residence::Village;
        plan.founder=other.founder;
        return plan;
    }
    plan.choice=Residence::Relocate;
    if(p.social>=.55 && vein.units>=18){
        plan.choice=Residence::Village;
        plan.founder=p.id;
        plan.name=p.surname();
        if(plan.name.empty() || !NameOffer{plan.name,plan.name}.valid()) plan.name="Copperfield";
    }
    return plan;
}

void recordResidence(int i,ResidencePlan plan){
    auto& p=people[i];
    p.reason=std::string(plan.label())+" / "+plan.comparison();
    if(plan.choice==Residence::Camp) p.reason+=" / batch work, keep bed";
    if(plan.building()) p.reason+=" / build near seam";
    if(plan.choice==Residence::Stay) p.reason+=" / no consent";
    logEvent(i,plan.choice==Residence::Stay?Refused:Strategy,p.reason,plan.peer);
    residences[i]=std::move(plan);
}

// A work crew is local to the settlement. A willing neighbour can cooperate
// across council lines. Review the normal job and plan constraints per actor.
bool villageWorker(int i,int seam) const {
    auto& p=people[i];
    return !controlled[i] && !waiting[i] && !awaitingAnswer(i) && inbox[i].sender<0 &&
        !scheduled(i) && !restrictedWork(i) && !p.obligation && p.consent &&
        p.work==180 && p.hunger<.4 && p.thirst<.4 && p.tired<.5 &&
        !p.patching() && p.carriedStock(deposits[seam].kind)<3 &&
        knowsSeam(p,seam) && p.pos.distance(deposits[seam].pos)<=sightRange &&
        metalWorker(i) && available(i) && metalInputs(p,MineCopper+seam%2,seam);
}
bool villageShift(int i,const ResidencePlan& plan){
    if(!plan.founder || !separateHome(i) || !villageWorker(i,plan.seam)) return false;
    auto& p=people[i];
    // Reuse ordinary extraction and its pack limits. Never reserve a vein,
    // borrow a council chair or transfer stock when asking for help.
    if(!mineOre(i,plan.seam)) return false;
    for(auto& [j,other]:residences){
        if(i==j || other.founder!=plan.founder || !adult(j) || !separateHome(j) ||
           p.pos.distance(people[j].pos)>6 || !sees(p,people[j].pos) ||
           !villageWorker(j,plan.seam)) continue;
        int proposed=time;
        if(considerAssignment(j,i,MineCopper+plan.seam%2,2,proposed,people[j].skills[StoneAxe])!=Response::Accept ||
           !mineOre(j,plan.seam)) continue;
        logEvent(j,Cooperation,"Village work / "+villageName(j),i);
        break;
    }
    return true;
}
bool returningWithOre(int i) const {
    auto* plan=residence(i);
    return plan && plan->batchLimit() && plan->collected &&
        destination[i].distance(people[plan->origin].site)<.001;
}
void recordLocalExpansion(int i,int origin){
    auto& p=people[i];
    if(historicalResidences || controlled[i] || scheduled(i) || !p.consent || separateHome(i) ||
       !p.tool || !p.skills[StoneAxe]) return;
    for(int k=0;k<int(deposits.size());++k){
        auto move=compareResidence(i,origin,origin,k);
        if(move.choice!=Residence::Commute || !move.travel) continue;
        move.choice=Residence::Expand;
        recordResidence(i,move);
        return;
    }
}
bool waitingForBay(int i) const {
    auto* choice=residence(i);
    if(!choice || choice->choice!=Residence::Expand || !people[i].consent) return false;
    auto& owner=people[choice->origin];
    return owner.consent && owner.extending() && member(choice->origin) && household(i) &&
        household(i)==household(choice->origin);
}
// Only volunteers change jobs. Existing schedules, recovery, care, food and
// water take priority. Neither partner can sign up the other for a move.
bool planResidence(int i){
    auto& p=people[i];
    if(historicalResidences || controlled[i] || !fireside || legacy || !available(i) ||
       scheduled(i) || waiting[i] || awaitingAnswer(i) || inbox[i].sender>=0 ||
       p.task!=Think || p.obligation || urgent(p) || p.hunger>=.5 || p.thirst>=.5 ||
       p.tired>=.55 || !p.skills[StoneAxe] || !p.tool || restrictedWork(i)) return false;
    if(auto* past=residence(i)){
        if(past->building()) return villageShift(i,*past);
        if(past->collected && p.consent){
            if(past->collected<past->batchLimit() && knowsSeam(p,past->seam) &&
               mineOre(i,past->seam)) return true;
            if(member(past->origin) && !flooded(people[past->origin].site) &&
               p.pos.distance(people[past->origin].site)>3){
                destination[i]=people[past->origin].site;
                p.task=Walk;
                p.reason=std::string(past->label())+" / return with ore";
                return true;
            }
            residences[i].collected=0;
        }
        if(time-past->decided<120) return false;
    }
    auto* home=household(i);
    if(!home) return false;
    int peer=home->from==i?home->to:home->from;
    int origin=place(peer);
    if(origin<0 || (place(i)>=0 && place(i)!=origin)) return false;
    for(int seam=0;seam<int(deposits.size());++seam){
        auto move=compareResidence(i,peer,origin,seam);
        if(!move.travel) continue;
        if(move.choice==Residence::Stay){
            recordResidence(i,move);
            return false;
        }
        if(!metalWorker(i) || !metalInputs(p,MineCopper+seam%2,seam)) continue;
        if(move.building()){
            // Survey at the destination. Release a guest's promise only if
            // the normal housing owner accepts an actual accessible project.
            auto lot=survey(i,false,nullptr,true);
            if(lot.location.distance(deposits[seam].pos)<=sightRange && claim(i,lot,true)){
                recordResidence(i,move);
                return false;
            }
            move.choice=Residence::Camp;
            move.founder=0;
            move.name.clear();
        }
        if(!mineOre(i,seam)) return false;
        recordResidence(i,move);
        return true;
    }
    return false;
}
