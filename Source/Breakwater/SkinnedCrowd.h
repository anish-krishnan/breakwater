#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Reactions.h"
#include "BindPose.h"
#include "Complexion.h"
#include "FacialDetail.h"
#include "Portrait.h"
#include "LightProbes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlayerGait.h"

namespace bw::presence {
// Choose a listener within normal conversational distance, favouring people
// facing us. The caller can discard the shop and marina markers after setup.
inline double listener(Pose here){
    double best=4.,bearing=0.;
    for(const auto& customer:patrons()){
        const auto& p=customer.pose;
        const double dx=p.x-here.x,dy=p.y-here.y,d=std::hypot(dx,dy);
        if(d<.32 || d>3.2)continue;
        const double direction=std::atan2(dy,dx);
        const double angle=std::remainder(direction-here.yaw,2.*pi);
        if(std::abs(angle)>1.24)continue;
        const double score=d+.58*std::abs(angle)+.5*(1.+std::cos(direction-p.yaw));
        if(score<best){
            bearing=limit(angle*life::degrees,-21.,21.);
            best=score;
        }
    }
    return bearing;
}

// Offset each person's brief looks. The envelopes rest at zero across the
// wrap so a slow update cannot pop the neck.
inline double glance(double clock,double duration,double hold){
    const double t=std::abs(std::remainder(clock,duration));
    return 1.-life::smooth((t-hold)/1.15);
}
struct Posture {
    V hips,chest;
    life::Basis torso,head;
};
inline Posture standing(double time,int style,double facing){
    const double phase=style*2.399963;
    const double inhale=std::sin(time*(1.38+.069*(style%7))+phase);
    const double sway=std::sin(time*(.34+.025*(style%6))+phase*1.7);
    const double support=sway*(1.5-.5*sway*sway);
    const double sign=style%2?1.:-1.;
    auto focus=[&](double t){
        const double away=glance(t+phase,9.2+.45*(style%5),.68);
        const double back=glance(t-.73*phase,15.8+.53*(style%4),.45);
        return facing*(.86-.49*away)+sign*(14.*away-8.*back);
    };
    const double look=focus(time),follow=.25*focus(time-.27);
    const double nod=glance(time+phase*.77,7.37+.38*(style%3),.03);
    const double tilt=1.35*std::sin(time*.83+phase)-4.1*nod;
    const double lean=-.86+.52*inhale-.43*nod;
    const V hips(.004*std::sin(.67*time+phase),.024*support,-.003*support*support);
    const V chest(.0023*inhale,0,.0037*inhale);
    const auto torso=life::yaw(follow/life::degrees)*life::pitch(lean/life::degrees)*
                     life::roll(-1.53*support/life::degrees);
    const auto head=life::yaw((look-follow)/life::degrees)*life::pitch((tilt-.67*lean)/life::degrees)*
                    life::roll((.68*support+.9*std::sin(.72*time+phase))/life::degrees);
    return {hips,chest,torso,head};
}
}

// Six immutable bind meshes shared between walkers. Only positions and normals
// are streamed per pose. Components live on the port actor and own no collision.
struct FBWPerson {
private:
    struct FVertex {
        FVector3f Position,Normal;
        FVector2f UV;
        uint8 Bones[4];
        float Weights[4];
    };
    static_assert(sizeof(FVertex)==52 && PLATFORM_LITTLE_ENDIAN);
    struct FBindMesh {
        TArray<FVertex> Vertices;
        TArray<int32> Indices;
        struct FFrame { FVector3f U; bool Flip; };
        TArray<FFrame> Frames;
        TArray<FVector2D> Surface,Features,Fibres;
        struct FControl { int32 Index; bw::face::Shape Shape; };
        TArray<FControl> Controls;
        FVector3f EyeCenter{};
        TUniquePtr<bw::face::Eyes> Optics;
        bw::face::FacialDetail Detail;
        int32 Roots=0;

