#pragma once
#include "TireSpray.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

// A single world-space section per material. Reuse the topology and buffers
// until level unload. Dry cruising doesn't upload or draw particle geometry.
struct FBWRoadEffects {
    using Trace=bw::RoadTrace;
    Trace State;
    bw::TireSpray Spray;
    struct FBatch {
        UProceduralMeshComponent* Part=nullptr;
        TArray<FVector> P,N;
        TArray<FVector2D> UV;
        TArray<FColor> Colors;
        TArray<int32> Faces;
        bool Visible=false;
        void Init(AActor* Port,UMaterialInterface* Material,int Count,bool Lit=false){
            if(!Material)return;
            Part=NewObject<UProceduralMeshComponent>(Port);
            Part->SetupAttachment(Port->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetVisibility(false);
            Part->SetMaterial(0,Material);
            Part->RegisterComponent();
            P.Init(FVector::ZeroVector,Count);
            Colors.Init(FColor(0,0,0,0),Count);
            if(Lit){
                N.Init(FVector::UpVector,Count);
                UV.Init(FVector2D(.69,0.),Count);
            }
        }
        void Hide(){
            if(Visible){Part->SetVisibility(false);Visible=false;}
        }
        void Submit(int Used){
            if(!Used){Hide();return;}
            // Collapse unused triangles locally so they add neither visible
            // pixels nor distant points to the component bounds.
            for(int i=Used;i<P.Num();++i)P[i]=P[0];
            if(Part->GetNumSections())Part->UpdateMeshSection(0,P,N,{},Colors,{});
            else Part->CreateMeshSection(0,P,Faces,N,UV,Colors,{},false);
            if(!Visible){Part->SetVisibility(true);Visible=true;}
        }
    } Tracks,Fragments,Haze;
    static constexpr int Across=9,Sectors=8;
    FBWRoadEffects(AActor* Port,UMaterialInterface* Contact,UMaterialInterface* Finish){
        auto* Dust=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Dust.M_Dust"));
        Tracks.Init(Port,Dust?Dust:Contact,2*Across*Trace::maxStrips);
        for(int i=0;i<Tracks.P.Num();i+=2*Across)for(int j=0;j<Across-1;++j){
            int a=i+j,b=a+Across;
            Tracks.Faces.Append({a,a+1,b,b,a+1,b+1});
        }
        Fragments.Init(Port,Finish,12*Trace::maxChips,true);
        for(int i=0;i<Fragments.P.Num();i+=3)Fragments.Faces.Append({i,i+2,i+1});
        Haze.Init(Port,Dust,(1+Sectors*2)*(Trace::maxPuffs+bw::TireSpray::capacity));
        for(int i=0;i<Haze.P.Num();i+=1+Sectors*2)for(int j=0;j<Sectors;j++){
            const int a=i+1+j,b=i+1+(j+1)%Sectors;
            Haze.Faces.Append({i,b,a,a,b,b+Sectors,a,b+Sectors,a+Sectors});
        }
    }
    void Reset(){
        State=Trace{};
        Spray=bw::TireSpray{};
        Tracks.Hide();Fragments.Hide();Haze.Hide();
    }
    static FColor Tint(uint32 RGB,double Alpha=1.){
        return FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),uint8(bw::limit(255*Alpha+.5,0.,255.)));
    }
    void DrawTracks(){
        // Thorny edges make thin solid ribbons flicker in motion. Give the
        // shoulders a feathered profile and leave two shallow tread channels.
        constexpr double X[Across]={-1.,-.79,-.44,-.29,-.14,.17,.32,.74,1.};
        constexpr double A[Across]={0.,.84,1.,.53,.91,.97,.53,.91,0.};
        int k=0;
        for(int i=0;i<State.count;++i){
            const auto& s=State.strips[(State.tail+Trace::maxStrips-1-i)%Trace::maxStrips];
            const double fade=FMath::Min(1.,(Trace::maxStrips-i)/24.);
            for(const auto* row:{&s.from,&s.to}){
                for(int j=0;j<Across;++j){
                    auto p=row->at+row->side*X[j];
                    const double z=bw::groundHeight(p.x,p.y);
                    Tracks.P[k]=FVector(p.x*100,p.y*100,z*100+2.25);
                    // Ground-coloured residue is patchy across the tread.
                    // Keep the noise stationary even as the ring advances.
                    const double grit=row->soil>0.?row->soil*(.53+.39*std::sin(p.x*43.+p.y*57.)):0.;
                    const double alpha=row->opacity*A[j]*fade;
                    Tracks.Colors[k++]=FColor(uint8(86*grit),uint8(58*grit),uint8(36*grit),uint8(255*alpha));
                }
            }
        }
        Tracks.Submit(k);
    }
    void DrawFragments(){
        int k=0;
        for(const auto& a:State.chips)if(a.alive()){
            const double radius=100*a.radius*bw::limit((a.life-a.age)*4.,0.,1.);
            const FVector center(a.at.x*100,a.at.y*100,a.z*100);
            const FVector u(std::cos(a.angle),std::sin(a.angle),0.);
            const double roll=.72*a.angle;
            const FVector v(-u.Y*std::cos(roll),u.X*std::cos(roll),std::sin(roll));
            const auto w=FVector::CrossProduct(u,v);
            const FVector p=center+u*radius,q=center+(-.68*u+.72*v)*radius;
            const FVector r=center+(-.44*u-.69*v)*radius,t=center+w*(radius*.47);
            const auto tint=Tint(a.color);
            auto face=[&](FVector x,FVector y,FVector z){
                const FVector n=FVector::CrossProduct(y-x,z-x).GetSafeNormal();
                for(auto pt:{x,y,z}){
                    Fragments.P[k]=pt;
                    Fragments.N[k]=n;
                    Fragments.Colors[k++]=tint;
                }
            };
            face(p,r,q);face(p,q,t);face(q,r,t);face(r,p,t);
        }
        Fragments.Submit(k);
    }
    void DrawDust(const FQuat& View){
        if(!Haze.Part)return;
        const auto right=View.GetRightVector(),up=View.GetUpVector();
        int k=0;
        auto DrawPuff=[&](const Trace::Puff& a){
            const double f=a.age/a.life;
            const double strength=a.opacity*(1.-f)*(1.-f)*bw::limit(f*13.,0.,1.);
            if(strength<.003)return;
            const FVector center(a.at.x*100,a.at.y*100,a.z*100);
            const double size=a.radius*100*(.23+1.44*f);
            const auto side=(right*std::cos(a.angle)+up*std::sin(a.angle))*size;
            const auto lift=(up*std::cos(a.angle)-right*std::sin(a.angle))*(size*.74);
            Haze.P[k]=center;
            Haze.Colors[k++]=Tint(a.color,strength);
            for(int ring=0;ring<2;ring++){
                for(int j=0;j<Sectors;j++){
                    const double angle=2*bw::pi*j/Sectors;
                    const double scale=(ring?1.:.43)*(1.+.12*std::sin(3.*angle+a.angle));
                    Haze.P[k]=center+(side*std::cos(angle)+lift*std::sin(angle))*scale;
                    Haze.Colors[k++]=Tint(a.color,ring?0.:strength*.41);
                }
            }
        };
        for(const auto& a:State.puffs)if(a.alive())DrawPuff(a);
        for(const auto& a:Spray.drops)if(a.alive())DrawPuff(a);
        Haze.Submit(k);
    }
    void Refresh(const bw::Drive& Drive,const FQuat& View){
        if((Drive.demo && State.lastTime>=0) || Drive.time<State.lastTime)Reset();
        Spray.update(Drive);
        State.update(Drive);
        if(State.changed)DrawTracks();
        DrawFragments();
        DrawDust(View);
    }
};
