#pragma once
#include "Rivals.h"

// One batched mesh for footprints and contact occlusion under movable props.
// All positions come from the simulation so the shading follows sliding objects.
struct FBWFootprints {
    UProceduralMeshComponent* Layer;
    TArray<FVector> Vertices;
    TArray<FColor> Colors;
    TArray<int32> Index;
    int FleetSize=0;
    static constexpr int Sectors=12;
    explicit FBWFootprints(AActor* Port,UMaterialInterface* Contact){
        Layer=NewObject<UProceduralMeshComponent>(Port);
        Layer->SetupAttachment(Port->GetRootComponent());
        Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Layer->SetCastShadow(false);
        Layer->SetMaterial(0,Contact);
        Layer->RegisterComponent();
    }
    void Spot(bw::Pose P,double Z,double Length,double Width,double Opacity,bool shoe=false){
        int32 K=Vertices.Num();
        Vertices.Emplace(P.x*100.,P.y*100.,Z*100.+1.35);
        Colors.Emplace(0,0,0,uint8(Opacity*255));
        const double C=std::cos(P.yaw),S=std::sin(P.yaw);
        for(int j=0;j<Sectors;++j){
            double angle=2*bw::pi*j/Sectors;
            double X=Length*std::cos(angle),Y=Width*std::sin(angle);
            // Taper the heel and keep a broader toe.
            if(shoe)Y*=.88+.18*std::cos(angle);
            Vertices.Emplace((P.x+X*C-Y*S)*100,(P.y+X*S+Y*C)*100,Z*100.+1.35);
            Colors.Emplace(0,0,0,0);
        }
        // A dark inner sole and a soft penumbra share the same batch.
        if(shoe)for(int j=0;j<Sectors;++j){
            const FVector Inner=Vertices[K]+(Vertices[K+1+j]-Vertices[K])*.48;
            Vertices.Add(Inner);
            Colors.Emplace(0,0,0,uint8(Opacity*202));
        }
        if(!Layer->GetNumSections())for(int j=0;j<Sectors;++j){
            const int32 A=K+1+j,B=K+1+(j+1)%Sectors;
            if(!shoe)Index.Append({K,B,A});
            else Index.Append({K,B+Sectors,A+Sectors,A+Sectors,B+Sectors,B,A+Sectors,B,A});
        }
    }
    // Batch all underbodies in one draw. Project each sample onto the
    // surface beneath it so a tire on a curb casts onto the raised paving.
    void Underbody(bw::Pose pose,bool player,bool wharf){
        const auto f=bw::physics::heading(pose),r=f.right(),center=bw::physics::at(pose);
        const bool flat=!wharf && std::abs(bw::lateral(pose.x,pose.y))<3.;
        const auto base=Vertices.Num();
        const bool create=!Layer->GetNumSections();
        for(int i=0;i<=18;i++)for(int j=0;j<=12;j++){
            const double x=(i-9.)/9.,y=(j-6.)/6.;
            const auto point=center+f*(.07+x*(player?2.55:2.65))+r*(y*1.24);
            const double z=flat?0.:wharf?bw::wharfGround(point.x,point.y):bw::groundHeight(point.x,point.y);
            const double edge=x*x*x*x+y*y*y*y;
            const double weight=.78*bw::limit((1.-edge)*1.2,0.,1.);
            Vertices.Emplace(point.x*100.,point.y*100.,z*100.+2.6);
            Colors.Emplace(0,0,0,uint8(weight*255.));
            if(create && i && j){
                const int32 b=base+i*13+j,a=b-13;
                Index.Append({a-1,b,b-1,a-1,a,b});
            }
        }
        for(int k=0;k<4;++k){
            const auto tire=bw::Drive::tirePatch(pose,k,wharf).center;
            Spot({tire.x,tire.y,pose.yaw},(wharf?bw::wharfGround(tire.x,tire.y):bw::groundHeight(tire.x,tire.y))+.01,.345,player?.237:.20,.76);
        }
    }
    void Refresh(const bw::Drive& Sim,const TArray<FVector>& Guests,const bw::PlayerGait& Driver){
        // The classic replay has a smaller cast. Rebuild the shared index
        // buffer only when switching populations, never during a car swap.
        if(FleetSize!=Sim.activeTraffic()){
            FleetSize=Sim.activeTraffic();
            Layer->ClearAllMeshSections();
            Index.Reset();
        }
        Vertices.Reset();Colors.Reset();
        Underbody(Sim.car,!Sim.vehicleId(0),Sim.wharf);
        for(int i=0;i<FleetSize;++i)Underbody(Sim.trafficPose(i),!Sim.vehicleId(i+1),Sim.wharf);
        const auto Eye=bw::physics::at(Sim.parked?Sim.driver:Sim.car);
        const int Walkers=Sim.fullDistrict()?bw::Drive::walkerTotal:bw::Drive::replayWalkers;
        for(int i=0;i<Walkers;i++){
            // Avoid a second IK pass for distant walkers. Keep the same
            // number of spots as a close pose for stable mesh topology.
            const auto Root=Sim.personPose(i);
            const auto Delta=bw::physics::at(Root)-Eye;
            if(Delta.dot(Delta)>45.*45.){
                const double Ground=Sim.personGround(i);
                Spot(Root,Ground,.43,.235,.48);
                if(bw::walkerLook(i)==3)Spot(Root,Ground,0.,0.,0.);
                for(int k=0;k<2;k++)Spot(Root,Ground,0.,0.,0.,true);
                continue;
            }
            const auto G=bw::personGait(Sim,i);
            const double fall=Sim.people[i].fall;
            Spot(G.root,G.ground,.54,.38,(Sim.wharf?.31:.17)+.50*fall*fall);
            // Keep the batch index count constant when the wrist lifts.
            if(bw::walkerLook(i)==3){
                const auto Hand=G.plant?bw::plantedPalm(G):bw::V(G.root.x,G.root.y,1.);
                const double Z=Sim.wharf?bw::wharfGround(Hand.x,Hand.y):bw::groundHeight(Hand.x,Hand.y);
                const double Weight=bw::limit(1.-(Hand.z-Z)/.18,0.,1.);
                Spot({Hand.x,Hand.y,G.root.yaw+bw::turn},Z,.18,.105,.78*Weight);
            }
            for(int k=0;k<2;k++){
                const auto Foot=bw::personFoot(G,k);
                bw::Pose Q{Foot.x,Foot.y,G.root.yaw};
                const double Z=G.ground;
                const double Lift=bw::limit((Foot.z-Z)*6.,0.,1.);
                Spot(Q,Z,.24+.10*Lift,.105+.066*Lift,.64*(1.-.89*Lift),true);
            }
        }
        // Fixed topology, including the dismounted motorist pool.
        for(int i=bw::Drive::walkerTotal;i<bw::Drive::maxPeople;i++){
            if(i>=Sim.peopleCount()){
                for(int k=0;k<2;k++)Spot({},0.,0.,0.,0.);
                continue;
            }
            const auto G=bw::personGait(Sim,i);
            for(int k=0;k<2;k++){
                const auto Sole=bw::personFoot(G,k);
                Spot({Sole.x,Sole.y,G.root.yaw},G.ground,.28,.13,.55);
            }
        }
        // Keep both shoe slots in the batch even while seated. The contact
        // follows the planted sole and fades on toe-off and in flight.
        for(const auto& Sole:Driver.soles){
            const auto P=Sole.anchor;
            const auto Z=bw::OnFoot::floorAt(P,Sim.wharf);
            const double Lift=bw::limit(Sole.lift*7.,0.,1.);
            Spot({P.x,P.y,Sole.yaw},Z,.255+.065*Lift,.123+.05*Lift,
                 Sim.parked?.64*(1.-Lift):0.,true);
        }
        for(const auto& G:Guests)Spot({G.X,G.Y,0},G.Z,.46,.46,Sim.wharf?.59:.49);
        if(Sim.wharf){
            // Streetcars can disappear for a race, so they cast no
            // permanent shadow into the road bake. Feather overlapping
            // patches just above the rail heads. Each samples its local
            // grade. Keep the contact layer's topology fixed in replay.
            const bool present=!Sim.race.active && !Sim.demo;
            auto underTram=[&](double x,double y,double yaw){
                for(int i=-4;i<=4;i++){
                    const double u=1.394*i;
                    const double px=x+std::cos(yaw)*u,py=y+std::sin(yaw)*u;
                    Spot({px,py,yaw},bw::wharfGrade(px,py)+.017,
                         std::abs(i)==4?1.66:2.32,1.61,present?.682:0.);
                }
            };
            underTram(bw::wharfPath::platform,bw::wharfPath::track,bw::pi);
            underTram(-149.6,85.,bw::turn);
        }
        for(int i=0;i<Sim.propCount;++i){
            const auto& O=Sim.props[i];
            auto P=O.pose;
            const double Tilt=std::sin(O.tilt);
            P.yaw+=O.fallAxis;
            if(O.halfHeight>0.){
                Spot(P,O.elevation,.42,.42+.25*Tilt,.64/(1.+9*O.lift));
                continue;
            }
            P.x-=.32*std::sin(P.yaw)*Tilt;
            P.y+=.32*std::cos(P.yaw)*Tilt;
            Spot(P,O.elevation,O.radius*1.48,O.radius*1.30+.33*Tilt,.64/(1.+9*O.lift));
        }
        if(!Layer->GetNumSections())Layer->CreateMeshSection(0,Vertices,Index,{}, {},Colors,{},false);
        else Layer->UpdateMeshSection(0,Vertices,{}, {},Colors,{});
    }
};