        void FitFace(int32 MeshIndex){
            Roots=Vertices.Num();
            std::vector<bw::V> Points;
            Points.reserve(Vertices.Num()+(MeshIndex==3?5000:1800));
            for(const auto& V:Vertices)Points.emplace_back(V.Position.X,V.Position.Y,V.Position.Z);
            std::vector<int> Faces(Indices.GetData(),Indices.GetData()+Indices.Num());
            bw::face::tessellate(Points,Faces,[MeshIndex](bw::V P){
                return bw::face::portraitSpacing(P,MeshIndex);
            },[&](int A,int B,bw::V P){
                // The entire region is bound rigidly to the upper spine.
                const auto& L=Vertices[A];
                const auto& R=Vertices[B];
                FVertex Mid=L;
                if(MeshIndex==3){
                    P=bw::face::rounded(Points[A],Points[B],
                        {L.Normal.X,L.Normal.Y,L.Normal.Z},{R.Normal.X,R.Normal.Y,R.Normal.Z});
                }
                Mid.Position=FVector3f(P.x,P.y,P.z);
                Mid.Normal=(L.Normal+R.Normal).GetSafeNormal();
                Mid.UV=(L.UV+R.UV)*.5f;
                Vertices.Add(Mid);
                return P;
            });
            if(MeshIndex==3){
                for(int32 i=0;i<Vertices.Num();++i){
                    auto& V=Vertices[i];
                    bw::V N(V.Normal.X,V.Normal.Y,V.Normal.Z);
                    bw::face::sculpt(Points[i],N);
                    V.Position=FVector3f(Points[i].x,Points[i].y,Points[i].z);
                    V.Normal=FVector3f(N.x,N.y,N.z);
                }
            }
            Optics=MakeUnique<bw::face::Eyes>();
            if(!Optics->fit(MeshIndex,Points,Faces) || !Detail.fit(MeshIndex,Points,Faces))Optics.Reset();
            Indices.Reset();
            Indices.Append(Faces.data(),int32(Faces.size()));
            for(int32 i=0;i<Vertices.Num();i++){
                const auto Shape=bw::face::bind(Points[i],MeshIndex);
                // Store the optical masks in rest coordinates, so a blink
                // narrows the corneal highlight with the visible iris.
                const auto P=Points[i];
                const auto& Landmarks=bw::face::cast[MeshIndex];
                const double Dy=1000.*P.y-(P.y<0?Landmarks.left:Landmarks.right);
                const double Dz=1000.*P.z-(P.y<0?Landmarks.zLeft:Landmarks.zRight);
                const double Eye=Shape.iris*(1.-bw::life::smooth(
                    (Dy*Dy/196.+Dz*Dz/33.-.23)/.95));
                const auto Finish=bw::face::finish(P,MeshIndex);
                Features.Emplace(Eye,Finish.hair);
                Fibres.Emplace(Finish.u,Finish.v);
                if(Shape.iris || Shape.lid || Shape.brow || Shape.lip || Shape.cheek || Shape.jaw)
                    Controls.Add(FControl{i,Shape});
            }
            const auto& F=bw::face::cast[MeshIndex];
            EyeCenter=FVector3f(.105f,float(.0005*(F.left+F.right)),float(.0005*(F.zLeft+F.zRight)));
        }

        // Approximate short-range occlusion at the sockets, collar and seams
        // with oriented triangle disks. Restrict the gather to 5 cm so the
        // shading stays local through a stride. Run once per shared bind mesh.
        void BuildSurface(int32 MeshIndex){
            FBox3f Bounds(ForceInit);
            for(const auto& V:Vertices)Bounds+=V.Position;
            const float Radius=FMath::Max(.05f,Bounds.GetSize().GetMax()/64.f);
            const float InvRadius=1.f/Radius;
            const auto Size=Bounds.GetSize()*InvRadius;
            const int32 Row=int32(Size.X)+3,Layer=Row*(int32(Size.Y)+3);
            auto Cell=[&](FVector3f P){
                const auto Q=(P-Bounds.Min)*InvRadius;
                return (int32(Q.Z)+1)*Layer+(int32(Q.Y)+1)*Row+int32(Q.X)+1;
            };
            TArray<int32> Grid;
            Grid.Init(-1,Layer*(int32(Size.Z)+3));
            struct FDisk { FVector3f Point,Normal; float AreaOverPi; int32 Next; };
            TArray<FDisk> Disks;
            Disks.Reserve(Indices.Num()/3);
            for(int32 i=0;i<Indices.Num();i+=3){
                const auto& A=Vertices[Indices[i]];
                const auto& B=Vertices[Indices[i+1]];
                const auto& C=Vertices[Indices[i+2]];
                const auto P=(A.Position+B.Position+C.Position)/3.f;
                const auto N=(A.Normal+B.Normal+C.Normal).GetSafeNormal();
                const float Area=((B.Position-A.Position)^(C.Position-A.Position)).Size()*.15915494f;
                int32& First=Grid[Cell(P)];
                First=Disks.Add(FDisk{P,N,Area,First});
            }
            Surface.Reserve(Vertices.Num());
            for(auto& V:Vertices){
                const auto P=V.Position;
                const int32 Center=Cell(P);
                float Cover=0.f;
                for(int z=-1;z<=1;++z)for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
                    for(int i=Grid[Center+z*Layer+y*Row+x];i>=0;i=Disks[i].Next){
                        const auto& D=Disks[i];
                        const auto Ray=D.Point-P;
                        const float Sq=Ray.SizeSquared();
                        if(Sq>=Radius*Radius || Sq<1.e-9f)continue;
                        const float From=Ray|V.Normal,To=-(Ray|D.Normal);
                        if(From<=0.f || To<=0.f)continue;
                        const float Fade=1.f-Sq*InvRadius*InvRadius;
                        Cover+=Fade*Fade*From*To*D.AreaOverPi/(Sq*(Sq+D.AreaOverPi));
                    }
                }
                Surface.Emplace(1.f/(1.f+1.32f*Cover),FMath::SmoothStep(1.45f,1.545f,P.Z));

                // Shallow cloth gathers follow the original body coordinates
                // across UV seams. Fade before the collar and bare forearms.
                const float Side=FMath::Abs(P.Y);
                const float Sleeve=(MeshIndex==0 || MeshIndex>=4)?1.f:
                    1.f-FMath::SmoothStep(.115f,.165f,Side);
                const float Cloth=Sleeve*FMath::SmoothStep(.94f,1.065f,P.Z)
                    *(1.f-FMath::SmoothStep(1.33f,1.435f,P.Z));
                if(Cloth>0.f){
                    const float Fold=FMath::Sin(83.f*P.Z+22.f*Side+4.2f*FMath::Sin(P.Y*15.f+P.Z*6.f));
                    const float Drape=FMath::Sin(P.Y*70.f+P.Z*14.f+P.X*28.f);
                    // Local compression folds radiate out from the belt and elbow.
                    const float Waist=1.f-FMath::SmoothStep(.99f,1.23f,P.Z);
                    const float Elbow=FMath::SmoothStep(.125f,.18f,Side)*
                        (1.f-FMath::SmoothStep(0.f,.15f,FMath::Abs(P.Z-1.115f)));
                    const float Phase=143.f*P.Z+31.f*P.Y+3.2f*Drape+MeshIndex;
                    const float Gather=.72f*Waist+Elbow;
                    const FVector3f Slope(.025f*Fold,.081f*Drape,
                        .12f*Fold+.142f*Gather*FMath::Cos(Phase));
                    V.Position+=V.Normal*(.00125f*Gather*Cloth*FMath::Sin(Phase));
                    V.Normal=(V.Normal+Slope*Cloth).GetSafeNormal();
                }
            }
        }

