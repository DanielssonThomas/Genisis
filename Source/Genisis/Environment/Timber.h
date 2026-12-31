#pragma once
#include <algorithm>

namespace Clearing {
// The first four IDs are part of ecology schema 18. Older carried timber
// has no recorded species. Never infer one from a nearby stand after load.
enum Wood : int { Oak=0, Spruce=1, Birch=2, Willow=3, Unsorted=4 };

// The integer inventory owns quantity. These counts describe the known
// subset of that inventory, with the remainder explicitly unsorted.
struct TimberBatch {
    int count[Unsorted]{};
    void add(Wood type,int n){
        if(type!=Unsorted) count[type]+=n;
    }
    void merge(const TimberBatch& other){
        for(int i=0;i<Unsorted;++i) count[i]+=other.count[i];
    }
    TimberBatch take(int n,Wood preferred=Unsorted){
        TimberBatch result;
        // Prefer the requested material, then spend light stock first.
        // Units with no recorded provenance fill any remaining balance.
        for(Wood type:{preferred,Willow,Birch,Spruce,Oak}){
            if(type==Unsorted || n<=0) continue;
            int amount=std::min(n,count[type]);
            result.add(type,amount);
            count[type]-=amount;
            n-=amount;
        }
        return result;
    }
    bool valid(int units) const {
        for(int known:count){
            if(known<0 || known>units) return false;
            units-=known;
        }
        return units>=0;
    }
};
}
