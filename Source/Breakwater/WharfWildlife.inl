// Part of the Wharf only. Rigid bones keep animation cost independent of
// triangle count and avoid rebuilding procedural meshes each frame.
struct FBWQuayBirds {
    using Part=UProceduralMeshComponent*;
    struct Flying {Part body=nullptr,arms[2]{},hands[2]{};};
    TArray<Part> Heads;
    TArray<Flying> Flock;
    FBWQuayBirds(AActor* Owner,UMaterialInterface* Surface){
        namespace G=bw::gulls;
        auto Child=[&](const bw::Mesh& Model,Part Parent,bw::V Pivot){
            auto* P=Upload(Owner,Model,Surface,0,true);
            P->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
            P->SetRelativeLocation(WorldPoint(Pivot));
            return P;
        };
        const auto Body=G::body(false),Head=G::head(),Air=G::body(true);
        int32 Index=0;
        for(auto Site:G::quay){
            auto* Parent=Upload(Owner,Body,Surface,0,true);
            Parent->SetWorldLocationAndRotation(WorldPoint({Site.x,Site.y,Site.z+bw::wharfGrade(Site.x,Site.y)}),
                FRotator(0,FMath::RadiansToDegrees(Site.yaw),0));
            Parent->SetWorldScale3D(FVector(.932+.023*(Index++%5)));
            Heads.Add(Child(Head,Parent,{.142,0,.362}));
        }
        for(size_t I=0;I<UE_ARRAY_COUNT(G::routes);I++){
            auto& Bird=Flock.AddDefaulted_GetRef();
            Bird.body=Upload(Owner,Air,Surface,0,true);
            for(int S:{-1,1}){
                const int Side=S>0;
                Bird.arms[Side]=Child(G::wing(S,false),Bird.body,G::shoulder(S));
                Bird.hands[Side]=Child(G::wing(S,true),Bird.arms[Side],G::wrist(S));
            }
        }
        Move(0.);
    }
    void Move(double Time){
        constexpr double Degrees=180./bw::pi;
        for(int I=0;I<Heads.Num();I++){
            const double T=Time*(.951+.081*(I%4))+I*7.921;
            // Quick gaze changes with pauses and occasional dips.
            const double Gaze=std::tanh(4.8*std::sin(T*1.56+std::sin(T*.61)));
            const double Search=std::pow(.5+.5*std::cos(T*.92),18.);
            Heads[I]->SetRelativeRotation(FRotator(3.*std::sin(T*2.37)-39.*Search,
                31.*Gaze+26.*std::sin(.48*T),5.*std::sin(1.52*T)));
        }
        for(int I=0;I<Flock.Num();I++){
            auto& Bird=Flock[I];
            const auto A=bw::gulls::flight(bw::gulls::routes[I],Time);
            Bird.body->SetWorldLocationAndRotation(WorldPoint(A.center),FRotator(A.pitch*Degrees,A.yaw*Degrees,A.bank*Degrees));
            for(int S:{-1,1}){
                const int Side=S>0;
                Bird.arms[Side]->SetRelativeRotation(FRotator(0,0,-S*A.arm*Degrees));
                Bird.hands[Side]->SetRelativeRotation(FRotator(0,0,-S*A.hand*Degrees));
            }
        }
    }
};
