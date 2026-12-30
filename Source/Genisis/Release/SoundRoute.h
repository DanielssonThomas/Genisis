#pragma once
#include "../Decision/Measurement.h"
#include <optional>
#include <string_view>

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

    // UE passes switches without the leading dash. Keep this arm closed to
    // other fixtures, replay, commands, user input scripts and audio overrides.
    static constexpr std::string_view requiredSwitches[]={
        "SoundRouteCheck","game","NoSound","RenderOffscreen","unattended","OfflineLock",
        "NoSplash","NoLiveCoding","NoAnalytics","windowed","ResX=1920","ResY=1080","ForceRes","NoVSync"
    };
    static bool allowedSwitch(std::string_view flag){
        for(auto name:requiredSwitches)
            if(flag==name) return true;
        return false;
    }

    static bool fullRoster(const Storm& world){
        if(world.population()!=RouteMeasurement::RouteSeats) return false;
        // workerIndex verifies the one-based ID against its permanent live adult slot.
        for(int i=0;i<world.size();++i)
            if(world.member(i) && world.workerIndex(world.people[i].id)!=i) return false;
        return true;
    }

    // Preview only a copy of the exact pre-roll, including project definitions.
    static int movingResident(Storm preview){
        if(preview.time!=165 || !fullRoster(preview)) return -1;
        auto advanceTo=[&](int limit){
            while(preview.time<limit){
                preview.step();
                if(!fullRoster(preview)) return false;
            }
            return preview.time==limit;
        };
        if(!advanceTo(261)) return -1;
        preview.stormNow();
        if(!advanceTo(270)) return -1;
        const auto entry=preview.people;
        if(!advanceTo(314)) return -1;
        for(int i=0;i<preview.size();++i)
            if(preview.adult(i) && entry[i].pos.distance(preview.people[i].pos)>.1)
                return entry[i].id;
        return -1;
    }

    // Lock both arms to the same construction site before timing begins.
    // The reference storm crosses at 260 regardless of live frame overshoot.
    static std::optional<Point> townSite(Storm preview){
        if(preview.time!=165 || !fullRoster(preview)) return {};
        while(preview.time<359){
            if(preview.time==260) preview.stormNow();
            preview.step();
            if(!fullRoster(preview)) return {};
            for(const auto& person:preview.people)
                if(!person.departed && person.work==180) return person.site;
        }
        return {};
    }

    SoundRoute(int actor,Point site):resident(actor),town(site){}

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
            // Keep the original sweep through centre and finish at the east
            // endpoint. Ease into the site and hold for measured seconds 130–132.
            if(pan>.5){
                const double t=double(elapsed)/second;
                const double u=t<130 ? (t-112.5)/17.5 : t<=132 ? 1. : (135.-t)/3.;
                const double weight=u*u*(3.-2.*u);
                frame.focus->x+=(town.x-frame.focus->x)*weight;
                frame.focus->y=town.y*weight;
            }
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
    int resident;
    Point town;
    SoundView view=SoundView::Warm;
    std::optional<long long> start,epoch,last;
    Point close;
    bool stormSent=false,failed=false;
};
}
