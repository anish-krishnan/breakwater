#pragma once
#include "Bodywork.h"
#include "Crush.h"
#include "KismetProceduralMeshLibrary.h"
#include "StaticMeshResources.h"

// Intact vehicles share the stock meshes. Allocate replacement sections only
// after a dent. Always rebuild from the pristine car, never compound the warp.
struct FBWBody {
    UStaticMeshComponent *Shell,*Lens;
    UProceduralMeshComponent *Tail;
    bw::Mesh Diodes;
    double Last[4]={};
    UProceduralMeshComponent* Bent[2]={};
    UProceduralMeshComponent* Scars=nullptr;
    FBWBody(UStaticMeshComponent* S,UStaticMeshComponent* L,UProceduralMeshComponent* T,const bw::Mesh& Lights)
        :Shell(S),Lens(L),Tail(T),Diodes(Lights){}
    int Revision=0;
    void Update(const double* D,const bw::PanelDamage& Map){
        double Peak=0,Delta=0;
        for(int k=0;k<4;k++){
            Peak=FMath::Max(Peak,D[k]);
            Delta=FMath::Max(Delta,FMath::Abs(D[k]-Last[k]));
        }
        if(Revision==Map.revision && (Delta==0 || (Peak>0 && Delta<.008)))return;
        Revision=Map.revision;
        FMemory::Memcpy(Last,D,sizeof(Last));
        if(Scars){Scars->DestroyComponent();Scars=nullptr;}
        Tail->SetVisibility(!Peak);
        for(int k=0;k<2;k++){
            auto* Source=k?Lens:Shell;
            UStaticMesh* Mesh=Source->GetStaticMesh();
            auto*& Part=Bent[k];
            if(!Peak){
                Source->SetVisibility(true);
                if(Part){Part->DestroyComponent();Part=nullptr;}
                continue;
            }
            if(!Mesh->bAllowCPUAccess || !Mesh->GetRenderData() || !Mesh->GetRenderData()->LODResources.Num())continue;
            const auto& LOD=Mesh->GetRenderData()->LODResources[0];
            if(!LOD.GetNumVertices() || !LOD.IndexBuffer.GetArrayView().Num())continue;
            if(!Part){
                Part=NewObject<UProceduralMeshComponent>(Source->GetOwner());
                Part->SetupAttachment(Source->GetAttachParent());
                Part->SetRelativeTransform(Source->GetRelativeTransform());
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetCanEverAffectNavigation(false);
                Part->RegisterComponent();
            }
            const FVector Lift=Source->GetRelativeLocation();
            auto Bend=[&](FVector P){
                P=(P+Lift)*.01;
                return WorldPoint(bw::crush({P.X,P.Y,P.Z},D,&Map))-Lift;
            };
            for(int s=0;s<LOD.Sections.Num();s++){
                TArray<FVector> P,N;
                TArray<FVector2D> UV;
                TArray<int32> Faces;
                TArray<FProcMeshTangent> T;
                UKismetProceduralMeshLibrary::GetSectionFromStaticMesh(Mesh,0,s,P,Faces,N,UV,T);
                for(int i=0;i<P.Num();i++){
                    const auto Rest=P[i],BentPoint=Bend(Rest);
                    if(!Rest.Equals(BentPoint,.001)){
                        const auto B=FVector::CrossProduct(N[i],T[i].TangentX);
                        const auto U=(Bend(Rest+T[i].TangentX*.2)-BentPoint).GetSafeNormal();
                        const auto V=Bend(Rest+B*.2)-BentPoint;
                        T[i].TangentX=U;
                        N[i]=FVector::CrossProduct(U,V).GetSafeNormal();
                    }
                    P[i]=BentPoint;
                }
                Part->CreateMeshSection(s,P,Faces,N,UV,{},T,false);
                Part->SetMaterial(s,Source->GetMaterial(LOD.Sections[s].MaterialIndex));
            }
            Source->SetVisibility(false);
        }
        if(Peak){
            auto Marks=bw::wreckage(D,&Map);
            Marks.data.insert(Marks.data.end(),Diodes.data.begin(),Diodes.data.end());
            if(Bent[0])for(auto& V:Marks.data)V.pos=bw::crush(V.pos,D,&Map);
            Scars=Upload(Shell->GetOwner(),Marks,Tail->GetMaterial(0));
            Scars->AttachToComponent(Tail->GetAttachParent(),FAttachmentTransformRules::KeepRelativeTransform);
            Scars->SetCastShadow(false);
            UE_LOG(LogTemp,Display,TEXT("Breakwater impact %.2f shell %d glazing %d"),Peak,Bent[0]!=nullptr,Bent[1]!=nullptr);
        }
    }
};
