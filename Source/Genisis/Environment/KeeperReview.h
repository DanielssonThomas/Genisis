#pragma once
#include "../Households/CareReview.h"

namespace Clearing::KeeperReview {
inline bool opening(Storm& camp){
    if(!Households::careOpening(camp)) return false;
    auto& p=camp.people[0];
    p.pos=p.site;
    camp.beasts={{p.pos,Storm::Hare}};
    camp.seedWildlife();
    camp.transferAnimal(camp.beasts.front(),0);
    if(p.provisions) p.takeStock(Storm::Good::Food,p.provisions);
    if(p.water) p.takeStock(Storm::Good::Water,p.water);
    p.receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,camp.time+600,1,PlantSpecies::Turnip,camp.time));
    p.receiveStock(Inventory::drink(Inventory::WaterSource::Rain));
    // The other residents decline work so each branch isolates the keeper.
    for(int i=1;i<camp.size();++i) camp.people[i].consent=false;
    camp.time=359;
    return camp.freeForHome(0) && camp.place(0)==0 && camp.validAnimalFamilies();
}

inline bool cycle(Storm& camp){
    if(!opening(camp)) return false;
    auto neglected=camp;
    neglected.people[0].consent=false;
    camp.step();
    neglected.step();
    auto& p=camp.people[0];
    if(p.provisions || p.water || !camp.herd[0] || !camp.beasts[0].fedAt ||
       !neglected.people[0].provisions || !neglected.people[0].water) return false;
    Storm resumed;
    if(!resumed.restore(camp.snapshot()) || resumed.snapshot()!=camp.snapshot()) return false;
    if(resumed.beasts[0].fedAt!=360 || resumed.beasts[0].hunger || resumed.beasts[0].thirst) return false;
    auto successor=resumed;
    successor.people[2].consent=true;
    if(!successor.leave(0) || successor.beasts[0].keeper!=2 || successor.herd[2]!=1 ||
        successor.beasts[0].id!=1 || successor.beasts[0].fedAt!=360 || !successor.validAnimalFamilies()) return false;
    Storm inherited;
    if(!inherited.restoreRoster(successor.snapshot()) || inherited.beasts[0].keeper!=2 ||
        inherited.people[2].id!=3 || inherited.beasts[0].id!=1 || inherited.beasts[0].fedAt!=360) return false;
    for(auto* world:{&camp,&resumed,&neglected}){
        world->time=419;
        world->people[0].task=Think;
        world->people[0].hunger=.55;
        world->step();
    }
    if(camp.snapshot()!=resumed.snapshot() || p.provisions!=1 || p.lots.empty() || p.lots.front().game!=Storm::Hare ||
        p.hides!=1 || p.bones!=1 || camp.herd[0] || !camp.validAnimalFamilies() ||
        !neglected.beasts[0].living() || neglected.people[0].hides || neglected.beasts[0].hunger<=0) return false;
    if(!resumed.restore(camp.snapshot())) return false;
    resumed.wildlifeStep();
    return resumed.people[0].provisions==1 && resumed.people[0].hides==1 && !resumed.modelDecisions;
}
}
