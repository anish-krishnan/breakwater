#pragma once
#include "Wash.h"

// One unlit, translucent mesh for the fleet. Indices never change, and
// unused vertices collapse to a point, avoiding per-frame proxy rebuilds.
struct FBWWater {
    static constexpr int Capacity=bw::marine::markCapacity;
    UProceduralMeshComponent* Layer=nullptr;
    TArray<FVector> Vertices;
    TArray<FColor> Colors;
    bool Colored=false;

    FBWWater(AActor* Port,UMaterialInterface* Contact,UMaterialInterface*,UMaterialInterface* Dust){
        Colored=Dust && Dust!=Contact;
        if(!Colored && !Contact)return;
        Layer=NewObject<UProceduralMeshComponent>(Port);
        Layer->SetupAttachment(Port->GetRootComponent());
        Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Layer->SetCastShadow(false);
        Layer->SetMaterial(0,Colored?Dust:Contact);
        Layer->RegisterComponent();
        TArray<int32> Indices;
        for(int i=0;i<Capacity;i++){
            const int32 K=i*5;
            Indices.Append({K,K+2,K+1,K,K+3,K+2,K,K+4,K+3,K,K+1,K+4});
        }
        Vertices.SetNumZeroed(Capacity*5);
        Colors.SetNumZeroed(Capacity*5);
        Layer->CreateMeshSection(0,Vertices,Indices,{}, {},Colors,{},false);
    }
    void Tick(const TArray<UProceduralMeshComponent*>& Boats,double Seconds,const FVector& Eye,const FVector& Forward){
        constexpr double Degrees=180./bw::pi;
        for(int i=0;i<Boats.Num();i++){
            const auto B=bw::marine::sail(i,Seconds);
            Boats[i]->SetWorldLocationAndRotation({B.p.x*100.,B.p.y*100.,B.z*100.},
                FRotator(B.pitch*Degrees,B.p.yaw*Degrees,B.roll*Degrees));
        }
        if(!Layer)return;
        int32 N=0;
        auto Mark=[&](const bw::marine::Ripple& R){
            if(N>=Capacity*5)return;
            FColor Tint(uint8(R.tint>>16),uint8(R.tint>>8),uint8(R.tint),uint8(255.*R.alpha));
            for(auto P:{R.center,R.center+R.along,R.center+R.across,R.center-R.along,R.center-R.across}){
                Vertices[N]=FVector(P.x*100.,P.y*100.,bw::marine::waterline*100.+1.9);
                Colors[N++]=Tint;
                Tint.A=0;
            }
        };
        bw::marine::wash(Seconds,{Eye.X*.01,Eye.Y*.01,Eye.Z*.01},{Forward.X,Forward.Y,Forward.Z},Mark,Colored);
        if(Layer->IsVisible()!=(N!=0))Layer->SetVisibility(N!=0);
        if(!N)return;
        for(int32 i=N;i<Vertices.Num();i++)Vertices[i]=Vertices[0];
        Layer->UpdateMeshSection(0,Vertices,{}, {},Colors,{});
    }
};