// Paint, glass, bumpers and lamps share rest coordinates. Only touch the
// render buffers on damage, lamp or occupancy transitions, including Reset.
struct FBWTraffic {
    struct FSurface {
        UProceduralMeshComponent* Part;
        TArray<bw::V> Rest,Normals;
    };
    TArray<FSurface> Parts;
    TArray<bw::RGB> LampGroups;
    TArray<FVector2D> LampUV;
    bool BrakeLit=false,HazardLit=false;
    bool Tall=false,Seated=true,Player=false;
    int32 SeatStart=0,WharfDriver=0;
    double Last[4]={};
    void Add(AActor* Car,const bw::Mesh& M,UMaterialInterface* Material,bool Gloss=false,double Emission=0.){
        check(!M.data.empty());
        FSurface& Surface=Parts.AddDefaulted_GetRef();
        Surface.Part=Upload(Car,M,Material,Emission);
        Surface.Rest.Reserve(int32(M.data.size()));
        if(Gloss){
            Surface.Normals.Reserve(int32(M.data.size()));
            for(const auto& V:M.data)Surface.Normals.Add(V.n);
        }
        for(const auto& V:M.data)Surface.Rest.Add(V.pos);
    }
    FBWTraffic(AActor* Car,int Style,bw::RGB Tint,UMaterialInterface* Mat,UMaterialInterface* Finish,UMaterialInterface* Glass,bool Taxi=false,bool Surf=false,int Racer=-1,int WharfIdentity=0){
        bw::Mesh Shell,Panes,Lights,Paint,Trim,Driver;
        Tall=Style==1;
        WharfDriver=Racer<0?WharfIdentity:0;
        if(Racer>=0)bw::racing::build(Racer,Shell,Panes,Lights,Driver);
        else if(WharfIdentity)
            bw::wharf::fleet::assemble(bw::wharf::fleet::moving(WharfIdentity),WharfIdentity,Tint,
                                       Shell,Panes,Lights,&Driver,Taxi,Surf);
        else bw::commuter(Style,Tint,Shell,Panes,Lights,&Driver,Taxi,Surf);
        for(const auto& V:Shell.data){
            bool Coated=V.rgb==Tint || V.rgb==0xb6c0c5 || V.rgb==0x58646f;
            (Coated?Paint:Trim).data.push_back(V);
        }
        SeatStart=int32(Trim.data.size());
        Trim.data.insert(Trim.data.end(),Driver.data.begin(),Driver.data.end());
        Add(Car,Paint,Finish,true);
        Add(Car,Trim,Mat);
        Add(Car,Panes,Glass,true);
        Add(Car,Lights,Mat,false,2.7);
        for(const auto& V:Lights.data)LampGroups.Add(V.rgb);
        Parts.Last().Part->SetCastShadow(false);
    }
    // Cache the alternate body on first use. The same four moving wheels
    // and suspension remain mounted on the physics identity in both modes.
    TSharedPtr<FBWTraffic> Rival;
    FBWTraffic& Select(int Racer){
        if(Racer>=0 && !Rival){
            auto* Shell=Parts[0].Part;
            Rival=MakeShared<FBWTraffic>(Shell->GetOwner(),0,bw::Drive::Race::lineup[Racer].tint,
                Parts[1].Part->GetMaterial(0),Shell->GetMaterial(0),Parts[2].Part->GetMaterial(0),false,false,Racer);
            for(auto& Surface:Rival->Parts)
                Surface.Part->AttachToComponent(Shell->GetAttachParent(),FAttachmentTransformRules::KeepRelativeTransform);
        }
        if(Rival){
            const bool Racing=Racer>=0;
            if(Parts[0].Part->IsVisible()==Racing || Rival->Parts[0].Part->IsVisible()!=Racing){
                for(auto& Surface:Parts)Surface.Part->SetVisibility(!Racing);
                for(auto& Surface:Rival->Parts)Surface.Part->SetVisibility(Racing);
            }
            if(Racing)return *Rival;
        }
        return *this;
    }
    int Revision=0;
    void Update(const double* D,const bw::PanelDamage& Map,bool Brake,bool Hazard,bool Occupied=true,bool IsPlayer=false){
        double Delta=0;
        for(int i=0;i<4;i++)Delta=FMath::Max(Delta,std::abs(Last[i]-D[i]));
        const bool Bent=Delta>=.005 || Map.revision!=Revision ||
            (Delta>0 && D[0]+D[1]+D[2]+D[3]==0.);
        Revision=Map.revision;
        const bool ChangeDriver=Occupied && IsPlayer!=Player;
        const bool ChangeSeat=ChangeDriver || Occupied!=Seated;
        const bool Switch=BrakeLit!=Brake || HazardLit!=Hazard || LampUV.IsEmpty() || Occupied!=Seated;
        if(!Bent && !Switch && !ChangeSeat)return;
        Seated=Occupied;
        if(Bent)FMemory::Memcpy(Last,D,sizeof(Last));
        if(Switch){
            BrakeLit=Brake;
            HazardLit=Hazard;
            LampUV.Reset(LampGroups.Num());
            for(auto Group:LampGroups)
                LampUV.Emplace(.73,bw::motorcoach::intensity(Group,Brake,Hazard,Occupied));
        }
        TArray<FVector> P,N;
        for(auto& Surface:Parts){
            const bool Lamps=&Surface==&Parts.Last();
            const bool Trim=&Surface==&Parts[1];
            if(!Bent && !(Lamps && Switch) && !(Trim && ChangeSeat))continue;
            TArray<FColor> Colors;
            if(Trim && ChangeDriver){
                Player=IsPlayer;
                const auto Figure=WharfDriver?bw::wharf::fleet::driverPortrait(Tall,WharfDriver,Player)
                                              :bw::motorcoach::occupant(Tall,Player);
                check(SeatStart+int32(Figure.data.size())==Surface.Rest.Num());
                const auto& Buffer=Surface.Part->GetProcMeshSection(0)->ProcVertexBuffer;
                Colors.Reserve(Buffer.Num());
                // Carry the replacement portrait's normals into the existing
                // section. Most trim updates can leave normals untouched.
                if(WharfDriver){
                    N.Reset(Buffer.Num());
                    for(int32 I=0;I<SeatStart;I++)N.Emplace(Buffer[I].Normal);
                    for(const auto& V:Figure.data)N.Emplace(V.n.x,V.n.y,V.n.z);
                }
                for(int32 I=0;I<SeatStart;I++)Colors.Add(Buffer[I].Color);
                for(const auto& V:Figure.data){
                    Surface.Rest[Colors.Num()]=V.pos;
                    const FColor Tint(uint8(V.rgb>>16),uint8(V.rgb>>8),uint8(V.rgb));
                    Colors.Add(FLinearColor::FromSRGBColor(Tint).ToFColor(false));
                }
            }
            P.Reset(Surface.Rest.Num());
            if(!(Trim && ChangeDriver && WharfDriver))N.Reset(Surface.Normals.Num());
            for(int32 I=0;I<Surface.Rest.Num();I++){
                // Collapse only the unoccupied figure. The trim, seats and
                // steering wheel retain their positions, even after a crash.
                if(Trim && !Seated && I>=SeatStart){P.Emplace(0.,0.,65.);continue;}
                const auto Rest=Surface.Rest[I];
                const auto Point=bw::crush(Rest,Last,&Map);
                P.Add(WorldPoint(Point));
                if(!Surface.Normals.IsEmpty()){
                    const auto Normal=bw::motorcoach::bentNormal(Rest,Surface.Normals[I],Point,Last,Map);
                    N.Emplace(Normal.x,Normal.y,Normal.z);
                }
            }
            if(Lamps)Surface.Part->UpdateMeshSection(0,P,{},LampUV,{},{});
            else Surface.Part->UpdateMeshSection(0,P,N,{},Colors,{});
        }
    }
};

