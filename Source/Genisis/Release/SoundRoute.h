#pragma once
#include "../Decision/Measurement.h"
#include <optional>

namespace Clearing {
enum class SoundView { Warm, Close, Follow, Town, Overview, Done };

struct SoundRoute {
    struct Frame {
        bool valid=false,storm=false;
        SoundView closed=SoundView::Warm,next=SoundView::Warm;
        double zoom=26,tilt=55,angle=0;
        int selected=-1;
        bool following=false,inspect=false;
        std::optional<Point> focus;
    };

    explicit SoundRoute(int actor):resident(actor){}

    // The caller supplies displayed XY from Locate and applies stormNow once
    // after closing the outgoing interval. This observer never steps the world.
    Frame draw(long long ns,const Storm& world,std::optional<Point> shown){
        if(failed || view==SoundView::Done || ns<0 || (last && ns<=*last) || !fullRoster(world)){
            failed=true;
            return {};
        }
        if(!start) start=ns;
        last=ns;
        if(!epoch && ns-*start>=60*second) epoch=ns;
        const long long elapsed=epoch ? ns-*epoch : 0;
        const auto next=epoch ? measuredView(elapsed) : SoundView::Warm;
        const int index=world.workerIndex(resident);
        if(index<0 || int(next)>int(view)+1 ||
           (next==SoundView::Follow && (!shown || !std::isfinite(shown->x) || !std::isfinite(shown->y)))){
            failed=true;
            return {};
        }

        Frame frame;
        frame.valid=true;
        frame.closed=view;
        frame.next=next;
        frame.angle=30.*elapsed/(36*second);
        if(!stormSent && elapsed>=36*second){
            frame.storm=true;
            stormSent=true;
        }
        switch(next){
        case SoundView::Warm:
            frame.focus=world.people[index].pos;
            break;
        case SoundView::Close:
            if(view==SoundView::Warm) close=world.people[index].pos;
            frame.focus=close;
            break;
        case SoundView::Follow:
            frame.zoom=10;
            frame.selected=index;
            frame.following=frame.inspect=true;
            // Seed only on entry. StormView interpolates subsequent displayed poses.
            if(view!=next) frame.focus=shown;
            break;
        case SoundView::Town:{
            frame.zoom=7;
            // Show the west endpoint on entry, then catch up to the measured clock.
            const double pan=view==next ? double(elapsed-2*leg)/leg : 0.;
            frame.focus=Point{-13+26*pan,0};
            break;
        }
        case SoundView::Overview:
            frame.zoom=3;
            frame.focus=Point{};
            break;
        case SoundView::Done:
            break;
        }
        view=next;
        return frame;
    }

private:
    static constexpr long long second=1'000'000'000;
    static constexpr long long leg=45*second;
    static SoundView measuredView(long long elapsed){
        if(elapsed<leg) return SoundView::Close;
        if(elapsed<2*leg) return SoundView::Follow;
        if(elapsed<3*leg) return SoundView::Town;
        return elapsed<4*leg ? SoundView::Overview : SoundView::Done;
    }
    static bool fullRoster(const Storm& world){
        if(world.population()!=RouteMeasurement::RouteSeats) return false;
        // workerIndex verifies the one-based ID against its permanent live adult slot.
        for(int i=0;i<world.size();++i)
            if(world.member(i) && world.workerIndex(world.people[i].id)!=i) return false;
        return true;
    }

    int resident;
    SoundView view=SoundView::Warm;
    std::optional<long long> start,epoch,last;
    Point close;
    bool stormSent=false,failed=false;
};
}
