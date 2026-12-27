// Consumer adapter. M4 supplies these properties by site owner at integration.
ShelterSample shelter(int owner) const {
    auto& p=people[owner];
    auto& def=kit[p.house];
    double progress=unit(p.work/180.);
    return {progress,progress,def.protection,progress*(p.furniture[Roll]?.9:.42),
            1,1+int(p.guest>=0),def.capacity};
}
double breeze() const {return windy()?intensity:rain()?.45*intensity:.12;}
double ambient(Point at) const {
    auto land=terrain().sample(at.x,at.y);
    return climateBalance.air(time,rain()?intensity:0,breeze(),freeze()?intensity:0)
        -.08*land.elevation*.01-land.wet*1.3-land.canopy*daylight(time).day*1.7;
}
Exposure exposureAt(int i) const {
    auto& p=people[i];
    int owner=place(i);
    if(owner<0) owner=i;
    bool inside=p.pos.distance(people[owner].site)<(fireside?houseRadius+.2:1.);
    double warmth=fireside?unit((4.5-p.pos.distance({}))/3.):0;
    if(inside && people[owner].furniture[Hearth]) warmth=std::max(warmth,.7);
    double effort=p.load || p.task==Build || p.task==Lift || p.task==Gather?1.:
        p.task==Sleep || p.task==Rest?0.:.43;
    double clothing=p.outfit==Outfit::Winter?1.:p.outfit==Outfit::Summer?.48:0;
    return climateBalance.sample(ambient(p.pos),rain()?intensity:0,breeze(),p.wet,clothing,effort,
        p.task==Sleep && inside,warmth,inside?shelter(owner):ShelterSample{});
}
void exposureStep(int i){
    auto& p=people[i];
    auto e=exposureAt(i);
    p.wet=unit(p.wet+e.soaking-e.drying);
    p.cold=unit(p.cold+e.chill);
    p.tired=unit(p.tired+e.fatigue+p.mass()*.000065);
    p.thirst+=p.mass()*.00008;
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
void recover(int i,double speed){
    auto& p=people[i];
    if(warming(p) && p.pos.distance({})>2.65){
        double angle=i*2.39996;
        navigate(p,{1.9*cos(angle),1.9*sin(angle)},speed);
        return;
    }
    p.tired=std::max(0.,p.tired-.011*(ecology()?exposureAt(i).recovery:1.));
    if((!p.tired && !warming(p)) || (ecology() && (p.hunger>.75 || p.thirst>.75))) p.task=Think;
}
