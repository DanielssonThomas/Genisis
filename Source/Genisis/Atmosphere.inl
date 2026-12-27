// Lighting is derived from the same 720-second day as the HUD.
void AGrove::Daylight(const Storm& world){
    auto [arc,height,day]=Clearing::daylight(world.time);
    FireBoost=1.+6.*(1-day);
    if(Rim && Bounce){
        Rim->SetIntensity(float(.57+.49*day));
        Bounce->SetIntensity(float(.16+1.07*day));
    }
    // Ease cloud cover through the weather boundaries even at 25x.
    double front=FMath::SmoothStep(-55.,26.,double(world.time-world.start))*
        (1.-FMath::SmoothStep(-24.,52.,double(world.time-world.end)));
    double shower=world.weather==Clearing::Shower?front*world.intensity:0.;
    Season.G=day;
    Season.B=shower;
    double frost=world.weather==Clearing::Frost?front:0.;
    double weather=1-.74*shower-(world.weather==Clearing::Gale?.31*front:0.);
    const bool m1=FParse::Param(FCommandLine::Get(),TEXT("LakeM1Light"));
    FLinearColor amber(1,.57f,.31f),noon(1,.899f,.758f),night(.26f,.50f,1);
    if(m1) noon=FLinearColor(1,.89f,.72f);
    FLinearColor tint=FMath::Lerp(amber,noon,float(height));
    tint=FMath::Lerp(tint,FLinearColor(.69f,.82f,1),float(shower+frost));
    // Follow the moon back across the valley without a yaw jump at midnight.
    double phase=world.time%720/720.;
    double heading=phase<.215?-18+112*(.215-phase)/.43:
        phase>.785?94-112*(phase-.785)/.43:-18+112*arc;
    FRotator sun(-16-35*height,heading,0);
    Sun->SetRelativeRotation(sun);
    Sun->SetLightColor(FMath::Lerp(night,tint,float(day)));
    Sun->SetIntensity(float(2.15-.35*day+day*weather*(m1?4.1+2.55*height:3.85+2.16*height)));
    Sky->SetLightColor(FMath::Lerp(FLinearColor(.24f,.46f,1),FLinearColor(.55f,.76f,1),float(day)));
    Sky->SetIntensity(float(1.04-.30*day+day*((m1?1.1:1.58)+.52*(1-weather))));
    // Limit the wash over distant land while retaining the weather tint.
    Mist->SetFogMaxOpacity(float(.23+.31*shower));
    Mist->SetFogDensity(float(.012+.014*(1-day)+shower*.029+frost*.02));
    Mist->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.08f,.13f,.24f),
        FMath::Lerp(FLinearColor(.58f,.66f,.67f),FLinearColor(.31f,.44f,.53f),float(shower)),float(day)));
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
    Glow->SetIntensity(float(4200*FireBoost*(1+flicker)));
    if(Detail<2) return;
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
