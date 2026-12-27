namespace LakeArt {
struct Accent {
    FName hands;
    double phase=0,weight=0,nod=0,shake=0,tilt=0,lean=0;
};
Accent Respond(const Storm& s,int i,Motion::Performance& m,double now,int rate,double yaw){
    using namespace Motion;
    Accent out;
    const auto& line=s.transcript.back();
    const auto& p=s.people[i];
    const bool speaking=line.actor==i;
    const double delay=speaking?0.:.28+.13*((p.id+s.turn)%5);
    m.line.start(s.session,s.turn,p.id,now,FMath::Clamp(s.hold*.85,1.2,3.8),delay);
    if(line.words.empty() || (!speaking && !(line.audience&(1u<<i)))) return out;
    auto mood=feeling(s,i);
    auto& signal=expression(mood);
    double t=(now-m.line.at)/m.line.length;
    bool shortLine=rate>=5;
    if(t<0 || t>=1) return out;
    bool point=mood==Feeling::Explain && speaking;
    int beat=m.line.variant;
    if(point && m.line.length>2.6){
        beat=t<.44?1:0;
        t=t<.44?t/.44:(t-.44)/.56;
    }
    double weight=sin(PI*t);
    double strength=(speaking?.77+.31*p.social:.46+.12*p.social)*(1-.26*p.tired);
    if(mood==Feeling::Sad) strength*=.62;
    if(shortLine) strength*=.45;
    out.phase=t;
    out.weight=weight*strength;
    if(!shortLine && (speaking || (mood!=Feeling::Neutral && (p.id+s.turn)%3==0)))
        out.hands=signal.hands[beat];
    double nod=mood==Feeling::Agree?sin(PI*3*t):1.;
    out.nod=signal.nod*nod*out.weight;
    out.shake=signal.shake*sin(t*PI*4)*out.weight;
    out.tilt=signal.tilt*out.weight;
    out.lean=signal.lean*out.weight;
    if(!speaking && mood==Feeling::Neutral) out.nod=7*weight*sin(2*PI*t);
    // Resolve only the actor's known resource references.
    int job=speaking && beat==1?s.workPlan[i]:line.proposal;
    if(job && job<=3){
        int tree=job==1?s.nearestWood(i):-1;
        if(tree>=0 || (job>1 && p.known[job-2])){
            auto goal=tree>=0?s.trees[tree].pos:s.resources[job-2];
            double bearing=atan2(goal.x-p.pos.x,p.pos.y-goal.y)*180/PI;
            out.shake+=FMath::Clamp(FMath::FindDeltaAngleDegrees(yaw,bearing),-36.,36.)*weight;
        }
    }
    return out;
}
}
