// Original boar and bear shapes are rigid. Keep their rest offsets and share
// one leg mesh per species, reserving four consecutive instances per animal.
namespace LakeArt {
struct Gait {
    double size,walk,run,reach,roll,drop;
};
struct Tracks {
    TArray<FTransform> body,head,feet;
};
inline void Quadruped(const Storm::Beast& beast,int id,double now,double dt,int rate,
                     double distance,double yaw,V position,Motion::Performance& motion,
                     double& feed,double& rest,Tracks& parts){
    const bool bear=beast.kind==Storm::Bear;
    const Gait gait=bear?Gait{1.65,131,222,21,3.8,13}:Gait{1,72,151,17,2.4,11};
    const bool rush=beast.activity=="Charging" || beast.activity=="Fleeing";
    const bool defend=beast.opponent>=0;
    const bool drink=beast.activity=="Drinking";
    const bool eat=drink || beast.activity=="Grazing" || beast.activity=="Eating berries";
    const bool sniff=beast.activity=="Foraging" || beast.activity=="Seeking water";
    double w=1-exp(-8*dt);
    feed+=((eat?1.:sniff?.52:0.)-feed)*w;
    rest+=((beast.activity=="Resting"?1.:0.)-rest)*w;
    motion.gait.advance(distance,rush?gait.run:gait.walk,dt,rate);
    motion.speed+=((distance>.001?1.:0.)-motion.speed)*w;
    double phase=motion.gait.cycles;
    double a=phase*2*PI;
    double breath=sin(now*2.35+id);
    double rock=motion.speed*sin(a);
    double lift=motion.speed*(rush?4:1.6)*sin(a*2);
    auto root=At(position,yaw,gait.size);
    FTransform body(FRotator(-6*feed+rock*(rush?3:.8),0,gait.roll*rock),
                    V(0,0,lift+.55*breath-rest*gait.drop-7*feed));
    parts.body.Add(body*root);
    double nose=feed*(drink?2:bear?4:8)*sin(now*(bear?4:7));
    FRotator turn(-54*feed+nose-13*rest+(defend?-16:2*breath)-8*rush,feed*9*sin(4*now)+4*breath,0);
    V neck(19,0,49);
    parts.head.Add(FTransform(turn,neck-turn.RotateVector(neck))*body*root);
    for(int leg=0;leg<4;leg++){
        bool front=leg%2!=0;
        double side=leg<2?-1:1;
        double delta=rush?(front?.5:0)+(side>0?.11:0):
            (side>0?.5:0)+(front?(bear?.23:sniff?.31:.48):0);
        double t=phase+delta-floor(phase+delta);
        double planted=rush?.34:.57;
        double u=FMath::Max(0.,(t-planted)/(1-planted));
        double swing=u>0?-cos(PI*u):1-2*t/planted;
        double x=front?26:-26;
        V anchor=body.TransformPosition({x,side*13,36});
        V toe(x+motion.speed*gait.reach*swing+(front?1:-1)*rest*12,side*13,
              3+motion.speed*(rush?11:6)*sin(PI*u));
        V shaft=anchor-toe;
        parts.feet.Add(FTransform(FQuat::FindBetweenNormals(V::UpVector,shaft.GetSafeNormal()),
                       toe,V(1,1,shaft.Size()/33))*root);
    }
}
}
