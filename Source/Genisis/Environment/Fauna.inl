// Indexed by Species. Rates per simulation second, range and movement in metres.
struct Niche {
    double food,water,tire,pace,avoid;
    int peak;
    const char* diet;
    // Product site, breeding quarters, gestation, litter, care, maturity,
    // lifespan (simulation seconds) and additional places on good ground.
    int forage,seasons,gestation,litter,care,maturity,lifespan,places;
};
static constexpr Niche niches[]={
    {.003,.004,.009,.65,6,6,"Grass and herbs",Herbs,3,  360,3, 240, 2160, 34560,8},
    {.004,.008,.006,.38,4,19,"Roots and fungi",Fungi,4,1080,4, 720, 4320, 69120,7},
    {.006,.005,.005,.5,8,11,"Fruit and forage",Berries,2,2160,2,2160,17280,155520,3},
    {.0035,.006,.006,.62,9,7,"Leaves and grass",Herbs,4,1800,1,1080,8640,103680,5},
    {.005,.003,.007,.73,10,22,"Small prey and fruit",Berries,8,600,3,480,4320,51840,5}
};
static double affinity(int kind,const GroundAssessment& g){
    double edge=1-fabs(2*g.canopy-1);
    switch(kind){
        case Hare:return g.planting;
        case Deer:return .48*edge+.52*g.fertility;
        case Bear:return .74*g.canopy+.26*g.stability;
        case Boar:return .46*g.moisture+.54*g.canopy;
        default:return .55*edge+.45*g.drainage;
    }
}
void populate(){
    // Independent candidates per animal, including a few at the edge of camp.
    constexpr int population[]={Hare,Deer,Hare,Boar,Fox,Hare,Deer,Bear,Boar,Fox};
    for(int k=0;k<80;k++){
        const auto* site=regionalYields && k>=72?&outcrops[k%2]:nullptr;
        int kind=site?site->animal:population[k%10];
        std::mt19937 local(seed+817+k*619);
        Point best{};
        double score=-1;
        for(int n=0;n<12;++n){
            double angle=local()%6283*.001;
            double radius=k<16?(kind==Fox?14:23)+local()%14:50+local()%440;
            Point spot{radius*cos(angle),radius*sin(angle)};
            if(site){
                spot={site->center.x+radius*.5*cos(angle),site->center.y+radius*.5*sin(angle)};
                if(region(spot)!=site->zone) continue;
            }
            if(!dryTreeSite(spot) || corridor(spot)) continue;
            if(std::any_of(beasts.begin(),beasts.end(),[&](const Beast& b){return b.pos.distance(spot)<4;})) continue;
            double value=affinity(kind,assessGround(spot));
            if(value>score){best=spot;score=value;}
        }
        if(score>=0) beasts.push_back({best,kind});
    }
}
Point browse(Beast& b,int index,bool hungry){
    auto here=b.pos;
    int epoch=(time+index)%90;
    if(epoch%9==0 || b.rangeGoal.distance({})<.1 || b.rangeGoal.distance(here)>18){
        double best=-1;
        for(int n=0;n<5;++n){
            double angle=(index+n+time/9)*2.39996;
            Point q{here.x+9*cos(angle),here.y+9*sin(angle)};
            if(!dryTreeSite(q)) continue;
            double value=affinity(b.kind,assessGround(q));
            if(value>best){best=value;b.rangeGoal=q;}
        }
    }
    if(hungry){
        if(b.kind==Fox){
            for(auto& prey:beasts) if(prey.kind==Hare && !prey.awayUntil && prey.keeper<0 && prey.pos.distance(here)<8)
                return prey.pos;
        }
        int food=niches[b.kind].forage;
        if(harvest[food].units && productSite(food).distance(here)<16) return productSite(food);
    }
    return b.rangeGoal;
}
void feedWild(Beast& b){
    for(int k:{int(Berries),int(Herbs),int(Fungi)}){
        if(b.pos.distance(productSite(k))>=2 || !harvest[k].take(time,productSpec(k).interval)) continue;
        ++stockRevision;
        break;
    }
    b.hunger=0;
    b.activity=b.kind==Bear?"Eating berries":"Grazing";
}
