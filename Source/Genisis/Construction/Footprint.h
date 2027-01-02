// Included inside Clearing::Construction after Project. Dimensions are in metres.
struct DroppedLog {
    // Cover both Grove meshes, including Woodland's 1.25 cm end grain
    // and Lakeside's branch stub. The long mesh axis is simulation X.
    static constexpr double halfLength=1.0125,radius=.17,scale=.75;
    static constexpr double reach=.40+(halfLength+radius)*scale;
    int index;
    double yaw() const {return index*5.;}
    double offset(bool natural) const {return (index%3)*(natural?20:16);}
    double height(bool natural) const {return (natural?0:10)+index/3*(natural?17:14);}

    // Separating axes of the cardinal reservation and the rotated log.
    bool overlaps(Point delta,Point extent) const {
        // Stacks hold up to nine logs, so all yaw angles lie in [0,40].
        double angle=yaw()*3.141592653589793/180.;
        double c=cos(angle),s=sin(angle);
        for(bool natural:{true,false}){
            double x=delta.x,y=delta.y-offset(natural)*.01;
            if(fabs(x)<=extent.x+scale*(halfLength*c+radius*s) &&
               fabs(y)<=extent.y+scale*(halfLength*s+radius*c) &&
               fabs(x*c+y*s)<=scale*halfLength+extent.x*c+extent.y*s &&
               fabs(y*c-x*s)<=scale*radius+extent.x*s+extent.y*c) return true;
        }
        return false;
    }
};
// Paid latch-side extension of the ordinary landing. Measurements are
// metres in the same forward/right frame as the project and the operator.
struct DoorDeck {
    static constexpr double forward=2.25,right=1.20,depth=.80,width=1.20;
    static Point center(Point site,const Project& lot){return lot.local(site,forward,right);}
    static double clearance(){return std::hypot(depth*.5,width*.5)+.01;}
};
inline constexpr double pileClearance=1.05;
struct Footprint {
    Point site;
    const Project& project;
    bool bay;
    double front,side;
    Footprint(Point center,const Project& lot,bool extra):
        site(center),project(lot),bay(extra),
        front(Interiors::Layout{extra}.outerDepth()*.005),
        side(Interiors::Layout{extra}.outerWidth()*.005){}
    Point relative(Point at) const {
        Point d=project.out();
        double x=at.x-site.x,y=at.y-site.y;
        return {x*d.x+y*d.y,x*d.y-y*d.x};
    }
    double distance(Point at) const {
        auto p=relative(at);
        return std::hypot(std::max(0.,fabs(p.x)-front),std::max(0.,fabs(p.y)-side));
    }
    bool contains(Point at,double margin=0) const {
        auto p=relative(at);
        return fabs(p.x)<=front+margin && fabs(p.y)<=side+margin;
    }
    bool onLanding(Point at,double margin=0) const {
        auto p=relative(at);
        auto end=front+(Interiors::Layout::landing+Interiors::Layout::stairRun(project.design==Stilt))*.01;
        return p.x>=front-margin && p.x<=end+margin && fabs(p.y)<=.64+margin;
    }
    // Clip the whole stride against the open wall rectangle. A resident
    // caught by a reservation can still walk out toward the closest edge.
    bool clears(Point from,Point to) const {
        auto a=relative(from),b=relative(to);
        double depth=front+.08,width=side+.08;
        auto penetration=[&](Point p){return std::min(depth-fabs(p.x),width-fabs(p.y));};
        if(penetration(a)>0) return penetration(b)<penetration(a);
        double enter=0,exit=1;
        auto crosses=[&](double start,double end,double limit){
            if(start==end) return fabs(start)<limit;
            double lo=(-limit-start)/(end-start),hi=(limit-start)/(end-start);
            enter=std::max(enter,std::min(lo,hi));
            exit=std::min(exit,std::max(lo,hi));
            return enter<exit;
        };
        return !crosses(a.x,b.x,depth) || !crosses(a.y,b.y,width);
    }
};
