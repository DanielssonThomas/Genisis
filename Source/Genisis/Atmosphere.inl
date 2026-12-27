// Lighting is derived from the same 720-second day as the HUD.
void AGrove::Daylight(const Storm& world){
    double phase=(world.time%720)/720.;
    double arc=FMath::Clamp((phase-.215)/.57,0.,1.);
    double height=FMath::Max(0.,sin(PI*arc));
    double day=FMath::SmoothStep(.0,.21,height);
    double weather=world.rain()?1-.74*world.intensity:world.windy()?.69:1.;
    if(world.time>=world.start-120 && world.time<world.start) weather*=.72;
    const bool m1=FParse::Param(FCommandLine::Get(),TEXT("LakeM1Light"));
    FLinearColor amber(1,.57f,.31f),noon(1,.899f,.758f),night(.39f,.55f,1);
    if(m1) noon=FLinearColor(1,.89f,.72f);
    FLinearColor tint=FMath::Lerp(amber,noon,float(height));
    if(world.rain() || world.freeze()) tint=FLinearColor(.69f,.82f,1);
    FRotator sun(-16-35*height,-18+112*arc,0);
    Sun->SetRelativeRotation(sun);
    Sun->SetLightColor(FMath::Lerp(night,tint,float(day)));
    Sun->SetIntensity(float(1.8+day*weather*(m1?4.1+2.55*height:3.85+2.16*height)));
    Sky->SetIntensity(float(.74+day*((m1?1.1:1.58)+.52*(1-weather))));
    // Limit the wash over distant land while retaining the weather tint.
    Mist->SetFogMaxOpacity(world.rain()?.54f:.23f);
    Mist->SetFogDensity(float(.012+.014*(1-day)+(world.rain()?.029:world.freeze()?.02:0)));
    Mist->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.08f,.13f,.24f),
        world.rain()?FLinearColor(.31f,.44f,.53f):FLinearColor(.58f,.66f,.67f),float(day)));
    if(Water){
        V ray=-sun.Vector();
        Water->SetVectorParameterValue(TEXT("SunVector"),FLinearColor(ray.X,ray.Y,ray.Z,1));
        Water->SetScalarParameterValue(TEXT("Sunlight"),float(day*weather*weather));
    }
}

void AGrove::Firelight(double time){
    auto* fire=Batches.FindRef(TEXT("Fire"));
    if(!fire) return;
    V base=Ground({});
    double flicker=.09*sin(time*13)+.05*sin(time*21.3);
    FTransform pose=At(base,time*26);
    pose.SetScale3D(V(1-flicker*.5,1+flicker*.3,1+flicker));
    fire->UpdateInstanceTransform(0,pose,false,true);
    if(!Glow) return;
    Glow->SetIntensity(float(4200*(1+flicker)));
    auto plume=[&](FName id,bool smoke){
        auto* batch=Batches[id];
        int count=batch->GetInstanceCount();
        for(int j=0;j<count;j++){
            double t=fmod(time*(smoke?.32:.73)+double(j)/count,1.);
            double a=2.4*j+time*1.1;
            V p=base+Woodland::Radial(a,(smoke?11:24)*sin(PI*t),41+t*(smoke?213:139));
            p.X+=t*t*(smoke?72:31);
            batch->UpdateInstanceTransform(j,At(p,a*57.,(smoke?.65+t:.92)*sin(PI*t)),false,j+1==count);
        }
    };
    plume(TEXT("Sparks"),false);
    plume(TEXT("Smoke"),true);
}
