#pragma once
#include "../Storm.h"

namespace Clearing {
// Game-thread route observation only. The scheduler owns both vectors and its clock.
struct RouteMeasurement {
    static constexpr int RouteSeats=30;
    struct Frame {
        double age,peak;
        uint32_t eligible;
    };

    static double oldest(const std::vector<bool>& waiting,const std::vector<double>& queued,double now){
        double age=0;
        for(int i=0;i<int(waiting.size());++i)
            if(waiting[i]) age=std::max(age,now-queued[i]);
        return age;
    }
    // A reply, timeout or cancellation can retire the oldest wait before the next draw.
    void beforeUpdate(const std::vector<bool>& waiting,const std::vector<double>& queued,double now){
        if(recording) peak=std::max(peak,oldest(waiting,queued,now));
    }
    void boundary(const Storm& world,int i){
        if(recording && world.controlled[i] && !eligible.contains(i) && world.boundary(i)) eligible.add(i);
    }
    Frame sample(const Storm& world,const std::vector<bool>& waiting,const std::vector<double>& queued,double now){
        // Slots are permanent (actor ID minus one), including departed adults.
        // Route export separately checks the actual roster against this one-word format.
        static_assert(RouteSeats<=32);
        if(!recording){
            recording=true;
            for(int i=0;i<world.size();++i){
                if(waiting[i]) eligible.add(i);
                boundary(world,i);
            }
        }
        double age=oldest(waiting,queued,now);
        Frame frame{age,std::max(peak,age),eligible.first};
        peak=0;
        return frame;
    }
private:
    bool recording=false;
    double peak=0;
    ActorSet eligible;
};
}
