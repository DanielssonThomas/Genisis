// Keep independent face normals, winding and corner colours. Compute each
// ground sample only once and discard both rows and mesh data before planting.
void AGrove::SurfaceMesh(const Storm& S,Point focus){
    TRACE_CPUPROFILER_EVENT_SCOPE(CampSurface);
    const bool uniform=Shoreline && FParse::Param(FCommandLine::Get(),TEXT("LakeUniform"));
    const bool coarse=Shoreline && FParse::Param(FCommandLine::Get(),TEXT("LakeSampling"));
    Shape land;
    auto vertex=[this](int x,int y){
        if(Map.continental() && (FMath::Abs(x)>3600 || FMath::Abs(y)>3600))
            return Ground({x*.01,y*.01});
        double east=x*.01+(Natural?.075:.24)*sin(x*5.31+y*2.7);
        double south=y*.01+(Natural?.063:.21)*cos(y*3.13-x*1.1);
        return Ground({east,south});
    };
    // Shared border samples keep the outer coarse mesh connected to camp.
    auto next=[this](int v){return v>=-3600 && v<3600?v+(Natural && v>=-2550 && v<1350?30:75):FMath::Min(v+400,v<0?-3600:50000);};
    auto pigment=[&](V point){
        double east=point.Y*.01,south=-point.X*.01;
        double shore=Map.lakeBank({east,south});
        if(Natural){
            if(uniform) return 0x647937;
            if(coarse){
                double patches=.47+.21*sin(.83*east+.43*south)+.19*cos(.71*south-.31*east)+.13*sin(east*2.7+south*1.61);
                return Woodland::Blend(0x356633,0x829e3c,patches);
            }
            if(S.continental()){
                auto field=S.terrain();
                double shoreDistance=field.inland(east,south);
                if(shoreDistance<=0) return 0x426b78;
                if(shoreDistance<24) return Woodland::Blend(0xe4c88a,0x829e68,shoreDistance/24.);
                if(field.tropical(east,south)>.1)
                    return Woodland::Blend(0x638d45,0x12663c,field.tropical(east,south));
                if(field.polar(east,south)>.1)
                    return Woodland::Blend(0x758377,0xe3edef,field.polar(east,south));
                if(field.torrid(east,south)>.1)
                    return Woodland::Blend(0x829460,0xd4a35a,field.torrid(east,south));
            }
            double clearingDistance=Point{east,south}.distance(focus);
            // The local cover weight is zero beyond 32 m for every terrain version.
            int local=clearingDistance<32?LakeArt::Cover({east,south},S).color(shore):0;
            if(clearingDistance<12) return local;
            // The outer mesh is sampled every four metres. Keep the low frequency
            // regional gradient, attenuating high frequency colour before resampling.
            if(S.terrainVersion){
                auto landform=S.terrain().sample(east,south);
                int green=Woodland::Blend(0x728944,0x20452f,landform.canopy);
                int scree=Woodland::Blend(0x665946,0xada487,FMath::Clamp(point.Z/1750.,0.,1.));
                int bank=Woodland::Blend(green,0x1e5144,landform.wet*.91);
                int valley=Woodland::Blend(bank,scree,landform.stone*.89);
                return Woodland::Blend(local,valley,FMath::SmoothStep(12.,32.,clearingDistance));
            }
            double vegetation=.49+.14*sin(east*.043+south*.016+.8*sin(south*.13))+.16*cos(south*.056-east*.018+sin(east*.04));
            int green=Woodland::Blend(0x415e29,0x849843,vegetation);
            double geology=sin(east*.018+S.phase())+.64*cos(south*.023+S.phase());
            // Preserve the watershed boundary, grading bare rock by wind exposure and
            // the height of individual spurs, rather than painting flat biome cells.
            double spur=.25*cos(east*.031+south*.072)+.14*sin(east*.149-south*.029)+.1*sin(south*.23+east*.142);
            double high=FMath::SmoothStep(.46,1.46,geology+.58*spur);
            double wet=FMath::Max(.63*(1-FMath::SmoothStep(-1.21,.06,geology+spur)),1-FMath::SmoothStep(3.,22.,fabs(south-S.channel(east))));
            int rock=Woodland::Blend(0x675744,0xb5a889,FMath::Clamp(.2+point.Z/2400.+spur,0.,1.));
            int valley=Woodland::Blend(Woodland::Blend(green,rock,high*.84),0x23584b,wet*.84);
            return Woodland::Blend(local,valley,FMath::SmoothStep(12.,24.,clearingDistance));
        }
        if(Detail>=2){
            double patches=.47+.21*sin(.83*east+.43*south)+.19*cos(.71*south-.31*east)+.13*sin(east*2.7+south*1.61);
            int green=Woodland::Blend(0x356633,0x829e3c,patches);
            if(point.Size2D()>3500){
                auto region=S.region({east,south});
                if(region==Ridge) green=Woodland::Blend(green,0x8c7963,.56);
                if(region==Marsh) green=Woodland::Blend(green,0x28645a,.47);
            } else {
                double trail=fabs(south-1.6*sin(.32*east)-.08*east);
                double wear=(1-FMath::SmoothStep(.35,1.9,trail))*(1-FMath::SmoothStep(13.,17.,fabs(east)));
                for(const auto& resident:S.people){
                    double dist=resident.site.distance({east,south});
                    wear=FMath::Max(wear,1-FMath::SmoothStep(1.7,3.8,dist));
                    // Narrow approaches connect each home to the shared path.
                    if(fabs(east-resident.site.x)<1.9 && south*resident.site.y>=0 && fabs(south)<fabs(resident.site.y)){
                        double approach=fabs(east-resident.site.x-.47*sin(south*.95));
                        wear=FMath::Max(wear,.68*(1-FMath::SmoothStep(.2,1.26,approach)));
                    }
                }
                green=Woodland::Blend(green,Woodland::Blend(0x88522e,0xc3894e,patches),wear);
            }
            int sand=Woodland::Blend(0x987848,0xd7ae70,patches);
            return Woodland::Blend(sand,green,FMath::SmoothStep(.14,2.25,shore+.42*patches));
        }
        if(point.Size2D()>3500){
            switch(S.region({east,south})){
                case Ridge: return point.Z>900?0xa9a59b:0x9ca86b;
                case Marsh: return 0x71a47c;
                default: return 0x86b45c;
            }
        }
        if(shore<1.3) return 0xe1c48e;
        if(shore<2) return 0xb5bf70;
        double trail=FMath::Abs(south-1.6*sin(.32*east)-.08*east);
        if(fabs(east)<15 && trail<1.1) return 0xd3be7b;
        for(auto& settler:S.people) if(settler.site.distance({east,south})<2.8) return 0xb9ab64;
        return 0x8bc955;
    };

    TArray<int> axis;
    // A coarse overview outside camp, with extra samples on the two banks.
    // Neighbouring columns reuse exactly the same vertices on their seam.
    const int extent=S.mapRadius()*100;
    for(int value=-extent;value<extent;){
        axis.Add(value);
        if(S.continental() && (value< -12800 || value>=12800))
            value=FMath::Min(value+1200,value<0?-12800:extent);
        else value=next(value);
    }
    axis.Add(extent);
    const int cells=axis.Num()-1;
    const int triangles=2*cells*(cells+(S.continental()?14:0));
    land.Mesh.ReserveNewVertices(triangles*3);
    land.Mesh.ReserveNewVertexInstances(triangles*3);
    land.Mesh.ReserveNewEdges(triangles*3);
    land.Mesh.ReserveNewTriangles(triangles);
    land.Mesh.ReserveNewPolygons(triangles);
    land.Builder.SuspendMeshDescriptionIndexing();
    struct Sample { V position; int color; };
    TArray<Sample> left,right;
    auto row=[&](int x,TArray<Sample>& out){
        out.Reset(axis.Num());
        TArray<int> coordinates;
        if(S.continental() && x>=Terrain::source*100 && x<=Terrain::mouth*100){
            coordinates=axis;
            auto addBanks=[&](double south){
                for(int offset:{-900,-450,-180,0,180,450,900})
                    coordinates.Add(FMath::RoundToInt(south*100)+offset);
            };
            addBanks(S.channel(x*.01));
            if(x<Terrain::confluence*100) addBanks(S.terrain().tributary(x*.01));
            coordinates.Sort();
            int unique=0;
            for(int coord:coordinates) if(!unique || coordinates[unique-1]!=coord) coordinates[unique++]=coord;
            coordinates.SetNum(unique);
        }
        for(int y:coordinates.IsEmpty()?axis:coordinates){
            const auto point=vertex(x,y);
            out.Add({point,pigment(point)});
        }
    };
    row(axis[0],left);
    for(int i=1;i<=cells;++i){
        row(axis[i],right);
        if(S.continental()){
            int l=0,r=0;
            while(l+1<left.Num() || r+1<right.Num()){
                const auto& a=left[l];
                const auto& b=right[r];
                bool advanceRight=l+1==left.Num() || (r+1<right.Num() &&
                    right[r+1].position.X>=left[l+1].position.X);
                const auto& c=advanceRight?right[++r]:left[++l];
                land.Face(a.position,b.position,c.position,a.color,1,b.color,c.color);
            }
            Swap(left,right);
            continue;
        }
        for(int j=0;j<cells;++j){
            const auto& a=left[j];
            const auto& b=right[j];
            const auto& c=right[j+1];
            const auto& d=left[j+1];
            land.Face(a.position,b.position,c.position,a.color,1,b.color,c.color);
            land.Face(a.position,c.position,d.position,a.color,1,c.color,d.color);
        }
        Swap(left,right);
    }
    land.Builder.ResumeMeshDescriptionIndexing();
    auto* floor=land.Bake(this,0,Natural?TEXT("/Game/Art/Lakeside/M_Field.M_Field"):Surface());
    floor->AddInstance(FTransform::Identity);
    if(Natural) MeadowFloor=floor->CreateDynamicMaterialInstance(0);
}
