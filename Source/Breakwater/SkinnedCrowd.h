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
#include "StreetFace.h"
#include "Portrait.h"
#include "LightProbes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlayerGait.h"
#include "Wardrobe.h"
#include "Grasp.h"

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
inline Posture standing(double time,int style,double facing,double occupied=0.){
    const double phase=style*2.399963;
    const double inhale=std::sin(time*(1.38+.069*(style%7))+phase);
    const double sway=std::sin(time*(.34+.025*(style%6))+phase*1.7);
    const double support=sway*(1.5-.5*sway*sway);
    const double sign=style%2?1.:-1.;
    auto focus=[&](double t){
        const double away=glance(t+phase,9.2+.45*(style%5),.68);
        const double back=glance(t-.73*phase,15.8+.53*(style%4),.45);
        return facing*(.86-.49*away)+sign*(14.*away-8.*back)*(1.-.86*occupied);
    };
    const double look=focus(time),follow=.25*focus(time-.27);
    const double nod=glance(time+phase*.77,7.37+.38*(style%3),.03);
    const double tilt=1.35*std::sin(time*.83+phase)-4.1*nod*(1.-.87*occupied);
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

// Immutable bind meshes shared between walkers. Only positions and normals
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
        TArray<FControl> Controls,GuestFace;
        struct FEnd {int32 Index;float Weight;};
        TArray<FEnd> Loose;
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

        // Fit the eye and mouth section to each unrefined street scan
        // once. Only exposed eyes need the overlay. No resident gets the
        // extra triangles until the camera actually approaches them.
        std::vector<float> ArmWeights;
        void FitStreetFace(int32 MeshIndex,TArray<float>& Cavity){
            if(MeshIndex==3 || (MeshIndex>=6 && MeshIndex<=8)){
                bw::visitors::Sleeve Fit;
                Fit.vertices.reserve(Vertices.Num());
                for(const auto& V:Vertices){
                    float Weight=0.f;
                    for(int k=0;k<4;++k)if(V.Bones[k]==4 || V.Bones[k]==8)Weight+=V.Weights[k];
                    Fit.add({V.Position.X,V.Position.Y,V.Position.Z},Weight);
                }
                for(int32 i=0;i<Indices.Num();i+=3)Fit.triangle(Indices[i],Indices[i+1],Indices[i+2]);
                ArmWeights=Fit.solve();
            }
            std::vector<bw::V> Points;
            Points.reserve(Vertices.Num()+224);
            for(const auto& V:Vertices)Points.emplace_back(V.Position.X,V.Position.Y,V.Position.Z);
            std::vector<int> Faces(Indices.GetData(),Indices.GetData()+Indices.Num());
            // Only the mouth and base of the nose need the extra samples.
            // Every edge in this patch is rigidly attached to the head.
            Vertices.Reserve(Vertices.Num()+224);
            bw::face::tessellate(Points,Faces,[MeshIndex](bw::V P){
                return bw::face::midfaceSpacing(P,MeshIndex);
            },[&](int A,int B,bw::V P){
                FVertex Mid=Vertices[A];
                Mid.UV=(Mid.UV+Vertices[B].UV)*.5f;
                Mid.Normal=(Mid.Normal+Vertices[B].Normal).GetSafeNormal();
                Vertices.Add(Mid);
                return P;
            });
            Cavity.Reserve(Vertices.Num());
            for(int32 i=0;i<Vertices.Num();++i){
                auto& V=Vertices[i];
                bw::V Normal(V.Normal.X,V.Normal.Y,V.Normal.Z);
                Cavity.Add(float(bw::face::sculptStreet(Points[i],Normal,MeshIndex)));
                V.Normal=FVector3f(Normal.x,Normal.y,Normal.z);
                V.Position=FVector3f(Points[i].x,Points[i].y,Points[i].z);
            }
            Indices.Reset();
            Indices.Append(Faces.data(),int32(Faces.size()));
            if(MeshIndex==6)return; // Sunglasses
            Optics=MakeUnique<bw::face::Eyes>();
            if(!Optics->fit(MeshIndex,Points,Faces) || !Detail.fit(MeshIndex,Points,Faces))Optics.Reset();
        }

        // Approximate short-range occlusion at the sockets, collar and seams
        // with oriented triangle disks. Restrict the gather to 5 cm so the
        // shading stays local through a stride. Run once per shared bind mesh.
        void BuildSurface(int32 MeshIndex,const TArray<float>& Cavity){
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
            // Reuse the portrait channels on ordinary people. No extra
            // mesh section, pose update or dynamic texture is required.
            const bool Portrait=!Features.IsEmpty();
            if(!Portrait){
                Features.Reserve(Vertices.Num());
                Fibres.Reserve(Vertices.Num());
            }
            int32 Id=0;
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

                const bw::V Point(P.X,P.Y,P.Z);
                const auto Pattern=bw::wardrobe::pattern(Point,MeshIndex);
                if(!Portrait){
                    if(P.Z>1.50f){
                        const auto Face=bw::face::relief(Point,MeshIndex);
                        Surface.Last().X*=Face.shade*Cavity[Id];
                        V.Normal=(V.Normal+FVector3f(Face.slope.x,Face.slope.y,Face.slope.z)).GetSafeNormal();
                        const auto Shape=bw::face::bind(Point,MeshIndex);
                        if(Shape.iris || Shape.lid || Shape.brow || Shape.lip || Shape.cheek || Shape.jaw)
                            GuestFace.Add(FControl{Id,Shape});
                    }
                    if(MeshIndex<bw::wardrobe::portraits && P.Z>1.195f){
                        const auto Groom=bw::face::finish(Point,MeshIndex);
                        Features.Emplace(0.,Groom.hair);
                        Fibres.Emplace(Groom.u,Groom.v);
                        if(Groom.hair>.48 && MeshIndex!=4){
                            // Broad locks are still visible when individual
                            // strands fall below the texture mip footprint.
                            const float T=float(Groom.u);
                            const float Curl=.124f*FMath::Sin(63.f*T+4.7f*P.Z)+.061f*FMath::Cos(127.f*T);
                            const auto Across=FVector3f(Groom.across.x,Groom.across.y,Groom.across.z).GetSafeNormal();
                            const float Amount=FMath::SmoothStep(.48f,.98f,float(Groom.hair));
                            const float Hairline=FMath::SmoothStep(1.672f,1.732f,P.Z)*
                                (1.f-FMath::SmoothStep(1.727f,1.782f,P.Z));
                            Surface.Last().X*=1.-Amount*(.055f+.073f*Hairline-.051f*FMath::Cos(63.f*T+4.7f*P.Z));
                            V.Normal=(V.Normal+Across*(Amount*Curl)).GetSafeNormal();
                        }
                    }else if((MeshIndex==6 || MeshIndex==7 || MeshIndex==9) && P.Z>1.01f){
                        const auto Lock=bw::wardrobe::locks(Point,MeshIndex);
                        Features.Emplace(0.,Lock.weight);
                        Fibres.Emplace(Lock.u,Lock.v);
                        // Break the broad white highlight into soft locks.
                        // Bend only the shading normal, before tangent fit.
                        const float Amount=FMath::SmoothStep(1.49f,1.58f,P.Z)*float(Lock.weight);
                        const float U=float(Lock.u);
                        const float Ripple=.103f*FMath::Sin(178.f*U)+.044f*FMath::Sin(323.f*U);
                        const auto Along=FVector3f(P.Y,.023f-P.X,.012f).GetSafeNormal();
                        const auto Gradient=FMath::Lerp(Along,FVector3f(0,1,0),
                            FMath::SmoothStep(1.746f,1.798f,P.Z));
                        V.Normal=(V.Normal+Gradient*(Ripple*Amount)).GetSafeNormal();
                        if(P.X>.031f && P.Z>1.54f && Lock.weight<.20){
                            // Keep the high frequency sample near-isotropic
                            // over the face instead of following the hair.
                            Fibres.Last()=FVector2D(.5+2.7*P.Y,2.7*(P.Z+.32*P.X));
                        }
                    }else{
                        Features.Emplace(0.,0.);
                        Fibres.Emplace(P.Y*4.,P.Z*4.);
                    }
                }
                if(!Portrait && (MeshIndex==0 || MeshIndex==3 || MeshIndex==7 || MeshIndex==9)
                        && P.Z<1.657f && P.Z>1.214f && Features[Id].Y>.32){
                    const float Free=FMath::SmoothStep(.32f,.94f,float(Features[Id].Y))*
                        FMath::SmoothStep(1.214f,1.336f,P.Z)*(1.f-FMath::SmoothStep(1.45f,1.657f,P.Z));
                    if(Free>.02f)Loose.Add(FEnd{Id,Free});
                }
                // Eye and shirt never overlap. Encode them on opposite
                // sides of zero in UV2.x. Do not stretch UVs at the hem.
                Features[Id].X-=Pattern.weight;
                if(P.Z<1.547f && Features[Id].Y<.55)
                    Fibres[Id]=FVector2D(Pattern.u,Pattern.v);
                ++Id;
                // Shallow cloth gathers follow the original body coordinates
                // across UV seams. Fade before the collar and bare forearms.
                const float Side=FMath::Abs(P.Y);
                const float Sleeve=(MeshIndex!=2 && MeshIndex!=7)?1.f:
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
                    const FVector3f Slope(.046f*Fold,.113f*Drape,
                        .155f*Fold+.173f*Gather*FMath::Cos(Phase));
                    V.Position+=V.Normal*(.0021f*Gather*Cloth*FMath::Sin(Phase));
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
            const bool Street=MeshIndex>=bw::wardrobe::portraits;
            // Add after the occlusion and tangent passes. The fine ribbons
            // must not cast dark pinholes onto the underlying hair.
            for(int32 i=0;i<Roots;++i){
                FVertex Root=Vertices[i];
                const auto P=Root.Position,N=Root.Normal;
                if(Street && ((i&1)!=0 || P.Z<1.574f || Features[i].Y<.88))continue;
                if(!Street && Controls.IsEmpty()){
                    if(Vertices.Num()-Roots>=7*24)break;
                    if(i%5 || P.Z<1.586f || Features[i].Y<.91)continue;
                }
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
                    if(Street){
                        const auto Lock=bw::wardrobe::locks(Q,MeshIndex);
                        Fibres.Emplace(Lock.u,Lock.v);
                    }else{
                        const auto Finish=bw::face::finish(Q,MeshIndex);
                        Fibres.Emplace(Finish.u,Finish.v);
                    }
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
            TArray<float> Cavity;
            if(Detailed)FitFace(MeshIndex);
            else FitStreetFace(MeshIndex,Cavity);
            if(MeshIndex==9){
                for(auto& V:Vertices)if(V.Position.Z>.96f && V.Position.Z<1.145f){
                    const auto Q=bw::wardrobe::clasp({V.Position.X,V.Position.Y,V.Position.Z});
                    V.Position=FVector3f(Q.x,Q.y,Q.z);
                }
            }
            BuildSurface(MeshIndex,Cavity);
            BuildFrames();
            if(!Detailed)Roots=Vertices.Num();
            if(Detailed || MeshIndex==0 || MeshIndex==3 || MeshIndex==5 ||
               MeshIndex==6 || MeshIndex==7 || MeshIndex==9)AddFlyaways(MeshIndex);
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
    // Keep a section once created to avoid rebuilding the entire body
    // proxy each time the camera turns. Hidden sections receive no uploads.
    bool bStreetEyes=false;
    void StreetDetail(UProceduralMeshComponent* Part,bool Near,bw::face::Motion& Motion,
                      const FQuat4f& Rotation,const FVector3f& Origin){
        if(!Near || !Bind->Optics){
            if(bStreetEyes)Part->SetMeshSectionVisible(1,false);
            bStreetEyes=false;
            return;
        }
        const bool Create=!Cornea.IsValid();
        if(Create){
            auto* Lens=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/Crowd/M_Cornea.M_Cornea"));
            if(!Lens)return;
            Cornea=Part->CreateDynamicMaterialInstance(1,Lens);
            if(!Cornea.IsValid())return;
            Cornea->SetVectorParameterValue(TEXT("PortIrradiance"),LastLight);
        }
        UpdateFacialDetail(Part,*Bind,Motion,Rotation,Origin,Create);
        if(!bStreetEyes && !Create)Part->SetMeshSectionVisible(1,true);
        bStreetEyes=true;
        Motion.blink=Motion.glance=0.;
    }

    FVector StrideCm=FVector::ZeroVector;
    // One small rigid attachment on selected residents. Keep the vertices
    // on the GPU and move just its frame with the chest or the head.
    TWeakObjectPtr<UProceduralMeshComponent> Accessory,HandProp;
    FVector BodyScale=FVector::OneVector;
    bw::V GarmentOrigin;
    bool bHeadwear=false,bFreeSleeves=false,bWatch=false;
    void Dress(AActor* Port,UProceduralMeshComponent* Part,int MeshIndex,int Outfit){
        using namespace bw::wardrobe;
        const auto FitBody=fit(MeshIndex,Outfit,bWharf);
        BodyScale=FVector(1.,FitBody.breadth,FitBody.height);
        Part->SetRelativeScale3D(BodyScale);
        bFreeSleeves=MeshIndex>=6 && MeshIndex<=8;
        const auto Kind=choose(MeshIndex,Outfit);
        bWatch=bWharf && MeshIndex==9 && Outfit==46;
        if(Kind==Item::None && !bWatch)return;
        const bool Glasses=Kind==Item::Shades || bWatch;
        auto* Fabric=LoadObject<UMaterialInterface>(nullptr,Glasses?
            TEXT("/Game/Materials/M_Quay.M_Quay"):TEXT("/Game/Materials/Surfaces/M_Linen.M_Linen"));
        if(!Fabric)return;
        bHeadwear=!bWatch && Kind!=Item::Daypack;
        auto Garment=bWatch?watch():Glasses?sunglasses():bHeadwear?headwear(MeshIndex,Outfit,Kind==Item::BallCap):pack(MeshIndex,Outfit);
        if(bWharf){
            GarmentOrigin=centre(Kind,MeshIndex,bWatch);
            for(auto& Point:Garment.data)Point.pos=Point.pos-GarmentOrigin;
        }
        Accessory=Attachment(Part,Garment,Fabric,Glasses,bWatch?1680.f:bHeadwear?6800.f:8600.f);
        if(auto* Piece=Accessory.Get())Piece->SetRelativeLocation(FVector(Vec(GarmentOrigin))*100.);
    }
    static UProceduralMeshComponent* Attachment(UProceduralMeshComponent* Part,const bw::Mesh& Garment,
                                                 UMaterialInterface* Fabric,bool Roughness,float Cutoff){
        auto* Piece=NewObject<UProceduralMeshComponent>(Part->GetOwner());
        Piece->SetupAttachment(Part);
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetVisibility(false);
        Piece->SetCullDistance(Cutoff);
        TArray<FVector> P,N;
        TArray<FVector2D> UV;
        TArray<FColor> Color;
        TArray<int32> Index;
        const int32 Count=int32(Garment.data.size());
        P.Reserve(Count);N.Reserve(Count);UV.Reserve(Count);Color.Reserve(Count);Index.Reserve(Count);
        for(const auto& V:Garment.data){
            P.Emplace(V.pos.x*100.,V.pos.y*100.,V.pos.z*100.);
            N.Emplace(V.n.x,V.n.y,V.n.z);
            if(Roughness)UV.Emplace(double(V.rgb>>24)/255.,0.);
            else UV.Emplace((V.pos.x+V.pos.y)*2.8,V.pos.z*2.8);
            const auto Ink=FColor(uint8(V.rgb>>16),uint8(V.rgb>>8),uint8(V.rgb));
            Color.Add(FLinearColor::FromSRGBColor(Ink).ToFColor(false));
        }
        for(int32 i=0;i<Count;i+=3){Index.Add(i);Index.Add(i+2);Index.Add(i+1);}
        Piece->CreateMeshSection(0,P,Index,N,UV,Color,TArray<FProcMeshTangent>(),false);
        Piece->SetMaterial(0,Fabric);
        Piece->RegisterComponent();
        return Piece;
    }
    bool bDriver=false,bLooseHair=false,bWharf=false;
    int OutfitNumber=0;
    TUniquePtr<bw::visitors::Chair> Chair;
    TUniquePtr<bw::visitors::Grasp> Fingers;
    bw::face::HairMotion Hair;
    double Facing=0.;
    bw::Pose Anchor{};
    bw::V PartnerEyes,GreetingEyes;
    bw::Witness Attention;
    bw::PoseSchedule Schedule;
    double Nod=0.,Welcome=0.,Smile=0.;
    struct FBuffers { TArray<FVector> Positions,Normals; TArray<FProcMeshTangent> Tangents; };
    void SettleHair(FBuffers& Buffers,double Time,double Bearing,int Style){
        if(!bWharf || Bind->Loose.IsEmpty())return;
        const double Phase=Time+.931*Style;
        const double Gust=.0038*std::sin(2.3*Phase)+.0018*std::sin(4.72*Phase);
        const double Lag=Hair.update(Time,Bearing,Gust);
        for(const auto& Tip:Bind->Loose){
            // The roots stay attached to the skull. Deflect only the
            // loose ends, carrying the normal along with the local bend.
            const double D=Lag*Tip.Weight;
            auto& N=Buffers.Normals[Tip.Index];
            auto& P=Buffers.Positions[Tip.Index];
            P.Y+=100.*D;
            const double K=4.7*D,Y=N.Y;
            N.Y-=K*N.Z;N.Z+=K*Y;
        }
    }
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
    bool Init(AActor* Port,int MeshIndex,UMaterialInterface* Material,int Outfit,bool bPlayer=false,bool Wharf=false,bool Stationary=false){
        if(!Port || !Port->GetRootComponent() || !Material || MeshIndex<0 || MeshIndex>=bw::wardrobe::castCount ||
           Component.IsValid()) return false;
        // Share the detailed face and fibre data with the closest third-person view.
        bDriver=bPlayer;bWharf=Wharf;OutfitNumber=Outfit;
        static TWeakPtr<FBindMesh> Cache[bw::wardrobe::castCount+bw::wardrobe::portraits];
        const bool Detailed=MeshIndex<bw::wardrobe::portraits && (bDriver || (Outfit>=1 && Outfit<=7));
        bLooseHair=Detailed && (MeshIndex==0 || MeshIndex==3);
        const int Slot=MeshIndex+(Detailed?bw::wardrobe::castCount:0);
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
        for(int32 i=0;i<N;i++){
            const auto& V=Source->Vertices[i];
            Positions[i]=FVector(V.Position)*100.;
            Normals[i]=FVector(V.Normal);
            Tangents[i]=FProcMeshTangent(FVector(Source->Frames[i].U),Source->Frames[i].Flip);
            UV.Emplace(V.UV.X,V.UV.Y);
            const auto Dye=bw::wardrobe::dye(MeshIndex,Outfit,{V.Position.X,V.Position.Y,V.Position.Z},bDriver,bWharf);
            if(Detailed && V.Position.Z>1.51f && Dye.strength<.001){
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
            }else if(!Detailed && V.Position.Z>1.50f && Dye.strength<.001){
                const auto P=bw::face::pigment({V.Position.X,V.Position.Y,V.Position.Z},MeshIndex);
                Colors.Emplace(uint8(P.socket*255.+.5),uint8(P.flush*255.+.5),uint8(P.oil*255.+.5),0);
            }else{
                const auto Tint=Dye.color;
                // Vertex tint is consumed in linear space. The wardrobe
                // swatches are sRGB, so direct bytes wash out in sunlight.
                const auto Ink=FColor(uint8(Tint>>16),uint8(Tint>>8),uint8(Tint));
                auto Linear=FLinearColor::FromSRGBColor(Ink).ToFColor(false);
                Linear.A=uint8(Dye.strength*255.);
                Colors.Add(Linear);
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
        // Replace only the fused digits of a selected working hand. The
        // section retains the same vertex count, shader and UV channels.
        TArray<int32> WorkingIndices;
        TArray<FVector2D> Visibility;
        if(Wharf && Stationary && !Source->ArmWeights.empty()){
            std::vector<int> Topology;
            auto Grip=MakeUnique<bw::visitors::Grasp>();
            auto Read=[&](int i){
                const auto P=Source->Vertices[i].Position;
                const float Weight=i<int32(Source->ArmWeights.size())?Source->ArmWeights[i]:0.f;
                return std::make_pair(bw::V(P.X,P.Y,P.Z),Weight);
            };
            if(Grip->fit(Outfit-16,N,Read,Source->Indices.GetData(),Source->Indices.Num(),Topology)){
                WorkingIndices.Append(Topology.data(),int32(Topology.size()));
                Visibility=Source->Surface;
                const auto SkinUV=UV[Grip->texel];
                for(const auto& Point:Grip->points){
                    UV[Point.index]=SkinUV;
                    Colors[Point.index]=FColor(0,uint8(Point.flush*255.f),
                                                     uint8(82.f+167.f*Point.nail),0);
                    Visibility[Point.index]=FVector2D(Point.light,.73);
                }
                Fingers=MoveTemp(Grip);
            }
        }
        Part->CreateMeshSection(0,Positions,Fingers?WorkingIndices:Source->Indices,Normals,UV,
            Fingers?Visibility:Source->Surface,Source->Features,Source->Fibres,Colors,Tangents,false);
        if(Detailed && Source->Optics){
            if(auto* Lens=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/Crowd/M_Cornea.M_Cornea"))){
                Cornea=Part->CreateDynamicMaterialInstance(1,Lens);
                if(Cornea.IsValid())UpdateFacialDetail(Part,*Source,{},FQuat4f::Identity,FVector3f::ZeroVector,true);
            }
        }
        Part->RegisterComponent();
        if(!bDriver)Dress(Port,Part,MeshIndex,Outfit);
        return true;
    }
    void Pose(const bw::Gait& G,double Time,int Style,bool Close,const FVector& Camera=FVector::ZeroVector){
        auto* Part=Component.Get();
        if(!Part) return;
        auto& Buffers=Scratch(Bind->Vertices.Num());
        auto& [Positions,Normals,Tangents]=Buffers;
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
        const double Lead=G.turnLead;
        const double Gesture=bDriver?G.palmTurn:0.;
        const double Yaw=bDriver?G.lookYaw+.42*Look*(1.-Gesture):(G.bones[0].yaw*.86+Lead+Look*(1.-std::abs(Lead)/15.))*(1.-G.attention)+G.lookYaw;
        const double Pitch=1.45*std::sin(Phase*.89)-2.1*bw::presence::glance(Phase+1.1,8.58,.28)+G.lookPitch;
        FQuat4f Head=FRotator3f(float(Pitch),float(Yaw),float(-G.bones[11].roll*.6)).Quaternion();
        const double EyeRadius=bStreetEyes?4.8:4.;
        const bool NearStreet=bWharf && !Bind->GuestFace.IsEmpty() && !Camera.IsZero() &&
            FMath::Square(Camera.X*.01-G.root.x)+FMath::Square(Camera.Y*.01-G.root.y)<EyeRadius*EyeRadius;
        bw::face::Motion Expression{};
        if(!Bind->Controls.IsEmpty() || NearStreet){
            const double Voice=bDriver?G.palmTurn:G.speaking;
            const double Alarm=FMath::Max(0.,G.attention-G.socialSmile*2.-Voice);
            if(bWharf && !bDriver && !Close){
                Expression=bw::face::street(Time,Style,Alarm);
                // The head turns part-way toward a fellow walker. Keep
                // the pupils on the same side instead of scanning away.
                const double Engagement=FMath::Min(1.,Voice+1.25*G.socialSmile);
                Expression.glance+=Engagement*(bw::limit(G.lookYaw*.036,-1.39,1.39)-Expression.glance);
            }else Expression=bw::face::sample(Time,Style,G.attention);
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
        if(auto* Piece=Accessory.Get()){
            const FQuat4f Body=FRotationMatrix44f::MakeFromXY(Torso.X,Torso.Y).ToQuat();
            const auto Pivot=bHeadwear?Neck+Head.RotateVector(Torso.Origin-Neck):Torso.Origin;
            const auto Orientation=bHeadwear?Head*Body:Body;
            const auto AnchorPoint=Pivot+Orientation.RotateVector(Vec(GarmentOrigin));
            Piece->SetRelativeLocationAndRotation(FVector(AnchorPoint-Offset)*100.,FQuat(Orientation));
        }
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
        if(!Bind->Controls.IsEmpty() || NearStreet || bStreetEyes){
            if(Bind->Controls.IsEmpty()){
                const FQuat4f Body=FRotationMatrix44f::MakeFromXY(Torso.X,Torso.Y).ToQuat();
                StreetDetail(Part,NearStreet,Expression,Head*Body,Neck+Head.RotateVector(Torso.Origin-Neck)-Offset);
            }else if(Cornea.IsValid() && Bind->Optics){
                const FQuat4f Body=FRotationMatrix44f::MakeFromXY(Torso.X,Torso.Y).ToQuat();
                UpdateFacialDetail(Part,*Bind,Expression,Head*Body,
                    Neck+Head.RotateVector(Torso.Origin-Neck)-Offset,false);
                // The closed scan stays behind the separate animated lids.
                Expression.blink=Expression.glance=0.;
            }
            for(const auto& Control:NearStreet?Bind->GuestFace:Bind->Controls){
                const auto Delta=Vec(Control.Shape.offset(Expression));
                Positions[Control.Index]+=FVector(Head.RotateVector(Torso.Rotate(Delta)))*100.;
            }
        }
        SettleHair(Buffers,Time,G.root.yaw+(G.bones[11].yaw+Yaw)/bw::life::degrees,Style);
        Move(G.root,G.ground);
        Part->UpdateMeshSection(0,Positions,Normals,{}, {},Tangents);
    }
    bool ShouldPose(int Frame,int Index,double RangeSquared,double Depth,bool Wharf){
        return Schedule.sample(Frame,Index,RangeSquared,Depth,Wharf);
    }
    bw::GuestSchedule GuestClock;
    bool Observe(const bw::Drive& Drive,int Style){
        Welcome=Drive.wharf?bw::guestWelcome(Drive,Style):0.;
        if(Welcome>0. && Style>=16 && Style<16+bw::visitors::count){
            const auto& P=Drive.driver;
            GreetingEyes=bw::wardrobe::GuestFrame(Style-16).local({P.x,P.y,bw::wharfGround(P.x,P.y)+1.66});
        }
        const double Age=Drive.time-Drive.greetingTime;
        Smile=Welcome*bw::life::smooth(Age/.19)*(1.-bw::life::smooth((Age-1.25)/.94));
        Attention.observe(Drive,Anchor,Style,Facing);
        const double Before=Nod;
        Nod=Style-16==Drive.greetedGuest?std::sin(bw::pi*bw::life::smooth((Drive.time-Drive.greetingTime)/.64)):0.;
        return Attention.turning || Before>.001 || Nod>.001;
    }
    void Idle(double Time,int Style,bool Wharf){
        auto* Part=Component.Get();
        if(!Part) return;
        auto& Buffers=Scratch(Bind->Vertices.Num());
        auto& [Positions,Normals,Tangents]=Buffers;
        const double Alarm=Attention.flinch*(1.-Welcome);
        const int Guest=Style-16;
        const bool LocalGuest=Wharf && Guest>=0 && Guest<bw::visitors::count;
        const auto Action=LocalGuest?bw::visitors::moment(Time,Guest,std::max(Welcome,Attention.flinch)):
                                   bw::visitors::Gesture{};
        const double Occupied=LocalGuest?std::max({Action.contact,Action.reading,Welcome,Alarm}):0.;
        auto Posture=bw::presence::standing(Time,Style,Facing,Occupied);
        if(LocalGuest){
            // Include the height difference across the table without
            // letting an ordinary glance pull the eyes off a screen.
            const double Rise=PartnerEyes.z-bw::wardrobe::eyeCentre(Guest).z;
            const double Pitch=bw::wardrobe::readingPitch(Action,Guest)+
                               Action.contact*bw::limit(.48*Rise,-.085,.085);
            Posture.torso=bw::life::yaw(Action.turnBody)*bw::life::pitch(Action.incline)*Posture.torso;
            Posture.head=bw::life::yaw(Action.yaw)*bw::life::pitch(Pitch-.72*Action.incline)*
                         bw::life::roll(Action.tilt)*Posture.head;
        }
        if(Attention.flinch>0.){
            const double Turn=Attention.turn/bw::life::degrees;
            Posture.head=bw::life::yaw(.62*Turn)*bw::life::pitch(-.12*Alarm)*Posture.head;
            // A server can recoil without sweeping an arm through the
            // counter. Other pedestrians have room to turn or duck fully.
            const double Twist=Action.serving?.18:.38;
            Posture.torso=bw::life::yaw(Twist*Turn)*bw::life::pitch((Action.serving?-.025:-.08)*Alarm)*Posture.torso;
            Posture.hips=Posture.hips+bw::V(-.025,0,Action.serving?-.01:-.028)*Alarm;
        }
        if(Chair){
            // Keep the pelvis attached to the slats even during a flinch.
            // Listeners lean toward the table, straightening to speak.
            Posture.hips={};
            const double Lean=Chair->bench?-.034:-.105+.064*Action.speaking;
            Posture.torso=bw::life::pitch(Lean)*Posture.torso;
            Posture.head=bw::life::pitch(-.75*Lean)*Posture.head;
        }
        Posture.head=bw::life::pitch(-.16*Nod)*Posture.head;
        // Deform from rest each time. The feet stay fixed through the ankle,
        // and the face moves rigidly above the soft neck transition.
        const bw::V Neck(.005,0,1.49),Spine(0,0,1.045);
        const auto HeadBasis=Posture.torso*Posture.head;
        const auto BodyOrigin=Spine-Posture.torso.apply(Spine)+Posture.chest+Posture.hips;
        const auto HeadOrigin=BodyOrigin+Posture.torso.apply(Neck-Posture.head.apply(Neck));
        if(auto* Piece=Accessory.Get()){
            const auto Axis=bHeadwear?HeadBasis:Posture.torso;
            auto Pivot=(bHeadwear?HeadOrigin:BodyOrigin)+Axis.apply(GarmentOrigin);
            if(bWatch){
                // The wrist sits in the lower torso blend, just above
                // the hip. Apply only that share of the chest motion.
                const auto Wrist=GarmentOrigin;
                const auto Shift=Axis.apply(Wrist)+BodyOrigin-Wrist;
                Pivot=Pivot-Shift*(1.-bw::life::smooth((Wrist.z-.89)/.44))+bw::V(-.006,0,.004);
            }
            const auto Orientation=FRotationMatrix44f::MakeFromXY(Vec(Axis.x),Vec(Axis.y)).ToQuat();
            Piece->SetRelativeLocationAndRotation(FVector(Vec(Pivot))*100.,FQuat(Orientation));
        }
        const auto Upper=Posture.torso*Action.upper,Lower=Posture.torso*Action.lower;
        const auto UpperOrigin=Posture.torso.apply(Action.shoulder)+BodyOrigin;
        const auto LowerOrigin=Posture.torso.apply(Action.elbow)+BodyOrigin;
        if(auto* Item=HandProp.Get()){
            const auto Axis=Posture.torso*Action.item;
            const auto Orientation=FRotationMatrix44f::MakeFromXY(Vec(Axis.x),Vec(Axis.y)).ToQuat();
            const auto Pivot=BodyOrigin+Posture.torso.apply(Action.prop);
            Item->SetRelativeLocationAndRotation(FVector(Vec(Pivot))*100.,FQuat(Orientation));
        }
        const double Breath=Wharf?.007*std::sin(Time*1.34+Style*2.12):0.;
        const double Acknowledge=Wharf?.016*Nod:0.;
        const FVertex* Rest=Bind->Vertices.GetData();
        for(int32 i=0;i<Positions.Num();++i){
            const auto& V=Rest[i];
            bw::V P(V.Position.X,V.Position.Y,V.Position.Z),N(V.Normal.X,V.Normal.Y,V.Normal.Z);
            const auto& Frame=Bind->Frames[i];
            bw::V T(Frame.U.X,Frame.U.Y,Frame.U.Z);
            const double Z=P.z;
            if(Chair && Z<1.51)P=Chair->pose(P,V.Bones,V.Weights,N,T);
            // A rigid transform preserves the unit normal and orthogonal
            // tangent. Skip the neck blend and normalization in these
            // regions, which include the dense head, hair and shoes.
            if(Z>=1.553 || Z<=bw::visitors::fixedHeight(bFreeSleeves,Action.usesArm())){
                if(Z>=1.553){
                    P=HeadBasis.apply(P)+HeadOrigin;
                    N=HeadBasis.apply(N);T=HeadBasis.apply(T);
                }else P=P+Posture.hips*bw::life::smooth((Z-.14)/.76);
                Positions[i]=FVector(P.x,P.y,P.z)*100.;
                Normals[i]=FVector(N.x,N.y,N.z);
                Tangents[i]=FProcMeshTangent(FVector(T.x,T.y,T.z),Frame.Flip);
                continue;
            }
            if(!Chair && bFreeSleeves && Z<1.37 && Z>.62){
                // Clear the resting fingers from the hip. Relax the hand
                // forward during the transfer of weight between legs.
                const double Flank=P.y>0.?1.:-1.;
                const double Reach=bw::life::smooth((1.37-Z)/.55);
                float Arm=0.f;
                for(int k=0;k<4;k++)
                    if(V.Bones[k]==3 || V.Bones[k]==4 || V.Bones[k]==7 || V.Bones[k]==8)Arm+=V.Weights[k];
                P.y+=Flank*Arm*Reach*.032;
                P.x+=Arm*Reach*(.027+Flank*Posture.hips.y*.53+Breath+Acknowledge);
                P.z+=Arm*Reach*(.16*Breath+.31*Acknowledge);
            }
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
            if(Action.usesArm() && i<int32(Bind->ArmWeights.size()) && V.Position.Y>.05f && Z<1.49){
                const double Weight=Bind->ArmWeights[i];
                if(Weight>.0001){
                    const double U=Weight*bw::life::smooth((Z-1.055)/.132),L=Weight-U;
                    bw::V Base(V.Position.X,V.Position.Y,V.Position.Z);
                    if(Fingers && Weight>.97 && Z<.936)
                        Base=bw::visitors::Grasp::cuff(Base,bw::visitors::places[Guest].look);
                    const bw::V Normal(V.Normal.X,V.Normal.Y,V.Normal.Z);
                    const bw::V Tangent(Frame.U.X,Frame.U.Y,Frame.U.Z);
                    P=P*(1.-U-L)+(Upper.apply(Base)+UpperOrigin)*U+(Lower.apply(Base)+LowerOrigin)*L;
                    if(!Fingers && Action.handset && L>.02 && Z<.92){
                        const auto Palm=Action.lower.apply(Base)+Action.elbow;
                        P=P+Posture.torso.apply(Action.pinch(Base,Palm))*L;
                    }
                    N=N*(1.-U-L)+Upper.apply(Normal)*U+Lower.apply(Normal)*L;
                    T=T*(1.-U-L)+Upper.apply(Tangent)*U+Lower.apply(Tangent)*L;
                }
            }
            Positions[i]=FVector(P.x,P.y,P.z)*100.;
            Normals[i]=FVector(N.x,N.y,N.z).GetSafeNormal();
            const FVector X(T.x,T.y,T.z);
            Tangents[i]=FProcMeshTangent((X-Normals[i]*(X|Normals[i])).GetSafeNormal(),Frame.Flip);
        }
        SettleHair(Buffers,Time,Anchor.yaw+Action.yaw+Attention.turn/bw::life::degrees,Style);
        if(Fingers)Fingers->pose(Action,Time,Guest,[&](int i,bw::V Point,bw::V Normal){
            const auto World=BodyOrigin+Posture.torso.apply(Point);
            const auto Direction=Posture.torso.apply(Normal);
            Positions[i]=FVector(World.x,World.y,World.z)*100.;
            const FVector N(Direction.x,Direction.y,Direction.z);
            Normals[i]=N;
            const FVector Axis=FMath::Abs(N.Z)<.87?FVector::UpVector:FVector::ForwardVector;
            Tangents[i]=FProcMeshTangent((Axis^N).GetSafeNormal(),false);
        });
        if(LocalGuest && (GuestClock.focused || bStreetEyes) && !Bind->GuestFace.IsEmpty()){
            auto Expression=bw::face::street(Time,Style+73,Alarm);
            const auto Eyes=bw::wardrobe::eyeCentre(Guest);
            auto Focus=[&](bw::V Point,double Weight,bool Phone=false){
                if(Weight<=0.)return;
                const auto Offset=bw::face::targetOffset(Time,Guest,Action.speaking,Phone);
                bw::face::fixate(Expression,HeadBasis.inverse().apply(Point-HeadOrigin)-Eyes+Offset,Weight);
            };
            Focus(PartnerEyes,Action.contact);
            if(Action.serving){
                const double Work=(1.-Action.contact)*(1.-Welcome)*(1.-Alarm);
                Expression.elevation+=Work*(-2.39-Expression.elevation);
            }
            if(Action.reading>0.)Focus(BodyOrigin+Posture.torso.apply(bw::wardrobe::screen(Action)),Action.reading,true);
            Focus(GreetingEyes,Welcome*Attention.flinch);
            Expression.smile=.48*Expression.smile+.38*Smile+Action.smile;
            Expression.brow+=.25*Nod;
            Expression.jaw=bw::face::articulation(Time,Style,Action.speaking,.5*Alarm);
            // Round the corners a little before the jaw opens. Listeners
            // keep a relaxed mouth and raise their eyebrows to answer.
            if(Action.speaking>0.){
                Expression.round=Action.speaking*bw::life::smooth(.45+.54*std::sin(Time*11.2+Style));
                Expression.brow+=Action.speaking*(.19+.13*std::sin(Time*3.83+Style));
            }
            const auto Rotation=FRotationMatrix44f::MakeFromXY(Vec(HeadBasis.x),Vec(HeadBasis.y)).ToQuat();
            StreetDetail(Part,GuestClock.focused,Expression,Rotation,Vec(HeadOrigin));
            if(GuestClock.focused)for(const auto& Control:Bind->GuestFace){
                const auto Delta=HeadBasis.apply(Control.Shape.offset(Expression));
                Positions[Control.Index]+=FVector(Delta.x,Delta.y,Delta.z)*100.;
            }
        }
        Part->UpdateMeshSection(0,Positions,Normals,{}, {},Tangents);
    }
    void Move(bw::Pose P,double Z,double Scale=1.,bool WharfGuest=false){
        if(auto* Part=Component.Get()){
            if(WharfGuest){
                Anchor=P;
                const int Guest=OutfitNumber-16;
                if(Guest>=0 && Guest<bw::visitors::count){
                    const auto& Place=bw::visitors::places[Guest];
                    PartnerEyes=bw::wardrobe::partnerEyes(Guest);
                    if(Place.seat!=bw::visitors::Seat::None){
                        Chair=MakeUnique<bw::visitors::Chair>(Place.look,Scale*BodyScale.Z,
                            Place.seat==bw::visitors::Seat::Quay,Guest);
                        Z-=Chair->drop*Scale*BodyScale.Z;
                    }
                    if(!HandProp.IsValid() && bw::visitors::carries(Place.activity)){
                        if(auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Quay.M_Quay"))){
                            HandProp=Attachment(Part,bw::visitors::prop(Guest),Fabric,true,2350.f);
                            HandProp->SetVisibility(Part->IsVisible());
                        }
                    }
                    if(Chair || HandProp.IsValid() || Place.activity==bw::visitors::Activity::Serve)Idle(0.,OutfitNumber,true);
                }
            }else if(!bw::patrons().empty()){
                Anchor=P;Facing=bw::presence::listener(P);
            }
            if(Probes){
                const auto Illumination=Probes->sample({P.x,P.y,Z+1.28*Scale*BodyScale.Z});
                FLinearColor Light(Illumination.x,Illumination.y,Illumination.z);
                // The deep counter recess falls between survey probes. Mix
                // in the opening's own skylight and a warm practical bounce
                // from the strip over the pass, leaving other guests alone.
                const int ServiceIndex=OutfitNumber-16;
                if(WharfGuest && ServiceIndex>=0 && ServiceIndex<bw::visitors::count &&
                   bw::visitors::places[ServiceIndex].activity==bw::visitors::Activity::Serve){
                    const auto Fill=Probes->sample({P.x+1.46,P.y,Z+1.49});
                    Light.R+=.39f*Fill.x+.098f;
                    Light.G+=.37f*Fill.y+.087f;
                    Light.B+=.34f*Fill.z+.069f;
                }
                if(!LastLight.Equals(Light,.002f)){
                    static const FName Parameter(TEXT("PortIrradiance"));
                    for(auto* Target:{Skin.Get(),Cornea.Get()})
                        if(Target)Target->SetVectorParameterValue(Parameter,Light);
                    LastLight=Light;
                }
            }
            // Retain the last mesh offset on frames that skip reskinning.
            const FRotator FacingRotation(0,P.yaw*bw::life::degrees,0);
            Part->SetWorldLocationAndRotation(FVector(P.x*100,P.y*100,Z*100)+FacingRotation.RotateVector(StrideCm*BodyScale),FacingRotation);
            if(Scale!=1.)Part->SetWorldScale3D(BodyScale*Scale);
        }
    }
    void Seat(const FTransform& Mount){
        if(auto* Part=Component.Get())Part->SetWorldTransform(FTransform(FQuat::Identity,StrideCm)*Mount);
    }
    void Show(bool ShowIt){
        if(auto* Part=Component.Get(); Part && Part->IsVisible()!=ShowIt) Part->SetVisibility(ShowIt,true);
    }
};
