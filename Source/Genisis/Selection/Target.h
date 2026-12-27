#pragma once
#include <algorithm>
#include <cmath>
#include <tuple>

namespace Picking {
enum class Subject { Resident, Wildlife, Supply, Timber, Site, Fire, Woodland, Storage, None, Ground, Patch };
struct Target {
    Subject kind=Subject::None;
    int index=-1, part=0;
    bool operator==(const Target&) const = default;
    explicit operator bool() const {return kind!=Subject::None;}
};

struct Hit {
    Target target;
    double offset,depth;
    bool direct;
    auto rank() const {
        // Separate direct from tolerated hits. For a solid hit compare entry
        // depth within a small band, then aim, semantic priority and stable ID.
        int priority=target.kind==Subject::Woodland?3:target.kind==Subject::Site?2:
            target.kind==Subject::Resident || target.kind==Subject::Wildlife?0:1;
        return std::tuple(!direct,direct?std::floor(depth/25.):offset,priority,
                          offset,depth,target.kind,target.index,target.part);
    }
    bool operator<(const Hit& other) const {return rank()<other.rank();}
};
inline double tolerance(double height){return std::clamp(height/200.,3.,9.);}
inline bool retain(const Hit& current,const Hit& next){
    return current.direct==next.direct && current.offset<=next.offset+.65 &&
        (!next.direct || current.depth<=next.depth+10);
}
}
