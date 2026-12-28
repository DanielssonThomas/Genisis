namespace LakeArt {
struct Accent {
    FName hands;
    double phase=0,weight=0,nod=0,shake=0,tilt=0,lean=0;
};
Accent Respond(const Storm& s,int i,Motion::Performance& m,double now,int rate,double yaw,bool detailed){
    using namespace Motion;
    Accent out;
    const auto& line=s.transcript.back();
    const auto& p=s.people[i];
    const bool speaking=line.actor==i;
    if(line.words.empty() || (!speaking && !(line.audience.contains(i)))) return out;
    auto& beat=m.line;
    if(beat.session!=s.session || beat.turn!=s.turn){
        beat.mood=feeling(s,i);
        m.phrase=phrasing(s,i,beat.mood);
        beat.start(s.session,s.turn,p.id,now,m.phrase.duration,m.phrase.delay);
    }
    const auto mood=beat.mood;
    const auto& signal=expression(mood);
    const double t=(now-beat.at)/beat.length;
    if(t<0 || t>=1 || !m.phrase.answer) return out;
    const double strength=m.phrase.strength*(rate>=5?.46:1.);
    const double hold=accent(t,.02,.26,.55,.95)*strength;
    // The animation already contains anticipation and return. Do not attenuate it twice.
    out.phase=t;
    out.weight=accent(t,0,.12,.83,1)*strength;
    if(rate<5 && m.phrase.gesture){
        int variant=beat.variant;
        if(mood==Feeling::Explain){
            if(p.social<.35) variant=2;
            else if(p.social>.7) variant=beat.variant==0?1:0;
        }
        if(mood==Feeling::Agree && p.social<.35) variant=0;
        out.hands=signal.hands[variant];
    }
    out.nod=signal.nod*hold;
    out.tilt=signal.tilt*hold;
    out.lean=signal.lean*accent(t,.09,.37,.57,1)*strength;
    if(mood==Feeling::Agree || (!speaking && mood==Feeling::Neutral)){
        out.nod=(speaking?16.:13.)*strength*(accent(t,.18,.33,.36,.56)-.32*accent(t,.04,.16,.17,.29));
    }
    out.shake=signal.shake*strength*(accent(t,.06,.22,.26,.44)-.78*accent(t,.27,.47,.51,.73));
    // Only glance toward a known proposed destination. A reply is not a new order.
    int job=line.proposal?line.proposal:s.workPlan[i];
    if(detailed && speaking && mood==Feeling::Explain && job>=1 && job<=3){
        int tree=job==1?s.nearestWood(i):-1;
        if(tree>=0 || (job>1 && p.known[job-2])){
            auto goal=tree>=0?s.trees[tree].pos:s.resources[job-2];
            double bearing=atan2(goal.x-p.pos.x,p.pos.y-goal.y)*180/PI;
            out.shake+=FMath::Clamp(FMath::FindDeltaAngleDegrees(yaw,bearing),-32.,32.)*hold;
        }
    }
    return out;
}
}
