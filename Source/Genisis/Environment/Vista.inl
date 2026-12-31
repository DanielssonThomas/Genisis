// A sampled relief texture for the distant observer only. Keep the existing
// exploration and outline pass above it. No inventory or visibility data here.
void AGrove::PrepareVista(const Storm& world){
    TRACE_CPUPROFILER_EVENT_SCOPE(CampRelief);
    auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Environment/Vista.Vista"));
    if(!ensure(material)) return;
    Vista=UMaterialInstanceDynamic::Create(material,this);
    const int width=world.continental()?512:224;
    Vista->SetScalarParameterValue(TEXT("WorldMetres"),2.f*world.mapRadius());
    auto* field=UTexture2D::CreateTransient(width,width,PF_B8G8R8A8);
    field->SRGB=true;
    field->AddressX=field->AddressY=TA_Clamp;
    field->Filter=TF_Bilinear;
    auto& data=field->GetPlatformData()->Mips[0].BulkData;
    auto* pixels=static_cast<FColor*>(data.Lock(LOCK_READ_WRITE));
    const auto terrain=world.terrain();
    for(int col=0;col<width;col++){
        double x=(col+.5)*2.*world.mapRadius()/width-world.mapRadius();
        double channel=world.channel(x);
        for(int row=0;row<width;row++){
            double y=(row+.5)*2.*world.mapRadius()/width-world.mapRadius();
            const auto v=world.terrainVersion?terrain.sample(x,y):Terrain::Sample{world.relief(x,y),0,0,0};
            double flow=1.-FMath::SmoothStep(3.,7.,world.continental()?terrain.riverDistance(x,y):fabs(y-channel));
            if(terrain.ocean(x,y)) flow=1;
            auto c=FLinearColor((v.elevation+500.)/2800.,v.stone,v.canopy,FMath::Max(.63*v.wet,flow));
            pixels[row*width+col]=c.ToFColorSRGB();
        }
    }
    data.Unlock();
    field->UpdateResource();
    Vista->SetTextureParameterValue(TEXT("Relief"),field);
}

void AGrove::Compose(FPostProcessSettings& post,double zoom){
    const bool wide=Vista && zoom<1.6;
    if(wide){
        Season.R=1.-FMath::SmoothStep(.38,1.6,zoom);
        Vista->SetVectorParameterValue(TEXT("Season"),Season);
    }
    if(WidePass==int(wide)) return;
    WidePass=int(wide);
    post.WeightedBlendables.Array.Reset();
    if(wide) post.AddBlendable(Vista,1.f);
    if(Overlay) post.AddBlendable(Overlay,1.f);
}
