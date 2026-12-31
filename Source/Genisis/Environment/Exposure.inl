double breeze() const {return windy()?intensity:rain()?.45*intensity:.12;}
LocalClimate climateAt(Point at) const {
    // The closed village uses fixed regional weather with its single staple.
    auto season=fireside?seasons[seasonIndex(time,yearSeconds)]:regionalWeather;
    auto map=terrain();
    if(map.continental) season.warming+=7*map.torrid(at.x,at.y)
        +8*map.tropical(at.x,at.y)-17*map.polar(at.x,at.y);
    return localClimate(time,season,map.sample(at.x,at.y),
        rain()?intensity:0,breeze(),freeze()?intensity:0);
}
double ambient(Point at) const {return climateAt(at).air;}
Exposure exposureAt(int i) const {
    auto& p=people[i];
    int owner=place(i);
    bool admitted=owner>=0;
    if(!admitted) owner=i;
    // A worker can stand under a temporary prop without taking a bed.
    bool bayWork=p.work==180 && p.project.extension.shored &&
        p.pos.distance(p.project.bay(p.site))<houseRadius+.2;
    bool inside=bayWork || ((admitted || p.project.shored || p.work<180) &&
        p.pos.distance(people[owner].sleepSite(i))<(fireside?houseRadius+.2:1.));
    double warmth=fireside?unit((4.5-p.pos.distance({}))/3.):0;
    if(admitted && !bayWork && inside && people[owner].furniture[Hearth]) warmth=std::max(warmth,.7);
    double effort=p.load || p.task==Build || p.task==Lift || p.task==Gather?1.:
        p.task==Sleep || p.task==Rest?0.:.43;
    double clothing=p.outfit==Outfit::Winter?1.:p.outfit==Outfit::Summer?.48:0;
    auto local=climateAt(p.pos);
    return climateBalance.sample(local.air,local.rain,local.wind,p.wet,clothing,effort,
        p.task==Sleep && admitted && !bayWork && inside,warmth,inside?(bayWork?roomShelter(i,true):shelter(owner,i)):ShelterSample{});
}
void exposureStep(int i){
    auto& p=people[i];
    auto e=exposureAt(i);
    p.wet=unit(p.wet+e.soaking-e.drying);
    p.cold=unit(p.cold+e.chill);
    p.tired=unit(p.tired+e.fatigue+p.mass(replayBeforeGear)*.000065);
    p.thirst+=p.mass(replayBeforeGear)*.00008;
}
bool warming(const Person& p) const {
    return ecology() && fireside && p.cold>.38 && p.thirst<.73 && p.hunger<.73;
}
bool seekCover(int i){
    auto& p=people[i];
    if(!warming(p) || p.cold<.61 || p.partner>=0 || p.obligation) return false;
    bool room=place(i)>=0;
    p.task=room?Sleep:Rest;
    p.reason=room?"Cold / seeking shelter":p.wet>.3?"Wet / drying at fire":"Cold / seeking warmth";
    // The calling decision records the reason once in the Chronicle.
    return true;
}
struct RestNeeds {
    bool tired,warming,hungry,thirsty;
    bool finished() const {return (!tired && !warming) || hungry || thirsty;}
};
RestNeeds restNeeds(const Person& p) const {
    return {p.tired>0,warming(p),ecology() && p.hunger>.75,ecology() && p.thirst>.75};
}
void recover(int i,double speed){
    auto& p=people[i];
    if(warming(p) && p.pos.distance({})>2.65){
        double angle=i*2.39996;
        navigate(p,{1.9*cos(angle),1.9*sin(angle)},speed);
        return;
    }
    p.tired=std::max(0.,p.tired-.011*(ecology()?exposureAt(i).recovery:1.));
    if(restNeeds(p).finished()) p.task=Think;
}
