#pragma once
#include "../Storm.h"
#include "Layout.h"

// Presentation address. A bay has its own floor and roof, but shares an owner.
struct FHomeRoom {
    int Owner=-1;
    bool Bay=false;
    bool operator==(const FHomeRoom&) const = default;
    explicit operator bool() const {return Owner!=-1;}
    Clearing::Interiors::Layout layout() const {return {Bay};}
    bool spacious(const Clearing::Person& host) const {
        return Bay?host.project.extension.spacious:host.project.spacious;
    }
    bool complete(const Clearing::Storm& world) const {
        if(Owner<0 || Owner>=world.size()) return false;
        const auto& host=world.people[Owner];
        const auto& extra=host.project.extension;
        return host.work==180 && (!Bay || (host.project.claimed() && extra.side && extra.work==180));
    }
    Clearing::Point center(const Clearing::Storm& world) const {
        const auto& host=world.people[Owner];
        return Bay?host.project.bay(host.site):host.site;
    }
    double yaw(const Clearing::Person& host) const {
        if(host.project.claimed()) return 90.*host.project.orientation;
        return (Owner%3-1)*11.+(Owner<4?18:158);
    }
    double deck(const Clearing::Person& host) const {
        if(!host.project.claimed()) return host.house==Clearing::Cabin?55.:0.;
        if(spacious(host)){
            using Plan=Clearing::Interiors::Layout;
            return Plan::floorTop+(host.project.design==Clearing::Construction::Stilt?Plan::raised:0);
        }
        // The Workshop floorboards have 11 cm radii about a 21 cm centre.
        return 33.+(host.project.design==Clearing::Construction::Stilt?46.:0.);
    }
    int places(const Clearing::Storm& world) const {
        return Bay?int(world.kit[Clearing::Roll].capacity>0):world.plannedBeds(Owner);
    }
    double bedSide(const Clearing::Storm& world,int slot) const {
        if(spacious(world.people[Owner])) return layout().bed(slot).center.y;
        return (slot+.5)*244/std::max(1,places(world))-122;
    }
    // Navigation parks a sleeper at the door. Only treat that position as
    // indoors when Grove also presents the sleeper in the assigned bed.
    static FHomeRoom sheltered(const Clearing::Storm& world,int resident){
        if(resident<0 || resident>=world.size() || !world.covered(resident)) return {};
        int home=world.place(resident);
        return {home,world.people[home].project.extension.guest==resident};
    }
    static FHomeRoom sleeping(const Clearing::Storm& world,int resident){
        const auto& p=world.people[resident];
        if(p.task!=Clearing::Sleep) return {};
        auto room=sheltered(world,resident);
        if(!room) return {};
        if(world.usesDoor(resident,room.Owner) && (world.threshold(resident)>=0 || !world.insideDoor(resident))) return {};
        const auto& host=world.people[room.Owner];
        if(host.project.claimed() && p.pos.distance(host.project.entry(room.center(world)))>=.32) return {};
        return room;
    }
    bool encloses(const Clearing::Storm& world,Clearing::Point at) const {
        auto site=center(world);
        const auto& lot=world.people[Owner].project;
        auto out=lot.out(), stakes=lot.stake(Bay);
        double x=at.x-site.x,y=at.y-site.y;
        return std::abs(x*out.x+y*out.y)<stakes.x &&
            std::abs(x*out.y-y*out.x)<stakes.y;
    }
    static FHomeRoom containing(const Clearing::Storm& world,int resident){
        if(resident<0 || resident>=world.size() || world.people[resident].departed) return {};
        if(auto bed=sleeping(world,resident)) return bed;
        const auto at=world.people[resident].pos;
        for(int i=0;i<world.size();++i){
            if(world.people[i].work!=180) continue;
            for(bool extension:{false,true}){
                FHomeRoom room{i,extension};
                if(room.complete(world) && room.encloses(world,at)) return room;
            }
        }
        return {};
    }
    static FHomeRoom dialogue(const Clearing::Storm& world){
        // Completed homes block through traffic. Navigation can leave both
        // assigned residents under the same shelter at its perimeter.
        if(!world.talking() || world.listener<0) return {};
        auto room=sheltered(world,world.initiator);
        if(!room || room!=sheltered(world,world.listener)) return {};
        if(world.third>=0 && room!=sheltered(world,world.third)) return {};
        return room;
    }
};