        // The fitted mesh keeps the original glTF UV islands. Build its local
        // basis once per character, including the handedness of mirrored islands.
        void BuildFrames(){
            TArray<FVector3f> U,V;
            U.SetNumZeroed(Vertices.Num());
            V.SetNumZeroed(Vertices.Num());
            for(int32 i=0;i<Indices.Num();i+=3){
                const auto& A=Vertices[Indices[i]];
                const auto& B=Vertices[Indices[i+1]];
                const auto& C=Vertices[Indices[i+2]];
                const auto P=B.Position-A.Position,Q=C.Position-A.Position;
                const auto S=B.UV-A.UV,T=C.UV-A.UV;
                const float Det=S.X*T.Y-S.Y*T.X;
                if(FMath::Abs(Det)<1.e-11f)continue;
                const float Weight=(P^Q).Size()*(Det<0?-1.f:1.f);
                const auto X=(P*T.Y-Q*S.Y).GetSafeNormal(1.e-22f)*Weight;
                const auto Y=(Q*S.X-P*T.X).GetSafeNormal(1.e-22f)*Weight;
                for(int k=0;k<3;++k){U[Indices[i+k]]+=X;V[Indices[i+k]]+=Y;}
            }
            Frames.Reserve(Vertices.Num());
            for(int32 i=0;i<Vertices.Num();++i){
                const auto N=Vertices[i].Normal.GetSafeNormal();
                FVector3f X=U[i]-N*(N|U[i]);
                if(!X.Normalize(1.e-19f)){
                    FVector3f Y;
                    N.FindBestAxisVectors(X,Y);
                }
                Frames.Add(FFrame{X,((N^X)|V[i])<0.f});
            }
        }

        void AddFlyaways(int32 MeshIndex){
            // Add after the occlusion and tangent passes. The fine ribbons
            // must not cast dark pinholes onto the underlying hair.
            for(int32 i=0;i<Roots;++i){
                FVertex Root=Vertices[i];
                const auto P=Root.Position,N=Root.Normal;
                bw::face::Lock Wisp;
                if(!bw::face::flyaway(Wisp,{P.X,P.Y,P.Z},{N.X,N.Y,N.Z},MeshIndex,i))continue;
                const int32 Start=Vertices.Num();
                const FFrame Frame=Frames[i];
                const FVector2D Mask=Surface[i];
                for(const auto Q:Wisp.points){
                    Root.Position=FVector3f(Q.x,Q.y,Q.z);
                    Vertices.Add(Root);
                    Surface.Add(Mask);
                    Features.Emplace(0.,1.);
                    const auto Finish=bw::face::finish(Q,MeshIndex);
                    Fibres.Emplace(Finish.u,Finish.v);
                    Frames.Add(Frame);
                }
                for(int j=0;j<15;j+=3){
                    Indices.Add(Start+Wisp.triangles[j]);
                    Indices.Add(Start+Wisp.triangles[j+2]);
                    Indices.Add(Start+Wisp.triangles[j+1]);
                }
            }
        }

