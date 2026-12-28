#pragma once
#include "../Environment/Timber.h"
#include <algorithm>
#include <limits>
#include <vector>

namespace Clearing::Inventory {
enum class Good { Food, Water, Stone, Fibre, Stick };

// An offer is one physical batch still carried by its contributor. The free
// pack counters exclude it, even while no recipient has claimed it.
struct Batch {
    Good kind=Good::Food;
    int units=0,expiry=0;
    TimberBatch species;
};
struct Offer {
    Batch goods;
    std::vector<int> permitted;
    int claimant=0,deadline=0;
    bool awaitingReply=false;
    bool permits(int actor) const {
        return std::find(permitted.begin(),permitted.end(),actor)!=permitted.end();
    }
    bool fresh(int now) const {return deadline>now && (!goods.expiry || goods.expiry>now);}
};

struct Stock {
    int stone=0,fibre=0,sticks=0,water=0,provisions=0,foodExpiry=0;
    TimberBatch packWood;
    Offer offer;

    int availableStock(Good kind) const {
        switch(kind){
            case Good::Food: return provisions;
            case Good::Water: return water;
            case Good::Stone: return stone;
            case Good::Fibre: return fibre;
            case Good::Stick: return sticks;
        }
        return 0;
    }
    int carriedStock(Good kind) const {
        return availableStock(kind)+(offer.goods.kind==kind?offer.goods.units:0);
    }
    bool validBatch(const Batch& batch) const {
        if(batch.kind<Good::Food || batch.kind>Good::Stick || batch.units<=0) return false;
        if(batch.expiry<0 || (batch.kind!=Good::Food && batch.expiry)) return false;
        if(!batch.species.valid(batch.kind==Good::Stick?batch.units:0)) return false;
        int freeUnits=availableStock(batch.kind);
        int limit=batch.kind==Good::Water?2:std::numeric_limits<int>::max();
        return freeUnits>=0 && batch.units<=limit-freeUnits;
    }
    double occupiedSpace(bool barrel,Good incoming=Good::Food,int units=0) const {
        auto count=[&](Good kind){return carriedStock(kind)+(incoming==kind?units:0);};
        // Water stays in the bucket. Five servings fit in a separate barrel.
        return count(Good::Stone)*.6+count(Good::Fibre)*.6+count(Good::Stick)*.9+
               .2*std::max(0,count(Good::Food)-(barrel?5:0));
    }
    TimberBatch spendSticks(int units,Wood preferred=Unsorted){
        if(units<=0 || units>sticks) return {};
        sticks-=units;
        return packWood.take(units,preferred);
    }
    bool hasMaterials(int wood,int rock,int cord) const {
        return wood>=0 && rock>=0 && cord>=0 && sticks>=wood && stone>=rock && fibre>=cord;
    }
    TimberBatch spendMaterials(int wood,int rock,int cord,Wood preferred=Unsorted){
        if(!hasMaterials(wood,rock,cord)) return {};
        stone-=rock;
        fibre-=cord;
        return spendSticks(wood,preferred);
    }
    // Callers check the source quantity and the receiver's capacity before
    // moving anything. The batch carries the existing pack's provenance.
    Batch takeStock(Good kind,int units){
        if(units<=0 || units>availableStock(kind)) return {};
        Batch batch{kind,units};
        switch(kind){
            case Good::Food:
                batch.expiry=foodExpiry;
                provisions-=units;
                break;
            case Good::Water: water-=units;break;
            case Good::Stone: stone-=units;break;
            case Good::Fibre: fibre-=units;break;
            case Good::Stick: batch.species=spendSticks(units);break;
        }
        return batch;
    }
    void receiveStock(const Batch& batch){
        switch(batch.kind){
            case Good::Food:
                if(!provisions || (batch.expiry && batch.expiry<foodExpiry)) foodExpiry=batch.expiry;
                provisions+=batch.units;
                break;
            case Good::Water: water+=batch.units;break;
            case Good::Stone: stone+=batch.units;break;
            case Good::Fibre: fibre+=batch.units;break;
            case Good::Stick:
                sticks+=batch.units;
                packWood.merge(batch.species);
                break;
        }
    }
    void returnOffer(){
        receiveStock(offer.goods);
        offer={};
    }
};
}
