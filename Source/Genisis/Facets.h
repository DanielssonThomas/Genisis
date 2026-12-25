#pragma once
#include "MeshDescriptionBuilder.h"
#include "StaticMeshAttributes.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"

// Coordinates are centimetres. Each triangle has independent corners for flat normals.
namespace Meadow {
using V=FVector;
struct Shape {
    FMeshDescription Mesh;
    FMeshDescriptionBuilder Builder;
    FPolygonGroupID Group;
    Shape(){
        FStaticMeshAttributes(Mesh).Register();
        Builder.SetMeshDescription(&Mesh);
        Builder.SetNumUVLayers(1);
        Group=Builder.AppendPolygonGroup(TEXT("Meadow"));
    }
    void Face(V a,V b,V c,int rgb,double light=1,int second=-1,int third=-1){
        V n=((b-a)^(c-a)).GetSafeNormal();
        V tangent=(b-a).GetSafeNormal();
        auto corner=[&](V point,int color){
            FLinearColor tint=FLinearColor::FromSRGBColor(FColor(color>>16,color>>8,color,255))*light;
            auto id=Builder.AppendInstance(Builder.AppendVertex(point));
            Builder.SetInstanceTangentSpace(id,n,tangent,1);
            Builder.SetInstanceColor(id,FVector4f(tint.R,tint.G,tint.B,1));
            Builder.SetInstanceUV(id,FVector2D(point.X,point.Y)*.01);
            return id;
        };
        Builder.AppendTriangle(corner(a,rgb),corner(c,third<0?rgb:third),corner(b,second<0?rgb:second),Group);
    }
    void Quad(V a,V b,V c,V d,int color){
        Face(a,b,c,color);
        Face(a,c,d,color);
    }
    void Beam(V a,V b,double r,int color,int sides=6,double taper=1){
        V u,v;
        (b-a).GetSafeNormal().FindBestAxisVectors(u,v);
        if(((u^v)|(b-a))<0) v=-v;
        auto ring=[&](int i){double t=2*PI*i/sides+.785398;return (u*cos(t)+v*sin(t))*r;};
        for(int i=0;i<sides;i++){
            V s=ring(i),t=ring(i+1);
            Face(a,a+t,a+s,color);
            Face(a+s,a+t,b+s*taper,color);
            if(taper>0){
                Face(b,b+s*taper,b+t*taper,color,1.13);
                Face(a+t,b+t*taper,b+s*taper,color);
            }
        }
    }
    void Crown(V center,V radius,int color,int count=7){
        auto ring=[&](int i,bool high){
            double t=2*PI*(i+(high?.37:0))/count;
            return center+radius*V(cos(t)*(high?.84:1),sin(t)*(high?.84:1),high?.46:-.32);
        };
        for(int i=0;i<count;i++){
            V a=ring(i,false),b=ring(i+1,false),c=ring(i+1,true),d=ring(i,true);
            Face(center-V(0,0,radius.Z),b,a,color,.78);
            Face(a,b,c,color,.94);
            Face(a,c,d,color);
            Face(d,c,center+V(0,0,radius.Z),color,1.12);
        }
    }
    UInstancedStaticMeshComponent* Bake(AActor* actor,int cull=0){
        auto* batch=NewObject<UInstancedStaticMeshComponent>(actor);
        auto* mesh=NewObject<UStaticMesh>(batch);
        auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Meadow.Meadow"));
        mesh->GetStaticMaterials().Add(FStaticMaterial(mat,TEXT("Meadow")));
        // Facets use planar UVs at one unit per metre, even without editor build data.
        mesh->GetStaticMaterials()[0].UVChannelData=FMeshUVChannelInfo(100.f);
        UStaticMesh::FBuildMeshDescriptionsParams params;
        params.bBuildSimpleCollision=false;
        params.bFastBuild=true;
        params.bAllowCpuAccess=false;
        mesh->BuildFromMeshDescriptions({&Mesh},params);
        batch->SetStaticMesh(mesh);
        batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        batch->SetupAttachment(actor->GetRootComponent());
        if(cull>0){
            batch->ComponentTags.Add(TEXT("Scenery"));
            batch->SetCullDistances(0,50000);
        }
        batch->RegisterComponent();
        return batch;
    }
};
inline FTransform At(V pos,double yaw=0,double size=1){
    return FTransform(FRotator(0,yaw,0),pos,V(size));
}
}
