#pragma once
#include "Life.h"
#include "Environment/Products.h"

namespace Clearing {
struct Point {
    double x=0,y=0;
    double distance(Point b) const {return std::hypot(x-b.x,y-b.y);}
    bool walk(Point goal,double speed){
        double d=distance(goal);
        if(d<=speed){*this=goal;return true;}
        x+=(goal.x-x)*speed/d;
        y+=(goal.y-y)*speed/d;
        return false;
    }
};
struct Watershed {
    unsigned seed=731;
    int terrainVersion=1;
    static constexpr int ContinentalTerrain=4;
    bool continental() const {return terrainVersion==ContinentalTerrain;}
    Terrain terrain() const {return {seed,continental()};}
    static constexpr int CampTerrain=3;
    bool ecology() const {return terrainVersion>=2 && terrainVersion<=ContinentalTerrain;}
    GroundAssessment assessGround(Point q) const {
        if(terrainVersion) return ground(terrain(),q.x,q.y,lakeBank(q));
        // Generation zero predates the terrain sampler. Use its saved landscape
        // and analytic river instead of substituting a generation-two world.
        const double x=q.x,y=q.y;
        const double grade=unit(std::hypot(relief(x+2,y)-relief(x-2,y),relief(x,y+2)-relief(x,y-2))/400);
        const double margin=std::min(lakeBank(q),fabs(y-channel(x))-2.8);
        const bool marsh=region(q)==Marsh,rock=region(q)==Ridge;
        const double flood=std::max(unit(1-margin/6.),marsh?unit(1-fabs(x)/9.):0.);
        const double wet=unit((marsh?.68:rock?.1:.22)+mud*.18+flood*.3);
        const double fit=unit(1-.55*grade-.35*flood-.25*wet);
        return {relief(x,y)*.01,grade,wet,rock?.92:marsh?.26:.74,0,rock?.95:marsh?.38:.81-.25*grade,
            flood,0,fit,1-fit,rock?1.:0.,0,marsh?Habitat::Shore:rock?Habitat::Upland:Habitat::Meadow};
    }
    Biome biome=Forest;
    std::string regeneration;
    double phase() const {return (seed%731)*.012;}
    double channel(double x) const {
        if(terrainVersion) return terrain().channel(x);
        return 45+8*sin(x*.047+phase())+14*sin(x*.019)+5*std::cos(x*.08);
    }
    bool ford(double x) const {return terrainVersion?fabs(x-terrain().crossing(x))<4:fabs(std::remainder(x,48.))<4;}
    Biome region(Point a) const {
        if(continental()){
            auto t=terrain();
            if(t.ocean(a.x,a.y)) return Ocean;
            if(t.inland(a.x,a.y)<24) return Coast;
            if(t.polar(a.x,a.y)>.62) return Tundra;
            if(t.torrid(a.x,a.y)>.62) return Desert;
            if(t.tropical(a.x,a.y)>.62) return Tropical;
        }
        if(terrainVersion){
            double radius=a.distance({});
            if(radius<32) return biome;
            if(radius<103 && fabs(a.y-channel(a.x))>10){
                double edge=58+27*terrain().noise(a.x,a.y,37,44)+11*terrain().noise(a.x,a.y,16,45);
                if(radius<edge) return biome;
            }
            auto land=terrain().sample(a.x,a.y);
            return land.wet>.56?Marsh:land.stone>.58?Ridge:Forest;
        }
        if(a.distance({0,0})<32) return biome;
        double h=sin(a.x*.018+phase())+.64*cos(a.y*.023+phase());
        return std::abs(a.y-channel(a.x))<10?Marsh:h>.66?Ridge:h<-.54?Marsh:Forest;
    }
    double relief(double x,double y) const {
        if(terrainVersion) return terrain().sample(x,y).elevation;
        double base=sin(x*.14)*65+cos(y*.16)*72+sin((x+y)*.32)*23+sin(x*.044)*310;
        double blend=std::clamp((hypot(x,y)-27)/40,0.,1.);
        double high=std::max(0.,sin(x*.018+phase())+.64*cos(y*.023+phase())-.56);
        return base+blend*(high*1680+sin(y*.05+phase())*235);
    }
    int mapRadius() const {return continental()?Terrain::halfExtent:500;}
    bool withinMap(Point a) const {
        if(!continental()) return fabs(a.x)<=500 && fabs(a.y)<=500;
        const int half=mapRadius();
        return a.x>=-half && a.x<half && a.y>=-half && a.y<half;
    }
    bool validPlacement(Point p) const {
        if(continental()) return withinMap(p) && !terrain().ocean(p.x,p.y);
        return fabs(p.x)<=600 && fabs(p.y)<=600;
    }
    bool reachable(Point a) const {
        if(!withinMap(a)) return false;
        if(!continental()) return fabs(a.y-channel(a.x))>2.8 || ford(a.x);
        return !terrain().ocean(a.x,a.y) && (terrain().riverDistance(a.x,a.y)>2.8 || ford(a.x));
    }
    double waterWidth(double y) const {
        double taper=std::min({1.,(y+9)*.35,(7-y)*.34});
        return std::max(0.,taper*(2.25+.29*sin(y*1.6)+.19*cos(y*2.9)));
    }
    Point lakeCenter() const {
        if(terrainVersion<CampTerrain) return {-21,4};
        return {-21+1.5*terrain().corner(0,0,94),5*terrain().corner(0,0,95)};
    }
    double lakeRadius(double t) const {
        if(terrainVersion<CampTerrain) return 4.5+.46*sin(3*t)+.22*cos(7*t);
        double phaseShift=3.14*terrain().corner(0,0,96);
        return 4.5+.46*sin(3*t+phaseShift)+.22*cos(7*t-phaseShift);
    }
    Point lakeEdge(double t,double scale=1) const {
        auto center=lakeCenter();
        double radius=lakeRadius(t)*scale;
        return {center.x+cos(t)*radius/.82,center.y+sin(t)*radius};
    }
    double lakeBank(Point a) const {
        if(terrainVersion<CampTerrain){
            double t=atan2(a.y-4,a.x+21);
            return std::hypot((a.x+21)*.82,a.y-4)-4.5-.46*sin(3*t)-.22*cos(7*t);
        }
        auto center=lakeCenter();
        double x=(a.x-center.x)*.82,y=a.y-center.y;
        return std::hypot(x,y)-lakeRadius(atan2(y,x));
    }
    bool dryTreeSite(Point a) const {
        // Include the lake's outer rim, river crossings and the full seasonal flood mesh.
        return reachable(a) && lakeBank(a)>1.35 && fabs(a.y-channel(a.x))>3.9 &&
            !(biome==Marsh && a.y>=-10 && a.y<=8 && fabs(a.x)<waterWidth(a.y)+1.);
    }
    bool low(Point a) const {
        return region(a)==Marsh && fabs(a.x)<waterWidth(a.y);
    }
    bool flooded(Point a) const {return low(a)&&rain()&&intensity>=.7;}
    int time=0,start=300,end=540;
    Climate weather=Shower;
    double intensity=1,mud=0;
    bool active() const {return time>=start && time<end;}
    bool rain() const {return active() && weather==Shower;}
    bool windy() const {return active() && weather==Gale;}
    bool freeze() const {return active() && weather==Frost;}
    void stormNow(){weather=Shower;start=time;end=time+240;}
    void advanceWeather(){
        ++time;
        if(time>end+180){
            start=time+120;
            weather=Climate(1+(seed+time/60)%3);
            end=start+240;
        }
        mud=std::clamp(mud+(rain()?.006*intensity:-.003),0.,1.);
    }
};
}