namespace bw {
// A stamped metal frame, registration tabs, raised lettering and fasteners.
// Kept in the lighting mesh so everything follows the same rear crush field.
inline void registration(Mesh& m){
    constexpr RGB frame=0x17202a,silver=0x8e9598,ink=0x142e47,ceramic=0xd3d4c5;
    m.box({-2.236,0,.496},.094,.393,.191,frame);
    m.box({-2.285,0,.496},.009,.37,.171,silver);
    m.box({-2.292,0,.496},.007,.355,.156,ceramic);
    m.box({-2.298,0,.555},.004,.352,.029,0x08768a);
    m.box({-2.301,.14,.555},.004,.046,.021,0xf39936);
    for(int k:{-1,1})for(int j:{-1,1})
        m.pole({-2.296,k*.16,.493+j*.047},{-2.302,k*.16,.493+j*.047},.005,frame,6);
    for(int k=0;k<3;k++)port_arch::letter(m,{-2.3,-.119+k*.045,.481},{0,1,0},.066,"BAY"[k],ink);
    constexpr unsigned digits[]={0x5b,0x66,0x07};
    for(int i=0;i<3;i++)for(int q=0;q<7;q++)if(digits[i]&(1u<<q)){
        const bool bar=q==0||q==3||q==6;
        const double y=.034+i*.045+(bar?0.:(q==1||q==2?.014:-.014));
        const double z=.481+(bar?(q==0?.031:q==3?-.031:0.):(q==1||q==5?.0155:-.0155));
        m.box({-2.301,y,z},.004,bar?.032:.007,bar?.007:.032,ink);
    }
    m.pole({-2.297,0,.481},{-2.303,0,.481},.006,0xbd6339,8);
}
}
