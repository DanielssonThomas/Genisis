#pragma once
#include "../Storm.h"

namespace Clearing {
// Sightings and turn reservations belong to a provider session. A sighting identifies
// an animal, never a shared prompt, response or instruction to other witnesses.
struct DecisionSchedule {
    // Only one encounter can own the tactical slot. Reserve at admission,
    // before dispatch, so the reservation also protects queued participants.
    struct Turn {
        static constexpr int CandidateLimit=8;
        int limit=0; // Gameplay uses wall deadlines only. The study opts into a world limit.
        unsigned long long generation=0;
        int actor=-1,round=-1,defender=-1,opponent=-1,assistant=-1,animal=-1,start=0;
        int species=-1,resolve=0,keeper=-1,animalId=0;
        Point defenderPos,opponentPos,assistantPos;
        void reserve(const Storm& world){
            generation=world.encounterGeneration;
            actor=world.turnActor();
            round=world.turnRound;
            defender=world.combatant;
            opponent=world.rival;
            assistant=world.helper;
            animal=world.adversary;
            start=world.time;
            defenderPos=world.people[defender].pos;
            opponentPos=opponent>=0?world.people[opponent].pos:world.beasts[animal].pos;
            if(assistant>=0) assistantPos=world.people[assistant].pos;
            if(animal>=0){
                auto& b=world.beasts[animal];
                animalId=b.id;
                species=b.kind;
                resolve=b.resolve;
                keeper=b.keeper;
            }
        }
        bool current(const Storm& world) const {
            return actor>=0 && generation==world.encounterGeneration && actor==world.turnActor() &&
                round==world.turnRound && defender==world.combatant && opponent==world.rival &&
                assistant==world.helper && animal==world.adversary && world.time>=start;
        }
        bool eligible(const Storm& world) const {
            if(!current(world) || !world.encounterIntact() || !world.readyForTurn(actor)) return false;
            if(!world.readyForTurn(defender)) return false;
            if(opponent>=0 && !world.readyForTurn(opponent)) return false;
            if(assistant>=0 && (!world.helperAvailable() || assistantPos.distance(world.people[assistant].pos)!=0)) return false;
            if(animal>=0){
                auto& b=world.beasts[animal];
                if((animalId && b.id!=animalId) || b.kind!=species || b.resolve!=resolve || b.keeper!=keeper) return false;
            }
            Point target=opponent>=0?world.people[opponent].pos:world.beasts[animal].pos;
            return defenderPos.distance(world.people[defender].pos)==0 && opponentPos.distance(target)==0;
        }
        bool due(const Storm& world) const {
            return limit>0 && current(world) && world.time-start>=limit;
        }
    };
    Turn turn;
    // A turn reaching the queue ahead of a busy model owns its wait from
    // this boundary onward. Repeated world ticks cannot restart its deadline.
    bool admit(const Storm& world,int i,bool pending,bool fallback){
        if(fallback || (pending && (!world.tactical() || turn.current(world)))) return false;
        if(world.tactical()){
            if(i!=world.turnActor()) return false;
            turn.reserve(world);
        }
        return true;
    }
    struct Sighting {
        int observer=-1,until=0;
        bool admitted=false;
        int animalId=0;
    };
    std::vector<Sighting> sightings;
    std::vector<int> threats;

    static int threat(const Storm& world,int actor){
        if(!world.member(actor) || !world.reconsider(actor) || world.stimulusUntil[actor]<=world.time) return -1;
        auto& person=world.people[actor];
        for(int k=0;k<int(world.beasts.size());++k)
            if(world.seesThreat(person,world.beasts[k])) return k;
        return -1;
    }
    void refresh(const Storm& world,bool strict=false){
        threats.assign(world.size(),-1);
        if(strict || world.tactical() || world.talking()) return;
        sightings.resize(world.beasts.size());
        // Before dispatch, elect from current witnesses every tick. After
        // dispatch, freeze this observation window so new signals can re-open it.
        for(auto& event:sightings){
            if(!event.admitted || event.until<=world.time || !world.member(event.observer) ||
               !world.controlled[event.observer]) event={};
        }
        for(int i=0;i<world.size();++i){
            if(!world.controlled[i] || !world.member(i)) continue;
            int k=threats[i]=threat(world,i);
            if(k<0 || world.lowReserves(world.people[i]) || world.inbox[i].sender>=0) continue;
            auto& event=sightings[k];
            if(event.animalId!=world.beasts[k].id){
                event={};
                event.animalId=world.beasts[k].id;
            }
            if(event.admitted) continue;
            if(event.observer<0) event.observer=i;
            event.until=std::max(event.until,world.stimulusUntil[i]);
        }
    }
    void dispatched(int i){
        int k=threats[i];
        if(k>=0 && sightings[k].observer==i) sightings[k].admitted=true;
    }
    bool deferred(const Storm& world,int i) const {
        if(!world.member(i) || i>=int(threats.size())) return false;
        int k=threats[i];
        return k>=0 && sightings[k].observer!=i && !world.lowReserves(world.people[i]) && world.inbox[i].sender<0;
    }
    int priority(const Storm& world,int i) const {
        if(!world.member(i)) return 0;
        if(world.tactical() && world.turnActor()==i) return 5;
        if(i<int(threats.size()) && threats[i]>=0) return 4;
        if(world.talking() || world.inbox[i].sender>=0) return 3;
        if(world.reconsider(i)) return 2;
        return 1;
    }
    // Urgency always wins. On equal priority, favour the camp with less
    // service today. The scan starts after the last charged roster slot.
    bool prefer(const Storm& world,int actor,int previous,bool limited) const {
        if(previous<0) return true;
        const int rank=priority(world,actor),incumbent=priority(world,previous);
        if(rank!=incumbent) return rank>incumbent;
        if(!limited) return false;
        return world.allowance.on(world.time,world.campOf(actor)).calls<
               world.allowance.on(world.time,world.campOf(previous)).calls;
    }
    static bool queueExpired(const Storm& world,double seconds){
        return seconds>=8 && (world.tactical() || !world.talking());
    }
};
}