        bool Load(int32 MeshIndex,bool Detailed){
            const FString Path=FPaths::ProjectContentDir() /
                FString::Printf(TEXT("Crowd/Walker%d.bwc"),MeshIndex);
            TArray<uint8> Bytes;
            if(!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<8) return false;
            uint32 Count[2];
            FMemory::Memcpy(Count,Bytes.GetData(),8);
            const uint32 N=Count[0],M=Count[1];
            if(!N || !M || M%3 || N>100000 || M>600000 ||
               8+N*sizeof(FVertex)+M*sizeof(int32)!=SIZE_T(Bytes.Num())) return false;
            Vertices.SetNumUninitialized(N);
            Indices.SetNumUninitialized(M);
            FMemory::Memcpy(Vertices.GetData(),Bytes.GetData()+8,N*sizeof(FVertex));
            FMemory::Memcpy(Indices.GetData(),Bytes.GetData()+8+N*sizeof(FVertex),M*sizeof(int32));
            for(int32 Id:Indices) if(uint32(Id)>=N) return false;
            for(FVertex& V:Vertices){
                if(V.Position.ContainsNaN() || V.Normal.ContainsNaN() || V.UV.ContainsNaN()) return false;
                float Sum=0;
                for(int k=0;k<4;k++){
                    if(!FMath::IsFinite(V.Weights[k]) || V.Weights[k]<0 || V.Weights[k]>1.001f) return false;
                    if(V.Weights[k]>0 && V.Bones[k]>=12) return false;
                    Sum+=V.Weights[k];
                }
                if(Sum<.0001f) return false;
                for(float& W:V.Weights) W/=Sum;
            }
            if(Detailed)FitFace(MeshIndex);
            BuildSurface(MeshIndex);
            BuildFrames();
            if(Detailed)AddFlyaways(MeshIndex);
            return true;
        }
    };

    struct FBoneMap {
        FVector3f X,Y,Z,Origin;
        FVector3f Rotate(const FVector3f& P) const { return X*P.X+Y*P.Y+Z*P.Z; }
    };
    static FVector3f Vec(bw::V P){ return {P.x,P.y,P.z}; }

    static void Palette(const bw::Gait& G,FBoneMap (&Bones)[12]){
        // Chest precedes shoulders in the hierarchy, despite having index 11.
        constexpr int Order[]={0,11,1,2,3,4,5,6,7,8,9,10};
        for(int k:Order){
            const auto& Local=G.bones[k];
            const auto R=bw::life::yaw(Local.yaw/bw::life::degrees)*
                         bw::life::pitch(Local.pitch/bw::life::degrees)*
                         bw::life::roll(Local.roll/bw::life::degrees);
            auto& Out=Bones[k];
            Out={Vec(R.x),Vec(R.y),Vec(R.z),Vec(Local.offset)};
            const int Parent=bw::parentBone(k);
            if(Parent>=0){
                const auto& A=Bones[Parent];
                Out={A.Rotate(Out.X),A.Rotate(Out.Y),A.Rotate(Out.Z),A.Origin+A.Rotate(Out.Origin)};
            }
        }
        // Fold inverse bind translations into the palette once per bone.
        for(int k=0;k<12;k++) Bones[k].Origin-=Bones[k].Rotate(Vec(bw::bindPoint(k)));
    }

    TSharedPtr<const FBindMesh> Bind;
    TWeakObjectPtr<UProceduralMeshComponent> Component;
    TWeakObjectPtr<UMaterialInstanceDynamic> Skin,Cornea;
    FLinearColor LastLight=FLinearColor::White;

    // Lash, lid, cornea and mouth detail share a single section and follow
    // the same head transform, including camera compensation.
    static void UpdateFacialDetail(UProceduralMeshComponent* Part,const FBindMesh& Source,
                           const bw::face::Motion& Motion,const FQuat4f& Rotation,
                           const FVector3f& Origin,bool Create){
        struct FEyeBuffer {
            TArray<FVector> P,N;
            TArray<FVector2D> UV;
            TArray<FColor> Color;
            TArray<FProcMeshTangent> Tangent;
            FEyeBuffer(){
                constexpr int32 Count=bw::face::FacialDetail::count;
                P.SetNum(Count);N.SetNum(Count);UV.SetNum(Count);
                Color.SetNum(Count);Tangent.SetNum(Count);
            }
        };
        check(IsInGameThread());
        static FEyeBuffer Buffer;
        Source.Detail.pose(*Source.Optics,Motion,[&](int i,const bw::face::Eyes::Sample& V){
            const auto N=Rotation.RotateVector(Vec(V.normal));
            const auto Axis=Rotation.RotateVector(FVector3f(0,1,0));
            Buffer.P[i]=FVector(Rotation.RotateVector(Vec(V.position))+Origin)*100.;
            Buffer.N[i]=FVector(N);
            Buffer.Tangent[i]=FProcMeshTangent(FVector((Axis-N*(N|Axis)).GetSafeNormal()),true);
            Buffer.UV[i]=FVector2D(V.u,V.v);
            Buffer.Color[i]=FLinearColor(V.color.x,V.color.y,V.color.z,float(V.wet)).ToFColor(false);
        });
        if(Create){
            const auto Triangles=bw::face::FacialDetail::indices();
            TArray<int32> Index;
            Index.Append(Triangles.data(),int32(Triangles.size()));
            Part->CreateMeshSection(1,Buffer.P,Index,Buffer.N,Buffer.UV,Buffer.Color,Buffer.Tangent,false);
        }else Part->UpdateMeshSection(1,Buffer.P,Buffer.N,Buffer.UV,Buffer.Color,Buffer.Tangent);
    }
    FVector StrideCm=FVector::ZeroVector;
    bool bDriver=false,bLooseHair=false;
    bw::face::HairMotion Hair;
    double Facing=0.;
    bw::Pose Anchor{};
    bw::Witness Attention;
    double Nod=0.;
    struct FBuffers { TArray<FVector> Positions,Normals; TArray<FProcMeshTangent> Tangents; };
    // CreateMeshSection and UpdateMeshSection synchronously copy inputs. A single
    // staging pair on the game thread avoids two extra arrays on every customer.
    static FBuffers& Scratch(int32 N){
        check(IsInGameThread());
        static FBuffers Buffer;
        Buffer.Positions.SetNumUninitialized(N,EAllowShrinking::No);
        Buffer.Normals.SetNumUninitialized(N,EAllowShrinking::No);
        Buffer.Tangents.SetNum(N,EAllowShrinking::No);
        return Buffer;
    }

