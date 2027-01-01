#pragma once
#include <cmath>
#include <initializer_list>

namespace Clearing::Interiors {
// Deck-local centimetres. X goes in through the door, Y across the frontage.
// Rectangles reserve clear floor up to their edges. Adjacent edges may touch.
struct Point2 {
    double x,y;
};
struct Reserve {
    Point2 center;
    double halfX,halfY;
    bool overlaps(Reserve other) const {
        return std::abs(center.x-other.center.x)<halfX+other.halfX &&
               std::abs(center.y-other.center.y)<halfY+other.halfY;
    }
};
struct Bed {
    Point2 center,root,pillow,stop;
    int yaw;
    constexpr Reserve board() const {return {center,yaw?50.:100.,yaw?100.:50.};}
};

struct Layout {
    bool bay;
    static constexpr int wall=25, doorWidth=120, doorHeight=210, landing=120, floorTop=26, raised=46;
    static constexpr int postInset=12, stakeInset=18;
    static constexpr int stairRun(bool raisedDeck){return (raisedDeck?4:1)*26;}
    constexpr int postX() const {return depth()/2+postInset;}
    constexpr int postY() const {return width()/2+postInset;}
    static constexpr int jamb=doorWidth/2+postInset;
    constexpr int depth() const {return bay?240:300;}
    constexpr int width() const {return bay?240:400;}
    constexpr int outerDepth() const {return depth()+2*wall;}
    constexpr int outerWidth() const {return width()+2*wall;}

    // Exterior services belong to the main room even when a bay is occupied.
    static constexpr Point2 rack{205,0}, rackStop{280,0}, privy{-250,-148};
    static constexpr Point2 hearth{-110,-100}, bench{-120,108}, basket{-75,127}, shelf{135,0};
    static constexpr Point2 pot{-82,-165}, post{-132,-169}, hanging{-146,95}, screen{-90,193}, mat{20,0};
    static constexpr Point2 work{-85,0}, seatStop{-85,10}, hearthStop{-100,-10};
    static constexpr Point2 basketStop{-3,50}, shelfStop{70,0};
    static constexpr Point2 seat(int slot){return {bench.x,bench.y+(slot?23.:-23.)};}
    constexpr Point2 talk(int slot) const {
        if(bay) return {-40,slot==2?0.:slot?70.:-70.};
        return slot==2?Point2{65,0}:Point2{-5,slot?45.:-45.};
    }

    // #217: the sampled head extends 110.32 cm behind the sleeper root.
    // The guest bay turns the whole bed, including the pose, across its rear.
    constexpr Bed bed(int slot) const {
        if(bay) return {{70,0},{70,11},{70,-78},{-40,0},90};
        double side=slot?150.:-150.;
        return {{50,side},{61,side},{-28,side},{40,side/3},0};
    }
    constexpr Reserve entrance() const {
        return {{(landing-depth())*.5,0},landing*.5,doorWidth*.5};
    }
    bool inside(Reserve box) const {
        return box.halfX>0 && box.halfY>0 && std::abs(box.center.x)+box.halfX<=depth()*.5 &&
               std::abs(box.center.y)+box.halfY<=width()*.5;
    }
    // Sweep a 100 cm square (94.4 cm measured maximum body width) down
    // the aisle first, then sideways to the individual service stop.
    template<class Visit> void paths(Visit visit) const {
        visit("bed",bed(0).stop);
        if(!bay){
            visit("guest",bed(1).stop);
            visit("hearth",hearthStop);
            visit("bench",seatStop);
            visit("work",work);
            visit("basket",basketStop);
            visit("shelf",shelfStop);
        }
        for(int slot=0;slot<3;++slot) visit("talk",talk(slot));
    }
    struct Path {Reserve aisle,turn;};
    Path path(Point2 stop) const {
        double start=entrance().center.x;
        Reserve aisle{{(start+stop.x)*.5,0},std::abs(start-stop.x)*.5+50,50};
        Reserve turn{{stop.x,stop.y*.5},50,std::abs(stop.y)*.5+50};
        return {aisle,turn};
    }
    bool reaches(Point2 stop,Reserve obstacle) const {
        auto [aisle,turn]=path(stop);
        return inside(aisle) && inside(turn) && !aisle.overlaps(obstacle) && !turn.overlaps(obstacle);
    }
    // Reserve all installable fittings together, including on an empty lot.
    // The floor mat is walkable. A bay uses its host's existing services.
    bool valid() const {
        static const bool mainClear=Layout{false}.clearPaths();
        static const bool bayClear=Layout{true}.clearPaths();
        return bay?bayClear:mainClear;
    }
private:
    bool clearPaths() const {
        const auto first=bed(0), second=bed(1);
        const Reserve solids[]={first.board(),second.board(),{hearth,35,35},{bench,22.5,45},
            {basket,20,20},{shelf,15,20},{pot,24,24},{post,18,18},{hanging,3,25},{screen,33,5}};
        const int count=bay?1:int(sizeof(solids)/sizeof(solids[0]));
        for(int i=0;i<count;++i){
            auto box=solids[i];
            if(!inside(box) || entrance().overlaps(box)) return false;
            for(int j=0;j<i;++j) if(box.overlaps(solids[j])) return false;
            bool clear=true;
            paths([&](const char*,Point2 stop){if(!reaches(stop,box)) clear=false;});
            if(!clear) return false;
        }
        return true;
    }
};
}
