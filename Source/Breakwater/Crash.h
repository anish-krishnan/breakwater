#pragma once
#include "Bodywork.h"
#include "Touring.h"
#include "Crush.h"
#include "KismetProceduralMeshLibrary.h"
#include "StaticMeshResources.h"

// The tinted coupe needs its own body section even at rest. The headlamp
// covers still share the original mesh until the first impact. Rebuild from
// the pristine car, never compound the warp.
struct FBWBody {
    UStaticMeshComponent *Shell,*Lens;
    UProceduralMeshComponent *Tail;
    bw::Mesh Diodes;
    double Last[4]={};
    UProceduralMeshComponent* Bent[2]={};
    UProceduralMeshComponent* Scars=nullptr;
    FBWBody(UStaticMeshComponent* S,UStaticMeshComponent* L,UProceduralMeshComponent* T,const bw::Mesh& Lights)
        :Shell(S),Lens(L),Tail(T),Diodes(Lights){}
    UMaterialInstanceDynamic *Glazing=nullptr,*Coat=nullptr;
    bool Glazed=false;
    int GlassTriangles=0;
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
            if(!Peak && (k || !Glazing)){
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
                auto* Material=Source->GetMaterial(LOD.Sections[s].MaterialIndex);
                TArray<int32> Panes;
                TArray<FVector2D> Surface;
                if(!k && Glazing && !Peak)
                    UE_LOG(LogTemp,Display,TEXT("Breakwater coupe section %d triangles %d coat %d"),s,Faces.Num()/3,Material==Coat);
                if(!k && Glazing && Material==Coat){
                    // UV0 comes from FBX. Check both importer conventions,
                    // then split only a complete set of matching islands.
                    for(bool Flip:{true,false}){
                        TArray<int32> Opaque;
                        Opaque.Reserve(Faces.Num());
                        bw::touring::Coverage Area;
                        Panes.Reset();
                        Surface.Reset();
                        for(int i=0;i<Faces.Num();i+=3){
                            const int A=Faces[i],B=Faces[i+1],C=Faces[i+2];
                            const FVector Pos=(P[A]+P[B]+P[C])/3.;
                            const FVector2D At=(UV[A]+UV[B]+UV[C])/3.;
                            const auto Window=bw::touring::pane(At.X,Flip?1.-At.Y:At.Y,Pos.X,Pos.Y,Pos.Z);
                            if(Window==bw::touring::Metal){
                                Opaque.Append(Faces.GetData()+i,3);
                                continue;
                            }
                            Area.add(Window,Pos.Y,.5*FVector::CrossProduct(P[B]-P[A],P[C]-P[A]).Size());
                            for(int J:{A,B,C}){
                                Panes.Add(J);
                                Surface.Emplace(double(Window),P[J].Z*.01);
                            }
                        }
                        if(!Peak)UE_LOG(LogTemp,Display,TEXT("Breakwater coupe UV flip %d panes %d area cm2 front %.0f left %.0f right %.0f rear %.0f"),
                            Flip,Panes.Num()/3,Area.front,Area.left,Area.right,Area.rear);
                        if(Area.complete()){
                            // Retain rubber seal triangles even if a corner
                            // shares its vertex with a window.
                            Faces=MoveTemp(Opaque);
                            GlassTriangles=Panes.Num()/3;
                            break;
                        }
                        Panes.Reset();
                    }
                    Glazed=!Panes.IsEmpty();
                }
                if(Peak)for(int i=0;i<P.Num();i++){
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
                if(!Panes.IsEmpty()){
                    TArray<FVector> Points,Normals;
                    TArray<int32> Indices;
                    for(int I:Panes){
                        Indices.Add(Points.Num());
                        Points.Add(P[I]);
                        Normals.Add(N[I]);
                    }
                    const int Extra=LOD.Sections.Num();
                    Part->CreateMeshSection(Extra,Points,Indices,Normals,Surface,{},{},false);
                    Part->SetMaterial(Extra,Glazing);
                }
                Part->CreateMeshSection(s,P,Faces,N,UV,{},T,false);
                Part->SetMaterial(s,Material);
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