public:
    const bw::LightProbes* Probes=nullptr;
    bool Init(AActor* Port,int MeshIndex,UMaterialInterface* Material,int Outfit,bool bPlayer=false){
        if(!Port || !Port->GetRootComponent() || !Material || MeshIndex<0 || MeshIndex>=6 ||
           Component.IsValid()) return false;
        // Share the detailed face and fibre data with the closest third-person view.
        bDriver=bPlayer;
        static TWeakPtr<FBindMesh> Cache[12];
        const bool Detailed=bDriver || (Outfit>=1 && Outfit<=7);
        bLooseHair=Detailed && (MeshIndex==0 || MeshIndex==3);
        const int Slot=MeshIndex+(Detailed?6:0);
        auto Source=Cache[Slot].Pin();
        if(!Source){
            Source=MakeShared<FBindMesh>();
            if(!Source->Load(MeshIndex,Detailed)){
                UE_LOG(LogTemp,Warning,TEXT("Breakwater could not load Walker%d.bwc"),MeshIndex);
                return false;
            }
            Cache[Slot]=Source;
        }
        Bind=Source;
        const int32 N=Source->Vertices.Num();
        auto& [Positions,Normals,Tangents]=Scratch(N);
        TArray<FVector2D> UV;
        UV.Reserve(N);
        TArray<FColor> Colors;
        Colors.Reserve(N);
        // Linear reflectance. Preserve the first cast and assign other
        // residents a stable wardrobe without a material instance per actor.
        constexpr uint32 Dyes[]={0x184443,0x99331d,0xb9873d,0x1e334e,0x526135,
                                  0x733747,0x3a6b86,0x524567,0xa88d73,0x3e4a57,0x608373};
        const uint32 Tint=bDriver?0xaa2941:Dyes[(Outfit*7+MeshIndex*3)%11];
        const float Strength=bDriver?.83f:Outfit<8 || MeshIndex==4?0.f:.95f;
        for(int32 i=0;i<N;i++){
            const auto& V=Source->Vertices[i];
            Positions[i]=FVector(V.Position)*100.;
            Normals[i]=FVector(V.Normal);
            Tangents[i]=FProcMeshTangent(FVector(Source->Frames[i].U),Source->Frames[i].Flip);
            UV.Emplace(V.UV.X,V.UV.Y);
            const float Cut=bDriver?
                FMath::SmoothStep(.859f,.938f,V.Position.Z)*(1.f-FMath::SmoothStep(1.431f,1.49f,V.Position.Z)):
                FMath::SmoothStep(.756f,.88f,V.Position.Z)*(1.f-FMath::SmoothStep(1.39f,1.5f,V.Position.Z));
            if(Detailed && V.Position.Z>1.51f){
                // Above the shirt, alpha is zero and the tint is unused.
                // Store the cross-strand gradient in the atlas tangent frame,
                // including the sign of mirrored islands. No extra UV channel.
                const auto Finish=bw::face::finish({V.Position.X,V.Position.Y,V.Position.Z},MeshIndex);
                const auto& Frame=Source->Frames[i];
                const FVector3f Across=Vec(Finish.across);
                const FVector3f Y=(V.Normal^Frame.U)*(Frame.Flip?-1.f:1.f);
                const FVector2f Axis=FVector2f(Across|Frame.U,Across|Y).GetSafeNormal();
                Colors.Emplace(uint8(127.5f+127.49f*Axis.X),uint8(127.5f+127.49f*Axis.Y),
                               uint8(Finish.oil*255.+.5),0);
            }else{
                Colors.Emplace(uint8(Tint>>16),uint8(Tint>>8),uint8(Tint),uint8(Cut*Strength*255.f));
            }
        }
        auto* Part=NewObject<UProceduralMeshComponent>(Port);
        Component=Part;
        Part->SetupAttachment(Port->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetVisibility(false);
        Part->SetCastShadow(true);
        Skin=Part->CreateDynamicMaterialInstance(0,Material);
        Part->CreateMeshSection(0,Positions,Source->Indices,Normals,UV,Source->Surface,Source->Features,Source->Fibres,Colors,Tangents,false);
        if(Source->Optics){
            if(auto* Lens=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/Crowd/M_Cornea.M_Cornea"))){
                Cornea=Part->CreateDynamicMaterialInstance(1,Lens);
                if(Cornea.IsValid())UpdateFacialDetail(Part,*Source,{},FQuat4f::Identity,FVector3f::ZeroVector,true);
            }
        }
        Part->RegisterComponent();
        return true;
    }
    void Pose(const bw::Gait& G,double Time,int Style,bool Close,const FVector& Camera=FVector::ZeroVector){
        auto* Part=Component.Get();
        if(!Part) return;
        auto& [Positions,Normals,Tangents]=Scratch(Bind->Vertices.Num());
        FBoneMap Bones[12];
        Palette(G,Bones);
        const int32 Supporting=G.plant==0.?-1:G.plant>0.?8:7;
        FBoneMap Hand{};
        if(Supporting>=0){
            const bw::Wrist Cuff(G.plant);
            const auto& Arm=Bones[Supporting];
            const auto& R=Cuff.rotation;
            Hand={Arm.Rotate(Vec(R.x)),Arm.Rotate(Vec(R.y)),Arm.Rotate(Vec(R.z)),
                  Arm.Origin+Arm.Rotate(Vec(Cuff.point({})))};
        }
        // Stabilize the gaze against chest twist and add slow, independent looks
        // toward the waterfront. Blend the rotation through the neck only.
        const auto& Torso=Bones[11];
        const FVector3f Neck=Torso.Rotate(FVector3f(.005f,0.f,1.49f))+Torso.Origin;
        FVector3f Offset=Vec(bw::strideOffset(G));
        const double Phase=Time+Style*2.399963;
        const double Look=(14.*bw::presence::glance(Phase,9.6+.41*(Style%5),.55)-
                            7.*bw::presence::glance(Phase+4.1,15.5+.77*(Style%4),.25))*(Style%2?1.:-1.);
        const double Future=bw::stroll(Style,Time+.115).yaw;
        const double Lead=bw::limit(std::remainder(Future-G.root.yaw,2.*bw::pi)*bw::life::degrees,-15.,15.);
        const double Gesture=bDriver?G.palmTurn:0.;
        const double Yaw=bDriver?G.lookYaw+.42*Look*(1.-Gesture):(G.bones[0].yaw*.86+Lead+Look*(1.-std::abs(Lead)/15.))*(1.-G.attention)+G.lookYaw;
        const double Pitch=1.45*std::sin(Phase*.89)-2.1*bw::presence::glance(Phase+1.1,8.58,.28)+G.lookPitch;
        FQuat4f Head=FRotator3f(float(Pitch),float(Yaw),float(-G.bones[11].roll*.6)).Quaternion();
        bw::face::Motion Expression{};
        if(!Bind->Controls.IsEmpty()){
            Expression=bw::face::sample(Time,Style,G.attention);
            const double Voice=bDriver?G.palmTurn:G.speaking;
            const double Alarm=FMath::Max(0.,G.attention-G.socialSmile*2.-Voice);
            Expression.jaw=bw::face::articulation(Time,Style,Voice,Alarm);
            Expression.smile+=G.socialSmile*(1.-Expression.smile);
            if(bDriver)Expression.smile+=G.palmTurn*(1.15-Expression.smile);
        }
        // Procedural mesh sections have rigid motion vectors. In a close-up,
        // anchor those vectors at the eyes. Subtract exactly the same delta
        // in local space to leave world-space skinning unchanged.
        if(Close && !Bind->Controls.IsEmpty()){
            const auto Eyes=Bind->EyeCenter;
            if(!Camera.IsZero()){
                const auto Local=FRotator(0.,G.root.yaw*bw::life::degrees,0.).UnrotateVector(
                    Camera*.01-FVector(G.root.x,G.root.y,G.ground));
                const auto ToCamera=Head.UnrotateVector(FVector3f(Local)-Neck)+Neck-Torso.Origin-Torso.Rotate(Eyes);
                const auto Fix=bw::face::notice(Expression,{ToCamera|Torso.X,ToCamera|Torso.Y,ToCamera|Torso.Z},
                                                Time,Style,G.attention);
                Head=FRotator3f(float(Pitch+Fix.pitch),float(Yaw+Fix.yaw),float(-G.bones[11].roll*.6)).Quaternion();
            }
            Offset=Neck+Head.RotateVector(Torso.Rotate(Eyes)+Torso.Origin-Neck)-Eyes;
        }
        StrideCm=FVector(Offset)*100.;
        // Secondary motion for loose hair. Pin at the crown
        // and let the tips lag the shoulders. Low-frequency wind is shared
        // by both sides, while the arm swing affects opposite sides.
        const double Gust=.0045*std::sin(Phase*3.9)+.0021*std::sin(Phase*7.17);
        const float Wind=bLooseHair?float(Hair.update(Time,G.root.yaw+
            (G.bones[11].yaw+G.bones[0].yaw+.54*Yaw)/bw::life::degrees,Gust)):0.f;
        const float Swing=bLooseHair?float(G.bones[0].yaw*.00122):0.f;
        const float SleeveLift=Gesture>0.?float(.123*bw::life::smooth(G.bones[4].pitch/83.)):0.f;
        const FVertex* Rest=Bind->Vertices.GetData();
        for(int32 i=0;i<Positions.Num();++i){
            const FVertex& V=Rest[i];
            const auto& Frame=Bind->Frames[i];
            FVector3f P(0.f),N(0.f),T(0.f);
            FVector3f Point=V.Position,Normal=V.Normal,U=Frame.U;
            if(Gesture>0. && V.Bones[0]==8 && V.Position.Z<1.046f){
                const auto HandPose=bw::PlayerGait::hand({Point.X,Point.Y,Point.Z},G.palmTurn);
                const auto& R=HandPose.rotation;
                Point=Vec(HandPose.point);
                Normal=Vec(R.apply({Normal.X,Normal.Y,Normal.Z}));
                U=Vec(R.apply({U.X,U.Y,U.Z}));
            }else if(SleeveLift>0.f && Point.Z>1.04f && Point.Z<1.40f && Point.Y>.105f && Point.Y<.185f){
                // The scanned shirt joins the inner sleeve at rest. Lift
                // this fold before skinning to keep fabric under the joint.
                Point.Z+=SleeveLift*(1.f-FMath::SmoothStep(0.f,.04f,FMath::Abs(Point.Y-.145f)))*
                    FMath::SmoothStep(1.04f,1.20f,Point.Z)*(1.f-FMath::SmoothStep(1.20f,1.40f,Point.Z));
            }
            for(int k=0;k<4;k++){
                const float W=V.Weights[k];
                if(W<=0) continue;
                const auto& Bone=Bones[V.Bones[k]];
                float BaseWeight=W;
                if(V.Bones[k]==Supporting && V.Position.Z<.936f){
                    const float Flex=W*float(bw::Wrist::weight({0,0,V.Position.Z}));
                    BaseWeight-=Flex;
                    P+=(Hand.Rotate(V.Position)+Hand.Origin)*Flex;
                    N+=Hand.Rotate(V.Normal)*Flex;
                    T+=Hand.Rotate(Frame.U)*Flex;
                }
                P+=(Bone.Rotate(Point)+Bone.Origin)*BaseWeight;
                N+=Bone.Rotate(Normal)*BaseWeight;
                T+=Bone.Rotate(U)*BaseWeight;
            }
            if(V.Position.Z>1.455f){
                const float Blend=FMath::SmoothStep(1.455f,1.568f,V.Position.Z);
                P=FMath::Lerp(P,Neck+Head.RotateVector(P-Neck),Blend);
                N=FMath::Lerp(N,Head.RotateVector(N),Blend);
                T=FMath::Lerp(T,Head.RotateVector(T),Blend);
            }
            if(bLooseHair && V.Position.Z>1.245f && V.Position.Z<1.66f){
                const FVector3f& Q=V.Position;
                const float Loose=FMath::SmoothStep(1.245f,1.378f,Q.Z)*
                    (1.f-FMath::SmoothStep(1.44f,1.66f,Q.Z));
                const float Flank=FMath::Clamp(Q.Y*12.f,-1.f,1.f);
                const float Fall=Loose*FMath::SmoothStep(.056f,.105f,FMath::Abs(Q.Y))*
                    (1.f-FMath::SmoothStep(.145f,.196f,FMath::Abs(Q.Y)));
                const float Shift=Fall*(Wind-Swing);
                P.Y+=Shift;
                P.X+=Fall*Flank*Swing*.51f;
                // Tilt the shading frame with the slope of the loose lock.
                N.Z+=Shift*N.Y*4.6f;
                T.Y-=Shift*T.Z*4.6f;
            }
            Positions[i]=FVector(P-Offset)*100.;
            N.Normalize();
            Normals[i]=FVector(N);
            Tangents[i]=FProcMeshTangent(FVector((T-N*(T|N)).GetSafeNormal()),Frame.Flip);
        }
        if(!Bind->Controls.IsEmpty()){
            if(Cornea.IsValid() && Bind->Optics){
                const FQuat4f Body=FRotationMatrix44f::MakeFromXY(Torso.X,Torso.Y).ToQuat();
                UpdateFacialDetail(Part,*Bind,Expression,Head*Body,
                    Neck+Head.RotateVector(Torso.Origin-Neck)-Offset,false);
                // The closed scan stays behind the separate animated lids.
                Expression.blink=Expression.glance=0.;
            }
            for(const auto& Control:Bind->Controls){
                const auto Delta=Vec(Control.Shape.offset(Expression));
                Positions[Control.Index]+=FVector(Head.RotateVector(Torso.Rotate(Delta)))*100.;
            }
        }
        Move(G.root,G.ground);
        Part->UpdateMeshSection(0,Positions,Normals,{}, {},Tangents);
    }
    bool Observe(const bw::Drive& Drive,int Style){
        Attention.observe(Drive,Anchor,Style,Facing);
        const double Before=Nod;
        Nod=Style-16==Drive.greetedGuest?std::sin(bw::pi*bw::life::smooth((Drive.time-Drive.greetingTime)/.64)):0.;
        return Attention.turning || Before>.001 || Nod>.001;
    }
    void Idle(double Time,int Style){
        auto* Part=Component.Get();
        if(!Part) return;
        auto& [Positions,Normals,Tangents]=Scratch(Bind->Vertices.Num());
        auto Posture=bw::presence::standing(Time,Style,Facing);
        if(Attention.flinch>0.){
            const double Alarm=Attention.flinch;
            const double Turn=Attention.turn/bw::life::degrees;
            Posture.head=bw::life::yaw(.62*Turn)*bw::life::pitch(-.12*Alarm)*Posture.head;
            Posture.torso=bw::life::yaw(.38*Turn)*bw::life::pitch(-.08*Alarm)*Posture.torso;
            Posture.hips=Posture.hips+bw::V(-.025,0,-.028)*Alarm;
        }
        Posture.head=bw::life::pitch(-.16*Nod)*Posture.head;
        // Deform from rest each time. The feet stay fixed through the ankle,
        // and the face moves rigidly above the soft neck transition.
        const bw::V Neck(.005,0,1.49),Spine(0,0,1.045);
        const FVertex* Rest=Bind->Vertices.GetData();
        for(int32 i=0;i<Positions.Num();++i){
            const auto& V=Rest[i];
            bw::V P(V.Position.X,V.Position.Y,V.Position.Z),N(V.Normal.X,V.Normal.Y,V.Normal.Z);
            const auto& Frame=Bind->Frames[i];
            bw::V T(Frame.U.X,Frame.U.Y,Frame.U.Z);
            const double Z=P.z;
            if(Z>1.455){
                const double Blend=bw::life::smooth((Z-1.455)/.098);
                P=P+(Neck+Posture.head.apply(P-Neck)-P)*Blend;
                N=N+(Posture.head.apply(N)-N)*Blend;
                T=T+(Posture.head.apply(T)-T)*Blend;
            }
            if(Z>.89){
                const double Blend=bw::life::smooth((Z-.89)/.44);
                P=P+(Spine+Posture.torso.apply(P-Spine)+Posture.chest-P)*Blend;
                N=N+(Posture.torso.apply(N)-N)*Blend;
                T=T+(Posture.torso.apply(T)-T)*Blend;
            }
            P=P+Posture.hips*bw::life::smooth((Z-.14)/.76);
            Positions[i]=FVector(P.x,P.y,P.z)*100.;
            Normals[i]=FVector(N.x,N.y,N.z).GetSafeNormal();
            const FVector X(T.x,T.y,T.z);
            Tangents[i]=FProcMeshTangent((X-Normals[i]*(X|Normals[i])).GetSafeNormal(),Frame.Flip);
        }
        Part->UpdateMeshSection(0,Positions,Normals,{}, {},Tangents);
    }
    void Move(bw::Pose P,double Z,double Scale=1.){
        if(auto* Part=Component.Get()){
            if(!bw::patrons().empty()){Anchor=P;Facing=bw::presence::listener(P);}
            if(Probes){
                const auto Illumination=Probes->sample({P.x,P.y,Z+1.28*Scale});
                const FLinearColor Light(Illumination.x,Illumination.y,Illumination.z);
                if(!LastLight.Equals(Light,.002f)){
                    static const FName Parameter(TEXT("PortIrradiance"));
                    for(auto* Target:{Skin.Get(),Cornea.Get()})
                        if(Target)Target->SetVectorParameterValue(Parameter,Light);
                    LastLight=Light;
                }
            }
            // Retain the last mesh offset on frames that skip reskinning.
            const FRotator FacingRotation(0,P.yaw*bw::life::degrees,0);
            Part->SetWorldLocationAndRotation(FVector(P.x*100,P.y*100,Z*100)+FacingRotation.RotateVector(StrideCm),FacingRotation);
            if(Scale!=1.)Part->SetWorldScale3D(FVector(Scale));
        }
    }
    void Seat(const FTransform& Mount){
        if(auto* Part=Component.Get())Part->SetWorldTransform(FTransform(FQuat::Identity,StrideCm)*Mount);
    }
    void Show(bool ShowIt){
        if(auto* Part=Component.Get(); Part && Part->IsVisible()!=ShowIt) Part->SetVisibility(ShowIt);
    }
};
