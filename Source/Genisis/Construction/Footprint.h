// Included inside Clearing::Construction after Project. Dimensions are in metres.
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
