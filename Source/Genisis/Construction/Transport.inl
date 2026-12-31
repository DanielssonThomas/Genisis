// A local comparison for a supplied route. A road means the entire selected
// path is already graded. Paving has no approved capability or cost model.
struct HaulAccess {
    bool wheel=false,cart=false,draftHorse=false,road=false;
};
struct HaulCost {
    int units=0,trips=0;
    long long seconds=0,upkeep=0;
    long long labour() const {return seconds+upkeep;}
};
struct HaulComparison {
    HaulCost walk,cart;
    bool useCart=false;
};
HaulComparison compareHaul(const Person& p,Point origin,Point source,int load,HaulAccess access) const {
    if(load<=0 || !withinMap(origin) || !withinMap(source)) return {};
    if(!reachable(origin) || !reachable(source) || flooded(origin) || flooded(source)) return {};
    auto out=timberLeg(p,origin,source,1.);
    auto back=timberLeg(p,source,origin,1.);
    if(!std::isfinite(out.seconds+back.seconds)) return {};

    // One hand load per unit. Freeze weather and fatigue across repeated
    // round trips. Uniform pace factors preserve the ranking of known paths.
    auto cost=[&](int capacity,double emptyPace,double loadedPace,int setup,int maintenance){
        const int trips=1+(load-1)/capacity;
        const auto seconds=std::ceil(out.seconds/emptyPace)+std::ceil(back.seconds/loadedPace)+setup;
        const auto upkeep=std::ceil((out.metres+back.metres)*maintenance/100.);
        return HaulCost{load,trips,trips*static_cast<long long>(seconds),trips*static_cast<long long>(upkeep)};
    };
    HaulComparison result;
    result.walk=cost(1,1.,returnPace(false),0,0);
    constexpr double maxCartGrade=.10;
    if(access.wheel && access.cart && access.draftHorse && std::max(out.steepest,back.steepest)<=maxCartGrade){
        // Hitch and load each trip. Include road maintenance in the choice.
        result.cart=access.road?cost(6,1.15,1.,180,10):cost(6,.9,.75,180,2);
        result.useCart=result.cart.labour()<result.walk.labour();
    }
    return result;
}
