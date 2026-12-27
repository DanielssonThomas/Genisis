#pragma once

namespace Clearing {
// The first four IDs are part of ecology schema 18. Older carried timber
// has no recorded species. Never infer one from a nearby stand after load.
enum Wood : int { Oak, Spruce, Birch, Willow, Unsorted };

// The integer inventory owns quantity. These counts describe the known
// subset of that inventory, with the remainder explicitly unsorted.
struct TimberBatch {
    int count[Unsorted]{};
    bool valid(int units) const {
        for(int known:count){
            if(known<0 || known>units) return false;
            units-=known;
        }
        return units>=0;
    }
};
}
