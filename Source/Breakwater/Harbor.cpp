#include "Harbor.h"
#if WITH_EDITOR
#include "ReplayStill.h"
#endif
#if WITH_EDITOR
#include "InteractionRun.h"
#include "EncounterRun.h"
#include "Walkthrough.h"
#endif
#include "Street.h"
#include "RaceMarkings.h"
#include "Wharf.h"
#include "WharfGulls.h"
#include "WharfHorizon.h"
#include "WharfStar.h"
#include "WharfPCC.h"
#if WITH_EDITOR
#include "WharfTour.h"
#include "WharfReel.h"
#endif
#include "Life.h"
#include "RoadDetail.h"
#include "Runoff.h"
#include "StreetWear.h"
#include "FacadeDetail.h"
#include "VehicleFinish.h"
#include "AppleTV.h"
#include "Coachwork.h"
#include "SceneView.h"
#include "DynamicResolutionState.h"
#include "SceneUtils.h"
#include "HorizonSectors.h"
#include "StaticCorners.h"
#if PLATFORM_IOS
#include "DynamicRHI.h"
#endif
#include "HAL/IConsoleManager.h"
#include "PortObjects.h"
#include "PortLight.h"
#include "MotorSound.h"
#include "SkinnedCrowd.h"
#include "Reactions.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "HarborHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Modules/ModuleManager.h"
#include "InputCoreTypes.h"

#include "PhoneReplay.h"
#include "WetStreet.inl"
#include "WharfWindow.h"
#include "IOSLaunch.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FBreakwaterModule, Breakwater, "Breakwater");

AHarborMode::AHarborMode(){
    DefaultPawnClass=AHarborCar::StaticClass();
    HUDClass=AHarborOverlay::StaticClass();
}
AActor* AHarborMode::ChoosePlayerStart_Implementation(AController* Player){
    if(AActor* Found=Super::ChoosePlayerStart_Implementation(Player)) return Found;
    return GetWorld()->SpawnActor<APlayerStart>();
}

// Secondary UVs describe position along the road, direction of travel
// and a continuous survey grid shared by the road and its markings.
struct FStreetUV {
    TArray<FVector2D> Station,Forward,Bed;
    void Add(double S,double D,double Yaw){
        Station.Emplace(S/bw::runoff::spacing,D);
        Forward.Emplace(std::cos(Yaw),std::sin(Yaw));
        Bed.Emplace(S/bw::runoff::repeat,.5+D/13.);
    }
};

static UProceduralMeshComponent* Upload(AActor* OwnerActor,const bw::Mesh& Mesh,UMaterialInterface* Mat, double Radiance=0, bool Static=false){
    auto* Part=NewObject<UProceduralMeshComponent>(OwnerActor);
    Part->SetupAttachment(OwnerActor->GetRootComponent());
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetMobility(EComponentMobility::Movable);
    Part->RegisterComponent();
    TArray<FVector> Pos,Normals;
    TArray<int32> Index;
    TArray<FColor> Colors;
    TArray<FVector2D> Surface;
    const FName Finish=Mat?Mat->GetFName():NAME_None;
    const bool IsWharf=Mat && Finish.ToString().StartsWith(TEXT("M_Wharf"));
    const bool SFConcrete=Finish==TEXT("M_WharfFootway");
    const bool Sash=Finish==TEXT("M_WharfSash");
    const bool Facade=Finish==TEXT("M_WharfFacade");
    const bool EnamelFinish=Finish==TEXT("M_WharfMarinePaint");
    const bool Plumage=Finish==TEXT("M_WharfPlumage");
    const bool Metalwork=Finish==TEXT("M_WharfMetalwork");
    const bool Setts=Finish==TEXT("M_WharfRunoffSetts");
    const bool Concrete=SFConcrete || Finish==TEXT("M_Footway") || Finish==TEXT("M_Asphalt");
    const bool Drainage=FBWWetStreet::IsRunoff(Mat);
    FStreetUV ExtraUV;
    double FirstS=0.;
    const bool PaintMark=Drainage || Finish==TEXT("M_Roadbed") || Finish==TEXT("M_Tideway");
    const bool Path=Finish==TEXT("M_Portico") || Concrete;
    const bool Bark=Finish==TEXT("M_PalmBark");
    const bool Wood=Finish==TEXT("M_Timber");
    const bool Brick=Finish==TEXT("M_Brickwork");
    const bool Ballast=Finish==TEXT("M_Ballast");
    const bool Fabric=Finish==TEXT("M_Linen");
    const bool Stone=Facade || EnamelFinish || Fabric || Ballast || Path || Bark || Wood || Brick || Finish==TEXT("M_Stucco") || Finish==TEXT("M_Plaster");
    const double URepeat=Facade?7.41:EnamelFinish?2.5:SFConcrete?3.08:Fabric?.56:Ballast?1.85:Path?3.8:Bark?.82:Wood?2.35:Brick?4.8:4.2;
    const double VRepeat=Facade?6.73:EnamelFinish?2.5:SFConcrete?3.08:Fabric?.56:Ballast?1.85:Path?1.9:Bark?1.2:Wood?1.8:Brick?2.4:4.2;
    TArray<FProcMeshTangent> Tangent;
    const int32 Count=int32(Mesh.data.size());
    Pos.Reserve(Count);Normals.Reserve(Count);Index.Reserve(Count);Colors.Reserve(Count);Surface.Reserve(Count);
    // Mutable traffic parts require their original vertex order. The wet
    // road also has triangle-local UVs at the lap boundary.
    bw::StaticCorners Cache;
    const bool Compact=Static && !Drainage;
    const bool Studs=Finish==TEXT("M_WharfWarning");
    const bool Spray=Finish==TEXT("M_WharfPrints") || Finish==TEXT("M_WharfSteam") || Finish==TEXT("M_WharfCanopy") || Finish==TEXT("M_WharfType");
    const bool Frond=Spray || Finish==TEXT("M_Fronds") || Finish==TEXT("M_WharfFronds");
    for(const auto& V:Mesh.data){
        const int32 Corner=Compact?Cache.index(V):Pos.Num();
        Index.Add(Corner);
        if(Corner<Pos.Num())continue;
        Pos.Emplace(V.pos.x*100.,V.pos.y*100.,V.pos.z*100.);
        Normals.Emplace(V.n.x,V.n.y,V.n.z);
        const bool Glass=V.rgb==bw::glass || V.rgb==0x425963;
        const double Roughness=(V.rgb>>24)?double(V.rgb>>24)/255.:Glass?.105:V.rgb==0x427d8a?.16:V.rgb==bw::dark?.36:.73;
        const double Glow=V.rgb==0xf4c584?1.35:V.rgb==bw::red?3.2:V.rgb==0xfff5da?2.4:0.;
        const bool WrappedBark=Bark && (V.irradiance&0x80000000u);
        if(WrappedBark){
            Surface.Emplace(((V.irradiance>>16)&32767)/32767.,(V.irradiance&65535)/8191.);
            auto Circumference=FVector::CrossProduct(FVector::UpVector,Normals.Last()).GetSafeNormal();
            if(Circumference.IsNearlyZero())Circumference=FVector::ForwardVector;
            Tangent.Emplace(Circumference,true);
        }else if(Studs){
            Surface.Emplace(double(V.irradiance>>8),double(V.irradiance&255));
            Tangent.Emplace((V.rgb>>24)?FVector::RightVector:FVector::ForwardVector,false);
        }else if(Sash)Surface.Emplace(double((V.rgb>>24)&1),double((V.rgb>>25)&1));
        else if(Spray)Surface.Emplace((V.irradiance>>12)/4095.,(V.irradiance&4095)/4095.);
        else if(V.rgb==0x2d6873 && (Finish==TEXT("M_Tide") || Finish==TEXT("M_Swell") || Finish==TEXT("M_Breakers") || Finish==TEXT("M_Seas") || Finish==TEXT("M_WharfSeas"))) Surface.Emplace(V.pos.x/48.,V.pos.y/14.);
        else if(Drainage && IsWharf){
            // Select a single street for each triangle at a junction.
            const auto& A=Mesh.data[Pos.Num()-1-(Pos.Num()-1)%3];
            const double X=V.pos.x,Y=V.pos.y;
            const auto Ref=bw::wharfPath::reflection(A.pos.x,A.pos.y,std::abs(A.pos.x)<6. && A.pos.y>=3.59 && A.pos.y<=99.41);
            const bool Connector=Ref.index>=112.;
            const auto R=bw::wharfPath::reflection(X,Y,Connector);
            double U=R.index;
            if(!Connector)U=Ref.index+std::remainder(U-Ref.index,112.);
            // The atlas wrap runs through a paver row at x=86. Keep
            // road coordinates continuous while interpolating that row.
            if(!Connector && Ref.index>=108.)U-=112.;
            const double Scale=Setts?3.10:2.1;
            Surface.Emplace(X/Scale,Y/Scale);
            Tangent.Emplace(FVector(1.,0.,0.),false);
            ExtraUV.Station.Emplace(U,R.across);
            ExtraUV.Forward.Emplace(std::cos(R.yaw),std::sin(R.yaw));
            ExtraUV.Bed.Emplace(U/7.,.5+R.across/13.);
        }else if(PaintMark){
            const auto Sample=bw::road::sample(0.,0.,{V.pos.x,V.pos.y,0.});
            Surface.Emplace(Sample.u,Sample.v);
            if(Drainage){
                const double S=bw::runoff::station(V.pos.x,V.pos.y);
                if(Pos.Num()%3==1)FirstS=S;
                ExtraUV.Add(bw::runoff::unwrap(S,FirstS),bw::lateral(V.pos.x,V.pos.y),bw::route(S).yaw);
            }
        }else if(Plumage){
            // Object-space projection follows the rotating head and wing
            // bones. The vanes lie along the back and down the breast.
            const FVector U(.236,.935,-.266),D(-.754,0.,-.657);
            const FVector N=Normals.Last();
            FVector X=(U-N*N.Dot(U)).GetSafeNormal();
            if(X.IsNearlyZero())X=(D-N*N.Dot(D)).GetSafeNormal();
            Tangent.Emplace(X,FVector::CrossProduct(N,X).Dot(D)<0.);
            Surface.Emplace(Pos.Last().Dot(U)/23.,Pos.Last().Dot(D)/24.);
        }else if(Metalwork){
            // A continuous oblique projection keeps the mill scale small
            // and avoids changing the projected axis midway around a rim.
            const FVector U(.864,-.503,.021),D(-.27,-.5,-.821);
            const FVector N=Normals.Last();
            FVector X=(U-N*N.Dot(U)).GetSafeNormal();
            if(X.IsNearlyZero())X=(D-N*N.Dot(D)).GetSafeNormal();
            Tangent.Emplace(X,FVector::CrossProduct(N,X).Dot(D)<0.);
            Surface.Emplace(Pos.Last().Dot(U)/67.,Pos.Last().Dot(D)/67.);
        }else if(Stone){
            const FVector N=Normals.Last();
            const bool Flat=FMath::Abs(N.Z)>.63;
            const FVector Axis=Flat?FVector::ForwardVector:(FMath::Abs(N.X)>.7?FVector::RightVector:FVector::ForwardVector);
            const FVector Down=Flat?FVector::RightVector:-FVector::UpVector;
            const FVector X=(Axis-N*N.Dot(Axis)).GetSafeNormal();
            Tangent.Emplace(X,FVector::CrossProduct(N,X).Dot(Down)<0.);
            const auto& P=Pos.Last();
            const double U=P.Dot(Axis)/(100.*URepeat),VCoord=P.Dot(Down)/(100.*VRepeat);
            if(SFConcrete)Surface.Emplace(U,VCoord);
            else if(Concrete)Surface.Emplace(.89*U+.32*VCoord,.89*VCoord-.32*U);
            else if(Ballast)Surface.Emplace(U+.16*std::sin(VCoord*.92+U*.38),VCoord+.13*std::sin(U*1.32-VCoord*.59));
            else Surface.Emplace(U,VCoord);
        }else Surface.Emplace(Roughness,FMath::Max(Glow,Radiance));
        auto Linear=FLinearColor::FromSRGBColor(FColor(uint8(V.rgb>>16),uint8(V.rgb>>8),uint8(V.rgb)));
        const auto Illumination=(Studs || Spray || WrappedBark)?0xffffffu:V.irradiance;
        const float Unit=bw::irradianceScale(Illumination);
        Linear.R*=uint8(Illumination>>16)*Unit;
        Linear.G*=uint8(Illumination>>8)*Unit;
        Linear.B*=uint8(Illumination)*Unit;
        if(PaintMark){
            // Match the aggregate underneath the road paint, retaining
            // the worn edge shape while breaking up the flat white fill.
            Linear*=.86f;
            Linear.A=(V.rgb>>24)?float(V.rgb>>24)/255.f:.435f;
        }
        if(Concrete){
            // A dark, damp margin along the curb and salt collected by the
            // railings. M_Asphalt takes its roughness offset in vertex alpha.
            const double D=SFConcrete?bw::wharfCurb(V.pos.x,V.pos.y):FMath::Abs(bw::lateral(V.pos.x,V.pos.y));
            const double Stain=bw::road::mottling(.69*V.pos.x,.69*V.pos.y);
            const double Edge=SFConcrete?1.-bw::road::smooth(FMath::Max(0.,D)/1.08):bw::road::smooth((FMath::Abs(D-7.69)-.68)/.75);
            const double Moisture=Edge*(.15+.81*Stain);
            Linear*=float(.98-.45*Moisture);
            if(SFConcrete)Linear*=float(.8+.22*Stain);
            Linear.A=float(.67-.29*Moisture);
        }
        if(EnamelFinish || Metalwork)Linear.A=Roughness;
        if(Sash)Linear.A=float((V.rgb>>26)&31)/31.f;
        if(Facade)Linear.A=float(FMath::Clamp((V.pos.z-bw::wharfGrade(V.pos.x,V.pos.y))/26.,0.,1.));
        if(Frond)Linear.A=float(V.rgb>>24)/255.f;
        Colors.Add(Linear.ToFColor(false));
    }
    for(int32 i=0;i<Index.Num();i+=3)Swap(Index[i+1],Index[i+2]);
    Part->CreateMeshSection(0,Pos,Index,Normals,Surface,ExtraUV.Station,ExtraUV.Forward,ExtraUV.Bed,Colors,Tangent,false);
    if(Mat) Part->SetMaterial(0,Mat);
    return Part;
}

static FVector WorldPoint(bw::V P){return FVector(P.x*100.,P.y*100.,P.z*100.);}

#include "WharfWildlife.inl"
#include "Crash.h"
#include "Details.h"
static FLinearColor ReflectionFrame(bw::Pose Pose,bool Wharf){
    if(Wharf){
        const auto Frame=bw::wharfPath::reflection(Pose);
        return FLinearColor(Frame.index,Frame.across,std::cos(Frame.yaw),std::sin(Frame.yaw));
    }
    const double S=bw::runoff::station(Pose.x,Pose.y);
    const auto Yaw=bw::route(S).yaw;
    return FLinearColor(S/bw::runoff::spacing,bw::lateral(Pose.x,Pose.y),std::cos(Yaw),std::sin(Yaw));
}
#include "Cockpit.inl"
#include "RoadEffects.h"
#include "WaterContact.h"

// Split by the centroid of each triangle so the opposite side of the island
// does not have to be rendered every time the camera turns.
static void District(AActor* Port,const bw::Mesh& Mesh,UMaterialInterface* Mat,double Glow=0){
    bw::Mesh Blocks[12];
    for(size_t i=0;i<Mesh.data.size();i+=3){
        const bw::V Mid=(Mesh.data[i].pos+Mesh.data[i+1].pos+Mesh.data[i+2].pos)*(1./3.);
        const int Tile=FMath::Clamp(int((Mid.x+60)/60),0,3)+(Mid.y<-70?0:Mid.y<-25?4:8);
        auto& Out=Blocks[Tile].data;
        Out.insert(Out.end(),Mesh.data.begin()+i,Mesh.data.begin()+i+3);
    }
    for(auto& Tile:Blocks){
        if(!Tile.data.empty()) Upload(Port,Tile,Mat,Glow,true)->SetCastShadow(Glow<.1);
    }
}

// Mobile sky with a full panoramic texture. An explicit duplicated seam prevents
// triangles near the western meridian from sampling across the whole texture.
static void Dusk(AActor* Port, UMaterialInterface* Sky,bool SF){
    auto* Dome=NewObject<UProceduralMeshComponent>(Port);
    Dome->SetupAttachment(Port->GetRootComponent());
    Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Dome->SetCastShadow(false);
    Dome->RegisterComponent();
    TArray<FVector> Pos;
    TArray<FVector2D> UV,Photo;
    TArray<int32> Indices;
    constexpr int N=128,M=40;
    for(int j=0;j<=M;++j)for(int i=0;i<=N;++i){
        const double U=double(i)/N, V=double(j)/M;
        const double A=(U-.5)*2*bw::pi,E=(1.-V)*(bw::turn+.2)-.2;
        Pos.Add(FVector(6000,-5000,0)+FVector(FMath::Cos(E)*FMath::Cos(A),FMath::Cos(E)*FMath::Sin(A),FMath::Sin(E))*(SF?2400000.:320000.));
        UV.Emplace(U,V);
        Photo.Emplace(U+.033,.5-E/bw::pi);
        const int K=j*(N+1)+i;
        if(i && j) Indices.Append({K-N-2,K-1,K,K-N-2,K,K-N-1});
    }
    Dome->CreateMeshSection(0,Pos,Indices,{},UV,Photo,{}, {},{}, {},false);
    Dome->SetMaterial(0,Sky);
}

// Give the renderer eight bounded sections to cull instead of submitting
// the far side of the loop. Shared rows sample identical UV and wear data.
static void BuildRoad(AActor* Port, UMaterialInterface* Asphalt){
    const bool Drainage=FBWWetStreet::IsRunoff(Asphalt);
    constexpr int Rows=bw::road::rows, Span=bw::road::span, Columns=bw::road::columns;
    for(int Start=0;Start<Rows;Start+=Span){
        auto* Road=NewObject<UProceduralMeshComponent>(Port);
        Road->SetupAttachment(Port->GetRootComponent());
        Road->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Road->SetCastShadow(false);
        Road->RegisterComponent();
        TArray<FVector> Pos,Normals;
        TArray<FVector2D> UV;
        TArray<FColor> Colors;
        TArray<int32> Triangles;
        Pos.Reserve((Span+1)*Columns);
        Normals.Reserve((Span+1)*Columns);
        FStreetUV ExtraUV;
        UV.Reserve((Span+1)*Columns);
        Colors.Reserve((Span+1)*Columns);
        Triangles.Reserve(Span*(Columns-1)*6);
        for(int i=0;i<=Span;i++){
            const double s=bw::length*(Start+i)/Rows;
            for(int j=0;j<Columns;j++){
                const double d=bw::road::offset(j);
                auto P=bw::route(s,d);
                Pos.Emplace(100.*P.x,100.*P.y,0.);
                Normals.Emplace(0.,0.,1.);
                const auto Sample=bw::road::sample(s,d,P);
                UV.Emplace(Sample.u,Sample.v);
                if(Drainage)ExtraUV.Add(s,d,P.yaw);
                Colors.Emplace(Sample.r,Sample.g,Sample.b,Sample.roughness);
                if(i && j){
                    const int32 B=i*Columns+j,A=B-Columns;
                    Triangles.Append({A-1,B,B-1,A-1,A,B});
                }
            }
        }
        Road->CreateMeshSection(0,Pos,Triangles,Normals,UV,ExtraUV.Station,ExtraUV.Forward,ExtraUV.Bed,Colors,TArray<FProcMeshTangent>(),false);
        Road->SetMaterial(0,Asphalt);
    }
}

static UStaticMeshComponent* Mount(AActor* OwnerActor, UStaticMesh* Mesh, FVector Offset){
    auto* Part=NewObject<UStaticMeshComponent>(OwnerActor);
    Part->SetupAttachment(OwnerActor->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeLocation(Offset);
    Part->RegisterComponent();
    return Part;
}

AHarborCar::AHarborCar(){
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Chassis")));
    Follow=CreateDefaultSubobject<UCameraComponent>(TEXT("Chase"));
    Follow->SetupAttachment(GetRootComponent());
    Follow->SetRelativeLocation(FVector(-742,0,244));
    Follow->SetRelativeRotation(FRotator(-8,0,0));
    Follow->FieldOfView=72;
    auto& Post=Follow->PostProcessSettings;
    Post.bOverride_BloomIntensity=true;
    Post.BloomIntensity=.255f;
    Post.bOverride_BloomThreshold=true;
    Post.BloomThreshold=.90f;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0.f;
    Post.bOverride_MotionBlurMax=true;
    Post.MotionBlurMax=1.65f;
    Post.bOverride_MotionBlurTargetFPS=true;
    Post.MotionBlurTargetFPS=30;
    Post.bOverride_ColorGainShadows=true;
    Post.ColorGainShadows=FVector4(.972f,.997f,1.034f,1.f);
    Post.bOverride_ColorGainHighlights=true;
    Post.ColorGainHighlights=FVector4(1.028f,1.003f,.973f,1.f);
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=-.24f;
    Post.bOverride_VignetteIntensity=true;
    Post.VignetteIntensity=.135f;
    Post.bOverride_ColorSaturation=true;
    Post.ColorSaturation=FVector4(1.f,1.f,1.f,.978f);
    Post.bOverride_ColorContrast=true;
    Post.ColorContrast=FVector4(1.f,1.f,1.f,1.014f);
    // Keep skin and wet highlights neutral. Warmth comes from the
    // directional key and the cool/warm hemispheres of the sky capture.
    Post.bOverride_ScreenSpaceReflectionQuality=true;
    Post.ScreenSpaceReflectionQuality=52.f;
#if PLATFORM_MAC || PLATFORM_IOS
    Post.bOverride_AmbientOcclusionRadius=true;
    Post.AmbientOcclusionRadius=82.f;
    Post.bOverride_AmbientOcclusionIntensity=true;
    Post.AmbientOcclusionIntensity=.74f;
    Post.bOverride_AmbientOcclusionQuality=true;
    Post.AmbientOcclusionQuality=54.f;
    Post.bOverride_AmbientOcclusionRadiusInWS=true;
    Post.AmbientOcclusionRadiusInWS=true;
#endif
#if PLATFORM_MAC
    Post.bOverride_DepthOfFieldFstop=true;
    Post.DepthOfFieldFstop=5.6f;
    Post.bOverride_DepthOfFieldSensorWidth=true;
    Post.DepthOfFieldSensorWidth=36.f;
    Post.bOverride_DepthOfFieldFocalDistance=true;
#endif
}
void AHarborCar::ApplyQuality(){
#if PLATFORM_IOS
    extern void BWSetFrameRate(int);
    BWSetFrameRate(Quality.fps());
    auto Set=[](const TCHAR* Name,int Value){
        if(auto* C=IConsoleManager::Get().FindConsoleVariable(Name))
            C->Set(Value,ECVF_SetByCode);
    };
    Set(TEXT("t.MaxFPS"),Quality.fps());
    Set(TEXT("r.ScreenPercentage"),Quality.scale);
    // The base iOS scalability tier can override the project AA selection.
    Set(TEXT("r.Mobile.AntiAliasing"),2);
    Set(TEXT("r.TemporalAA.Quality"),2);
    Set(TEXT("r.Shadow.CSM.MaxCascades"),Quality.fast?2:3);
    Set(TEXT("r.SSR.Quality"),Quality.fast?0:2);
    Set(TEXT("r.AmbientOcclusionLevels"),Quality.fast?0:1);
    Follow->PostProcessSettings.AmbientOcclusionIntensity=Quality.fast?0.f:.58f;
    Follow->PostProcessSettings.ScreenSpaceReflectionQuality=Quality.fast?0.f:42.f;
    UE_LOG(LogTemp,Display,TEXT("Breakwater target %d fps at %d percent"),Quality.fps(),Quality.scale);
#endif
}
void AHarborCar::BeginPlay(){
    Super::BeginPlay();
    bool UseOriginal=FParse::Param(FCommandLine::Get(),TEXT("OriginalHarbor"));
#if WITH_EDITOR
    // Legacy inspection markers describe views in the original Harbor.
    for(const TCHAR* Marker:{TEXT("CaptureOnce"),TEXT("EncounterOnce"),TEXT("WalkOnce"),TEXT("TimedDriveOnce")})
        UseOriginal|=GIsEditor && IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/Marker));
    WharfTour=!UseOriginal && FParse::Param(FCommandLine::Get(),TEXT("WharfTour"));
    WharfLoop=WharfTour && FParse::Param(FCommandLine::Get(),TEXT("WharfLoop"));
    WharfReel=WharfTour && !WharfLoop && FParse::Param(FCommandLine::Get(),TEXT("WharfReel"));
    WharfBitmap=WharfTour && FParse::Param(FCommandLine::Get(),TEXT("WharfBitmap"));
    WharfFilm=WharfTour && FParse::Param(FCommandLine::Get(),TEXT("WharfFilm"));
    if(WharfTour){
        FParse::Value(FCommandLine::Get(),TEXT("WharfFirst="),WharfFirst);
        FParse::Value(FCommandLine::Get(),TEXT("WharfEnd="),WharfEnd);
        // Use the same fresh run directory for PCM and frames. Long
        // takes can live on an external volume without copying via Saved.
        TourFolder=FPlatformMisc::GetEnvironmentVariable(TEXT("BREAKWATER_TOUR_DIRECTORY"));
        if(TourFolder.IsEmpty() || FPaths::IsRelative(TourFolder))
            TourFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("WharfTour"));
        IFileManager::Get().MakeDirectory(*TourFolder,true);
    }
    WharfReview=!WharfTour && !UseOriginal && FParse::Param(FCommandLine::Get(),TEXT("WharfReview"));
#endif
    const bool Wharf=!UseOriginal;
    Drive.wharf=Probes.wharf=SunMap.wharf=Wharf;
    FirstPerson=Wharf && FParse::Param(FCommandLine::Get(),TEXT("WharfEyes"));
    if(Wharf){
        // The afternoon bay sky already supplies blue in open shade.
        // Keep neutral stone distinct from blue glass and the tram rails.
        auto& Grade=Follow->PostProcessSettings;
        Grade.ColorGainShadows=FVector4(1.082f,1.019f,.949f,1.f);
        Grade.ColorGainHighlights=FVector4(1.009f,1.004f,.998f,1.f);
        Grade.ColorSaturation=FVector4(1.f,.993f,.975f,.984f);
        Grade.ColorContrast=FVector4(1.f,1.f,1.f,1.059f);
        Grade.VignetteIntensity=.221f;
        // Keep the shoulder of sunlit cream paint distinct from clear sky.
        Grade.bOverride_FilmShoulder=true;
        Grade.FilmShoulder=.273f;
        Grade.bOverride_FilmToe=true;
        Grade.FilmToe=.513f;
        Grade.bOverride_FilmSlope=true;
        Grade.FilmSlope=.865f;
        Grade.BloomThreshold=1.093f;
    }
    Drive.reset();
    ChaseYaw=Drive.car.yaw*180./bw::pi;
    UE_LOG(LogTemp,Display,TEXT("Breakwater district %s"),Wharf?TEXT("Wharf"):TEXT("Harbor"));
#if PLATFORM_IOS
    if(FParse::Param(FCommandLine::Get(),TEXT("Performance")))Quality.toggle();
    ApplyQuality();
#endif
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Quay.M_Quay"));
    auto* Asphalt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Asphalt.M_Asphalt"));
    if(!Mat) Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Harbor.M_Harbor"));
    auto* Port=GetWorld()->SpawnActor<AActor>();
    DistrictActor=Port;
    auto* Anchor=NewObject<USceneComponent>(Port);
    Port->SetRootComponent(Anchor);
    Anchor->RegisterComponent();
    auto* Tide=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Tide.M_Tide"));
    auto* Masonry=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Plaster.M_Plaster"));
    auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Glazing.M_Glazing"));
    auto* Sunset=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Twilight.M_Twilight"));
    auto Scanned=[](const TCHAR* Key,UMaterialInterface* Fallback){
        const auto Asset=FString::Printf(TEXT("/Game/Materials/Surfaces/M_%s.M_%s"),Key,Key);
        auto* Scan=LoadObject<UMaterialInterface>(nullptr,*Asset);
        return Scan?Scan:Fallback;
    };
    if(!Masonry)Masonry=Mat;
    Masonry=Scanned(TEXT("Stucco"),Masonry);
    Tide=Scanned(TEXT("Breakers"),Scanned(TEXT("Swell"),Tide));
    Tide=Scanned(Wharf?TEXT("WharfSeas"):TEXT("Seas"),Tide);
    Sunset=Scanned(Wharf?TEXT("WharfCoastalSky"):TEXT("CoastalSky"),Sunset);
    Asphalt=Scanned(TEXT("Tideway"),Scanned(TEXT("Roadbed"),Scanned(TEXT("Tar"),Asphalt)));
    Asphalt=Scanned(TEXT("Runoff"),Asphalt);
    if(auto* Live=Scanned(Wharf?TEXT("WharfRunoffLive"):TEXT("RunoffLive"),nullptr)){
        WetStreet=FBWWetStreet::Bind(Port,Live);
        if(WetStreet)Asphalt=WetStreet;
    }
    Glass=Scanned(Wharf?TEXT("WharfShopfront"):TEXT("Shopfront"),Glass);
    auto* AutoGlass=Scanned(Wharf?TEXT("WharfSmokeFilm"):TEXT("SmokeFilm"),Glass);
    auto* Enamel=Scanned(Wharf?TEXT("WharfLacquer"):TEXT("Enamel"),Mat);
    auto* Foliage=Scanned(TEXT("Fronds"),Scanned(TEXT("Fan"),Mat));
    {
        TArray<uint8> Field;
        const auto Path=FPaths::ProjectContentDir()/(Wharf?TEXT("Lighting/WharfActors.bwp"):TEXT("Lighting/Actors.bwp"));
        if(FFileHelper::LoadFileToArray(Field,*Path) && Probes.load(Field.GetData(),Field.Num())){
            UE_LOG(LogTemp,Display,TEXT("Breakwater loaded %d light probes"),bw::LightProbes::cells);
        }else{ UE_LOG(LogTemp,Warning,TEXT("Breakwater light probe bake missing or damaged")); }
    }
    {
        TArray<uint8> Depth;
        const auto Path=FPaths::ProjectContentDir()/(Wharf?TEXT("Lighting/WharfSunset.bws"):TEXT("Lighting/Sunset.bws"));
        if(FFileHelper::LoadFileToArray(Depth,*Path) && SunMap.load(Depth.GetData(),Depth.Num())){
            UE_LOG(LogTemp,Display,TEXT("Breakwater solar visibility loaded"));
        }else{UE_LOG(LogTemp,Warning,TEXT("Breakwater missing solar visibility, glare disabled"));}
    }
    int LightLayers=0;
    auto Shade=[&](bw::Mesh& Mesh,const TCHAR* File){
        TArray<uint8> Data;
        const FString Path=FPaths::ProjectContentDir()/TEXT("Lighting")/(FString(File)+TEXT(".bwl"));
        if(FFileHelper::LoadFileToArray(Data,*Path) && bw::applyLighting(Mesh,Data.GetData(),Data.Num()))++LightLayers;
        else UE_LOG(LogTemp,Warning,TEXT("Breakwater lighting needs rebuild for %s"),File);
    };
    auto* Stone=Scanned(TEXT("Portico"),Masonry);
    auto* Wood=Scanned(TEXT("Timber"),Masonry);
    auto* Brick=Scanned(TEXT("Brickwork"),Masonry);
    auto* Bark=Scanned(TEXT("PalmBark"),Masonry);
    if(!Glass)Glass=Mat;
    if(Sunset)Dusk(Port,Sunset,Wharf);
    auto* ConcreteFinish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Asphalt.M_Asphalt"));
    ConcreteFinish=Scanned(TEXT("Footway"),ConcreteFinish?ConcreteFinish:Stone);
    auto Link=[](USceneComponent* Child,USceneComponent* Parent){
        Child->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
    };
    bw::patrons().clear();
    if(Wharf){
        #include "WharfWorld.inl"
        QuayBirds=MakeShared<FBWQuayBirds>(Port,Scanned(TEXT("WharfPlumage"),Mat));
    }else{
    auto FinishBlocks=[&](const bw::Mesh& Original,bool Buildings){
        bw::Mesh Tiles,Boards,Lofts,Other,Textiles;
        for(size_t i=0;i<Original.data.size();i+=3){
            auto* Target=&Other;
            const auto Hue=Original.data[i].rgb;
            if(!Buildings && (Hue==bw::joint || Hue==0xa49886 ||
                std::find(std::begin(bw::pours),std::end(bw::pours),Hue)!=std::end(bw::pours)))Target=&Tiles;
            switch(Hue){
            case 0xbac0ba:case 0x978e7e:case 0xd1c8b3:case 0xbdb3a0:Target=&Tiles;break;
            case 0xb57f64:case 0xb7785b:case 0x936458:case 0xbd8b6f:Target=&Lofts;break;
            case 0xe1ab72:case 0xc0d2c8:case 0xeec497:case 0xc9c3b6:case 0xdeaf84:case 0xbfd2cc:
            case 0xf3b07b:case 0x95b8ae:case 0x905641:case 0x906447:case 0x815739:case 0x563b34:
            case 0x967861:case 0x80523a:case 0x976447:Target=&Boards;break;
            }
            if(Buildings && bw::port_arch::isTextile(Hue))Target=&Textiles;
            Target->data.insert(Target->data.end(),Original.data.begin()+i,Original.data.begin()+i+3);
        }
        District(Port,Tiles,Buildings?Stone:ConcreteFinish);
        if(!Textiles.data.empty())District(Port,Textiles,Scanned(TEXT("Linen"),Mat));
        District(Port,Boards,Wood);
        District(Port,Lofts,Brick);
        District(Port,Other,Buildings?Masonry:Mat);
    };
    {
        bw::Mesh Stems,Leaves;
        auto Ground=bw::street(!Asphalt,false,&Stems,&Leaves);
        Shade(Ground,TEXT("Island"));Shade(Stems,TEXT("Stems"));Shade(Leaves,TEXT("Leaves"));
        FinishBlocks(Ground,false);
        District(Port,Stems,Bark);
        District(Port,Leaves,Foliage,.088);
    }
    {
        bw::Mesh Solid,Emissive,Windows;
        bw::Mesh PaintLines,Ballast,Hardware,RoomGlass;
        bw::buildBlock(Solid,Emissive,Windows,Ballast,&RoomGlass);
        bw::facadeDetail(Hardware,Emissive,Windows);
        Shade(Solid,TEXT("Blocks"));Shade(Windows,TEXT("Windows"));
        Shade(Hardware,TEXT("Hardware"));
        District(Port,Hardware,Mat);
        // These panes are transmissive. Keep them out of the opaque shadow
        // casters, including the baker, so sunlight reaches the furniture.
        if(auto* Clear=Scanned(TEXT("ApartmentGlass"),nullptr)){
            Upload(Port,RoomGlass,Clear,0,true)->SetCastShadow(false);
            UE_LOG(LogTemp,Display,TEXT("Breakwater apartment glass %d triangles"),int(RoomGlass.data.size()/3));
        }
        bw::markings(PaintLines);
        bw::Mesh Castings;
        bw::streetWear(PaintLines,Castings);
        District(Port,Castings,Mat);
        District(Port,PaintLines,Asphalt && (FBWWetStreet::IsRunoff(Asphalt) || Asphalt->GetFName()==TEXT("M_Roadbed") || Asphalt->GetFName()==TEXT("M_Tideway"))?Asphalt:Mat);
        Upload(Port,Ballast,Scanned(TEXT("Ballast"),Stone));
        #include "Riprap.inl"
        FinishBlocks(Solid,true);
        District(Port,Windows,Glass);
        District(Port,Emissive,Mat,3.55);
        UE_LOG(LogTemp,Display,TEXT("Breakwater district %d triangles, sky %d, glass %d, masonry %d"),
            int((Solid.data.size()+Emissive.data.size()+Windows.data.size())/3),Sunset!=nullptr,Glass!=Mat,Masonry!=Mat);
    }

    {
        bw::registerStreet(Drive);
        for(const auto& Item:bw::streetObjects()){
            bw::Mesh Model,Glow;
            bw::streetObject(Item.kind,Model,Glow,Objects.Num());
            auto* Pivot=Upload(Port,Model,Mat);
            if(!Glow.data.empty())Link(Upload(Port,Glow,Mat,2.),Pivot);
            Objects.Add(Pivot);
        }
        for(int i=0;i<bw::sailCount;i++){
            bw::Mesh Hull,Glow,Panes;
            bw::sailboat(i,Hull,Glow,Panes);
            auto* Pivot=Upload(Port,Hull,Mat);
            if(!Glow.data.empty())Link(Upload(Port,Glow,Mat,2.8),Pivot);
            if(!Panes.data.empty())Link(Upload(Port,Panes,Glass),Pivot);
            Boats.Add(Pivot);
        }
        bw::Mesh Rim,Lamps;
        bw::wheelFrame(Rim,Lamps);
        Rotor=Upload(Port,Rim,Mat);
        Link(Upload(Port,Lamps,Mat,4.),Rotor);
        static_assert(bw::gondolaCount==24);
        for(int i=0;i<bw::gondolaCount;++i){
            bw::Mesh Shell,Strip,Windows;
            bw::gondola(i,Shell,Strip,Windows);
            Pods[i]=Upload(Port,Shell,Mat);
            if(!Strip.data.empty())Link(Upload(Port,Strip,Mat,3.),Pods[i]);
            if(!Windows.data.empty())Link(Upload(Port,Windows,Glass),Pods[i]);
        }
    }
    {
        bw::Mesh Mass,Points,Glasswork;
        bw::buildHorizon(Mass,Points,Glasswork);
        Shade(Mass,TEXT("Coast"));Shade(Glasswork,TEXT("Bays"));
        UE_LOG(LogTemp,Display,TEXT("Breakwater illumination %d/8 layers, %d horizon triangles"),
            LightLayers,int((Mass.data.size()+Points.data.size()+Glasswork.data.size())/3));
        for(const auto& Tile:bw::splitHorizon(Mass))
            if(!Tile.data.empty())Upload(Port,Tile,Mat,0,true)->SetCastShadow(false);
        Upload(Port,Points,Mat,1.8,true)->SetCastShadow(false);
        Upload(Port,Glasswork,Glass,0,true)->SetCastShadow(false);
    }
    Upload(Port,bw::bay(),Tide?Tide:Mat)->SetCastShadow(false);
    UE_LOG(LogTemp,Display,TEXT("Breakwater surfaces water=%s road=%s"),*GetNameSafe(Tide),*GetNameSafe(Asphalt));
    if(Asphalt) BuildRoad(Port,Asphalt);
    RaceMarks=Upload(Port,bw::raceMarkings(),Mat,0,true);
    }
    RaceMarks->SetCastShadow(false);
    RaceMarks->SetVisibility(false);
    auto* Body=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
    auto* Lenses=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Glass.SM_SportsCar_Glass"));
    auto* Wheel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel"));
    constexpr auto& Paints=bw::wet::paints;
    static_assert(UE_ARRAY_COUNT(Paints)==bw::Drive::trafficCount);
    auto* Contact=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Contact.M_Contact"));
    auto* Dust=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Dust.M_Dust"));
    if(!Wharf)Water=MakeShared<FBWWater>(Port,Contact,Mat,Dust);
    if(Contact)Footprints=MakeShared<FBWFootprints>(Port,Contact);
    if(Body && Lenses && Wheel){
        // One shared mesh set. Only the paint instances, transforms and lamp states differ.
        const FBox Bounds=Wheel->GetBoundingBox();
        bw::Mesh Diodes;
        bw::coach::lamps(Diodes);
        const auto WheelFace=bw::coach::wheelFace();
        auto DriverWheel=WheelFace;
        bw::finish::rotors(DriverWheel);
        bw::finish::mirrors(Diodes);
        bw::finish::runningLights(Diodes);
        bw::registration(Diodes);
        for(int j=0;j<bw::Drive::vehicleCount;j++){
            const bool LocalBody=j!=0;
            // Bind meshes to persistent vehicle identities, independent of
            // which car the controller and its camera currently follow.
            auto* CarOwner=GetWorld()->SpawnActor<AActor>();
            auto* Pivot=NewObject<USceneComponent>(CarOwner);
            CarOwner->SetRootComponent(Pivot);
            Pivot->RegisterComponent();
            Actors[j]=Pivot;
            Suspension[j]=NewObject<USceneComponent>(CarOwner);
            Suspension[j]->SetupAttachment(Pivot);
            Suspension[j]->RegisterComponent();
            if(LocalBody){
                Fleet[j-1]=MakeShared<FBWTraffic>(CarOwner,int(bw::Drive::tallIdentity(j)),Paints[j-1],Mat,Enamel,AutoGlass,j==10 || j==11,j==8 || j==13,-1,Wharf?j:0);
                for(auto& Surface:Fleet[j-1]->Parts)Link(Surface.Part,Suspension[j]);
            }else{
                auto* Shell=Mount(CarOwner,Body,FVector(0,0,13));
                auto* Lens=Mount(CarOwner,Lenses,FVector(0,0,13));
                auto* Tail=Upload(CarOwner,Diodes,Mat);
                Tail->SetCastShadow(false);
                CoupeBody=MakeShared<FBWBody>(Shell,Lens,Tail,Diodes);
                Link(Shell,Suspension[j]);Link(Lens,Suspension[j]);Link(Tail,Suspension[j]);
                for(int i=0;i<Shell->GetNumMaterials();i++){
                    auto* Slot=Shell->GetMaterial(i);
                    if(Slot && Slot->GetName().Contains(TEXT("SportsCarBody"))){
                        if(auto* Finish=Shell->CreateDynamicMaterialInstance(i,Scanned(Wharf?TEXT("WharfTouringPaint"):TEXT("TouringPaint"),Scanned(TEXT("CoachPaint"),Slot)))){
                            auto C=j?Paints[j-1]:0xff531c;
                            Finish->SetVectorParameterValue(TEXT("Paint Tint"),FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C))));
                            Finish->SetScalarParameterValue(TEXT("EmissivePower"),1.35f);
                            if(!j) Paint=Finish;
                        }
                    }
                }
                if(Paint)Cockpit=MakeShared<FBWCockpit>(*CoupeBody,Mat,Scanned(Wharf?TEXT("WharfTouringGlass"):TEXT("TouringGlass"),nullptr),Paint,Paints);
            }
            const auto StreetRim=Wharf && LocalBody?bw::wharf::fleet::rim(bw::wharf::fleet::moving(j)):bw::Mesh{};
            for(int i=0;i<4;i++){
                const double Side=i%2?1.:-1.;
                const double Radial=LocalBody?.899:1.,Width=LocalBody?.72:1.;
                auto* Rim=Mount(CarOwner,Wheel,FVector(i<2?135.:-129.2,Side*(91.+Width*FMath::Abs(Bounds.GetCenter().Y)),-Radial*Bounds.Min.Z));
                Rim->SetRelativeScale3D(FVector(Radial,Width,Radial));
                Rim->SetRelativeRotation(FRotator(0,Bounds.GetCenter().Y*Side>0?180.:0.,0));
                for(int SlotIndex=0;SlotIndex<Rim->GetNumMaterials();++SlotIndex){
                    auto* Rubber=Rim->GetMaterial(SlotIndex);
                    if(Rubber && Rubber->GetName().Contains(TEXT("SportsCar_Tire")))
                        Rim->SetMaterial(SlotIndex,Scanned(TEXT("CoachTire"),Rubber));
                }
                Wheels[j][i]=Rim;
                {
                    auto* Spokes=Upload(CarOwner,j?(Wharf?StreetRim:WheelFace):DriverWheel,Enamel);
                    Link(Spokes,Rim);
                    Spokes->SetCastShadow(false);
                    if(j)Spokes->SetCullDistance(3200.f);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Breakwater chassis %s wheel %s paint %d asphalt %d tide %d"),
            *Body->GetBoundingBox().ToString(),*Bounds.ToString(),Paint!=nullptr,Asphalt!=nullptr,Tide!=nullptr);
    } else {
        for(int i=0;i<bw::Drive::vehicleCount;i++)Actors[i]=Upload(Port,bw::coupe(i?Paints[i-1]:0xff531c),Mat);
    }
    // Identity, topology and outfit stay fixed for the life of each person.
    // Snapshot anchors before releasing the temporary district placement list.
    const auto Styles=bw::patronLooks();
    constexpr int Walkers=bw::Drive::walkerTotal;
    const int Total=Walkers+int(Styles.size());
    int Loaded=0;
    for(int i=0;i<Total;i++){
        const int Look=bw::wardrobe::districtLook(i,i<Walkers?bw::walkerLook(i):Styles[i-Walkers],Drive.wharf);
        const FString Asset=FString::Printf(TEXT("/Game/Materials/Crowd/M_Inhabitant%d.M_Inhabitant%d"),Look,Look);
        UMaterialInterface* Cloth=nullptr;
        if(i>=1 && i<=7){
            const FString Fine=FString::Printf(TEXT("/Game/Materials/Crowd/M_Portrait%d.M_Portrait%d"),Look,Look);
            Cloth=LoadObject<UMaterialInterface>(nullptr,*Fine);
        }
        if(!Cloth)Cloth=LoadObject<UMaterialInterface>(nullptr,*Asset);
        if(Cloth){
            auto Person=MakeShared<FBWPerson>();
            Person->Probes=&Probes;
            if(!Person->Init(Port,Look,Cloth,i<Walkers?i:16+i-Walkers,false,Drive.wharf,i>=Walkers))continue;
            Person->Show(true);
            if(i==1){
                auto Driver=MakeShared<FBWPerson>();
                Driver->Probes=&Probes;
                if(Driver->Init(Port,Look,Cloth,16,true)){
                    Driver->Show(false);
                    DriverBody=Driver;
                }
            }
            if(i<Walkers)People[i]=Person;
            else{
                const auto& Customer=bw::patrons()[i-Walkers];
                Person->Move(Customer.pose,Customer.z,.957+.014*((16+i-Walkers)%7),Drive.wharf);
                if(Drive.wharf)WindowGuests.Emplace(Customer.pose.yaw,Look,
                    bw::wardrobe::fit(Look,16+i-Walkers).height*(.957+.014*((16+i-Walkers)%7)));
                Guests.Add(Person);
                Places.Emplace(Customer.pose.x,Customer.pose.y,Customer.z);
                Drive.addGuest(Customer.pose);
            }
            ++Loaded;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Breakwater loaded %d/%d people, %d props, %d collision shapes, CPU meshes %d/%d"),
        Loaded,Total,Objects.Num(),Drive.propCount,Body && Body->bAllowCPUAccess,Lenses && Lenses->bAllowCPUAccess);
    bw::patrons().clear();
    // One broad proxy for the light returned by the opposite pavement.
    // Its direction is locked to the street, independent of camera orbit.
    StreetBounce=NewObject<UPointLightComponent>(Port);
    StreetBounce->SetMobility(EComponentMobility::Movable);
    StreetBounce->SetCastShadows(false);
    StreetBounce->SetAttenuationRadius(395.f);
    StreetBounce->SetIntensityUnits(ELightUnits::Candelas);
    StreetBounce->SetIntensity(4.85f);
    StreetBounce->SetSourceRadius(83.f);
    StreetBounce->SetSoftSourceRadius(104.f);
    StreetBounce->SetSpecularScale(.32f);
    StreetBounce->SetVisibility(false);
    StreetBounce->RegisterComponent();
    MotorAudio=StartMotorSound(this,Synth);
    if(Contact && Mat)Effects=MakeShared<FBWRoadEffects>(Port,Contact,Mat);
    UE_LOG(LogTemp,Display,TEXT("Breakwater high detail people %d"),People[0].IsValid());
    auto* Sun=NewObject<UDirectionalLightComponent>(Port);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(Wharf?FRotator(-28.29369,-32.,0.):FRotator(-10,-156,0));
    Sun->SetIntensity(Wharf?9.64f:5.15f);
    Sun->SetLightColor(Wharf?FLinearColor(1.f,.875f,.716f):FLinearColor(1.f,.758f,.528f));
    Sun->SetAtmosphereSunLight(true);
    Sun->DynamicShadowDistanceMovableLight=9500;
#if PLATFORM_MAC
    Sun->DynamicShadowCascades=3;
    Sun->ContactShadowLength=.027f;
    Sun->SetShadowBias(.36f);
#else
    Sun->DynamicShadowCascades=3;
#endif
    Sun->CascadeDistributionExponent=2.45f;
    Sun->CascadeTransitionFraction=.17f;
    Sun->LightSourceAngle=Wharf?.57f:.535f;
    Sun->RegisterComponent();
    if(!Sunset){
        auto* Sky=NewObject<USkyAtmosphereComponent>(Port);
        Sky->RegisterComponent();
    }
    auto* Fill=NewObject<USkyLightComponent>(Port);
    Fill->SetMobility(EComponentMobility::Movable);
    // Capture the boulevard once for mobile specular and diffuse lighting.
    Fill->SetWorldLocation(FVector(4050.,105.,430.));
    Fill->SetIntensity(Wharf?1.91f:Sunset?1.44f:1.92f);
    Fill->SkyDistanceThreshold=1150;
    Fill->CubemapResolution=256;
    Fill->bLowerHemisphereIsBlack=true;
    Fill->SetLowerHemisphereColor(Wharf?FLinearColor(.197f,.17f,.138f):FLinearColor(.122f,.107f,.094f));
    Fill->RegisterComponent();
    auto* Fog=NewObject<UExponentialHeightFogComponent>(Port);
    // Lower mist over the water preserves the silhouettes of distant roofs.
    Fog->SetFogDensity(Wharf?.0043f:.016f);
    Fog->SetSecondFogDensity(Wharf?.0018f:.009f);
    Fog->SetSecondFogHeightOffset(-105.f);
    Fog->SetSecondFogHeightFalloff(1.45f);
    Fog->SetFogHeightFalloff(Wharf?.119f:.37f);
    Fog->SetStartDistance(Wharf?1980.f:1850.f);
    Fog->SetFogMaxOpacity(Wharf?.59f:.79f);
    Fog->SetDirectionalInscatteringStartDistance(2250.f);
    Fog->SetFogInscatteringColor(Wharf?FLinearColor(.265,.399,.571):FLinearColor(.295,.367,.476));
    Fog->SetDirectionalInscatteringExponent(13.f);
    Fog->SetDirectionalInscatteringColor(FLinearColor(.395,.222,.116));
    Fog->RegisterComponent();
    if(auto* PC=Cast<APlayerController>(GetController())) PC->bEnableTouchEvents=true;
#if WITH_EDITOR
    if(GIsEditor && IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("CaptureOnce")))){
        IFileManager::Get().Delete(*(FPaths::ProjectSavedDir()/TEXT("CaptureOnce")));
        const FString Extra=FPaths::ProjectSavedDir()/TEXT("InteractionsOnce");
        CaptureInteractions=IFileManager::Get().FileExists(*Extra);
        if(CaptureInteractions)IFileManager::Get().Delete(*Extra);
        const FString Samples=FPaths::ProjectSavedDir()/TEXT("SampleMotionOnce");
        SampleMotion=CaptureInteractions && IFileManager::Get().FileExists(*Samples);
        if(SampleMotion)IFileManager::Get().Delete(*Samples);
        const FString Film=FPaths::ProjectSavedDir()/TEXT("MotionOnce");
        RecordMotion=IFileManager::Get().FileExists(*Film);
        if(RecordMotion){
            FString Selected;
            if(FFileHelper::LoadFileToString(Selected,*Film)){
                const int32 Scene=FCString::Atoi(*Selected);
                if(Scene>=bw::inspection::first && Scene<=bw::inspection::last){
                    SingleScene=Scene;
                    FString Left,Right;
                    if(Selected.Split(TEXT("-"),&Left,&Right)){
                        LastRequested=FMath::Clamp(FCString::Atoi(*Right),Scene,bw::inspection::last);
                    }else LastRequested=Scene;
                }
            }
            IFileManager::Get().Delete(*Film);
            CaptureInteractions=true;
        }
        CaptureStage=1;
        Drive.reset(true);
    }else if(GIsEditor && IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("EncounterOnce")))){
        IFileManager::Get().Delete(*(FPaths::ProjectSavedDir()/TEXT("EncounterOnce")));
        EncounterFrame=0;
        ReviewTouchHUD=true;
    }else if(GIsEditor && IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("WalkOnce")))){
        IFileManager::Get().Delete(*(FPaths::ProjectSavedDir()/TEXT("WalkOnce")));
        WalkFrame=0;
        Drive.car=bw::walkthrough::start;
        const FString Study=FPaths::ProjectSavedDir()/TEXT("ShadowOnce");
        if(IFileManager::Get().FileExists(*Study)){
            IFileManager::Get().Delete(*Study);
            ShadowStudy=true;
            Drive.car={52.,-2.5,bw::pi};
        }
    }else if(GIsEditor && IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("TimedDriveOnce")))){
        IFileManager::Get().Delete(*(FPaths::ProjectSavedDir()/TEXT("TimedDriveOnce")));
        Drive.reset(true);
        UE_LOG(LogTemp,Display,TEXT("Breakwater: timed drive without screenshots"));
    }
#endif
    if (!GIsEditor && FParse::Value(FCommandLine::Get(),TEXT("-HarborBenchmark="),BenchmarkSeconds) && BenchmarkSeconds>0){
        Drive.reset(true);
        Drive.showcase=true;
#if PLATFORM_IOS
        ReplayViews=FSceneViewExtensions::NewExtension<FBWReplayViews>(GetWorld());
#endif
    }
    StartLog();
}
void AHarborCar::StartLog(){
    LogFile=FPaths::ProjectSavedDir()/TEXT("Harbor-")+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-%s"))+TEXT(".csv");
    const FString Header=TEXT("mode,seconds,fps,p95_frame_ms,over_50ms,contacts,window_seconds,window_frames,window_p95_ms,window_over_50ms,target_fps,scene_percent,thermal,gpu_samples,gpu_p95_ms,viewport_width,viewport_height,scene_width,scene_height,used_mb,benchmark_seconds\n");
    if(!FFileHelper::SaveStringToFile(Header,*LogFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
        UE_LOG(LogTemp,Error,TEXT("Cannot write benchmark file %s"),*LogFile);
    }
}
void AHarborCar::Tick(float Seconds){
    Super::Tick(Seconds);
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Actors[0]) return;
    auto Down=[this,PC](FKey K){return BenchmarkSeconds==0 && PC->IsInputKeyDown(K)?1.:0.;};
    int32 W=0,H=0;PC->GetViewportSize(W,H);
#if !UE_BUILD_SHIPPING
    // The game viewport is distinct from the primary 3D render target.
    // Report both the measured viewport and requested settings when it changes.
    static FIntPoint LastSize(0,0);
    if(W>0 && H>0 && (FrameCount==0 || LastSize!=FIntPoint(W,H))){
        LastSize=FIntPoint(W,H);
        auto Setting=[](const TCHAR* Name){
            const auto* Var=IConsoleManager::Get().FindConsoleVariable(Name);
            return Var?Var->GetFloat():-1.f;
        };
        UE_LOG(LogTemp,Display,TEXT("Breakwater viewport %dx%d profile=%s contentScale=%.2f requestedScreenPercentage=%.1f mobileAA=%.0f"),
            W,H,FPlatformMisc::GetDefaultDeviceProfileName(),Setting(TEXT("r.MobileContentScaleFactor")),
            Setting(TEXT("r.ScreenPercentage")),Setting(TEXT("r.Mobile.AntiAliasing")));
    }
#endif
    bw::Finger Fingers[5]{};
    for(int i=0;i<5 && W>0 && H>0 && (BenchmarkSeconds==0 || TouchBenchmark);i++){
        float X=0,Y=0; bool Press=false;
        PC->GetInputTouchState(ETouchIndex::Type(i),X,Y,Press);
        Fingers[i]={X/W,Y/H,Press};
    }
    double Aspect=H>0?double(W)/H:0.;
    const bool External=BenchmarkSeconds==0 && bw::tv::read(Fingers,Aspect);
    if(TVInput!=External){
        Touch={};
        TVInput=External;
        BrakeAssist={};
    }
    const bool Racing=Drive.race.active;
    auto Pad=Touch.update(Fingers,Aspect,Foot.active,Drive.demo,
        !Racing && (Portrait>=0 || (External?ExitAvailable:FMath::Abs(Drive.speed)<.2)),
        ExitAvailable,!External,CanRace(),Drive.wharf && !External);
#if PLATFORM_IOS && !UE_BUILD_SHIPPING
    if(Pad.benchmark && !External && Drive.demo && !Testing()){
        BenchmarkSeconds=1200;
        TouchBenchmark=true;
        RunSummary.Reset();
        Drive.reset(true);
        Drive.showcase=true;
        Stats={};Window={};GpuWindow={};LastFrame=0;Timer={};ChaseYaw=Lean=Dive=0;
        CarView={};CameraBoom={};CameraOptics={};
        if(Effects)Effects->Reset();
        Touch.release();
        ReplayViews=FSceneViewExtensions::NewExtension<FBWReplayViews>(GetWorld());
        StartLog();
    }
    if(TouchBenchmark && Pad.option){
        TouchBenchmark=false;
        BenchmarkSeconds=0;
        ReplayViews.Reset();
        StartLog();
    }
#endif
    if(Testing())Pad={};
    bw::Input Input{Pad.steer+Down(EKeys::D)-Down(EKeys::A),
                    Pad.pedal+Down(EKeys::W)-Down(EKeys::S),
                    Down(EKeys::SpaceBar)};
    const double Dt=bw::limit(Seconds,0.,.1);
    float MouseX=0,MouseY=0;
    const bool MouseDrag=Down(EKeys::LeftMouseButton)>0;
    if(Foot.active || MouseDrag)PC->GetInputMouseDelta(MouseX,MouseY);
    const double PanX=Pad.panYaw+MouseX*.0025+Dt*1.95*(Down(EKeys::Right)-Down(EKeys::Left));
    const double PanY=Pad.panPitch+MouseY*.0025+Dt*1.15*(Down(EKeys::Up)-Down(EKeys::Down));
    if(!Foot.active && Portrait<0)
        CarView.update(PanX,PanY,Pad.panning || MouseDrag,Drive.speed,Dt);
    else if(Portrait>=0){
        PortraitTurn=bw::limit(PortraitTurn+PanX,-1.18,1.18);
        PortraitTilt=bw::limit(PortraitTilt+PanY,-.58,.42);
    }
    bw::FootInput WalkControl{
        Pad.forward+Down(EKeys::W)-Down(EKeys::S),
        Pad.strafe+Down(EKeys::D)-Down(EKeys::A),
        PanX,PanY,
        Pad.run || Down(EKeys::LeftShift)>0 || Down(EKeys::RightShift)>0};
    bool Talk=Pad.talk || PC->WasInputKeyJustPressed(EKeys::Q);
    bool Vehicle=Pad.vehicle || PC->WasInputKeyJustPressed(EKeys::E);
#if WITH_EDITOR
    if(WharfTour){
        Seconds=1.f/bw::wharfTour::rate;
        const auto Keys=WharfLoop?bw::wharfTour::loop(Drive):bw::wharfTour::sample(FrameCount,Drive,Foot);
        Input=Keys.drive;WalkControl=Keys.foot;
        Vehicle=Keys.vehicle;Talk=false;
    }
    if(EncounterFrame>=0){
        Seconds=1.f/30.f;
        if(bw::encounterRun::cut(EncounterFrame)){
            bw::encounterRun::stage(Drive,EncounterFrame);
            Foot={};Actions={};Timer={};DriverMotion={};CameraBoom={};CarView={};BrakeAssist={};
            Lean=Dive=0.;ChaseYaw=Drive.car.yaw*180./bw::pi;
            FootHint.Reset();
            if(Effects)Effects->Reset();
            if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        const auto Keys=bw::encounterRun::controls(EncounterFrame);
        Talk=Keys.talk;Vehicle=Keys.vehicle;
        Input=Keys.drive;WalkControl=Keys.foot;
    }
    if(WalkFrame>=0){
        Seconds=1.f/30.f;
        Input={};
        WalkControl=bw::walkthrough::controls(WalkFrame,Vehicle);
        if(!ShadowStudy && !Foot.active){
            CarView.update(bw::walkthrough::panCar(WalkFrame),0.,true,0.,Seconds);
        }
        if(ShadowStudy){
            Vehicle=WalkFrame==12;
            WalkControl={WalkFrame>20?1.:0.,0.,WalkFrame==14?.34:0.,WalkFrame==14?-.295:0.,false};
        }
    }
#endif
    if((HintTime-=Seconds)<=0)FootHint.Reset();
    const bool Replay=Pad.option || PC->WasInputKeyJustPressed(EKeys::B);
    const bool StartRace=CanRace() && (Pad.race || PC->WasInputKeyJustPressed(EKeys::F));
#if PLATFORM_IOS
    if(Pad.quality && Drive.demo && !External && BenchmarkSeconds==0){
        Quality.toggle();
        ApplyQuality();
        Stats={};Window={};GpuWindow={};LastFrame=0;
    }
#endif
    const int PriorPortrait=Portrait;
    const bool LensChanged=Drive.wharf && Foot.active && !Vehicle && !Replay && !Pad.reset
        && (Pad.eyes || PC->WasInputKeyJustPressed(EKeys::C));
    if(LensChanged){
        FirstPerson=!FirstPerson;
        CameraBoom={};
    }
    if(Pad.reset && Portrait>=0){Portrait=-1;}
    else if(BenchmarkSeconds<=0 && (StartRace || Replay || Pad.reset || PC->WasInputKeyJustPressed(EKeys::R))){
        RunSummary.Reset();
        if(!Replay && (StartRace || Racing))Drive.startRace();
        else Drive.reset(Replay && !Racing && !Drive.demo);
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        Stats={};Window={};GpuWindow={};LastFrame=0;Timer={};Portrait=-1;ChaseYaw=Lean=Dive=0;
        CameraBoom={};CarView={};DriverMotion={};BrakeAssist={};
        Touch.release();Foot={};Actions={};FootHint.Reset();Input={};
        if(Effects)Effects->Reset();
    }else if(!Racing && Vehicle && !Drive.demo && Portrait<0){
        const int Slot=Foot.entrySlot(Drive);
        const bool Stealing=Drive.isTheft(Slot);
        const bool Occupied=Stealing && Drive.hasDriver(Slot);
        const auto Door=Foot.pose;
        if(Foot.toggle(Drive)){
            Actions.vehicle(Drive,Door,Stealing,Occupied);
            ChaseYaw=Drive.car.yaw*180./bw::pi;
            Lean=Dive=0.;
            Talk=false;
            CameraBoom={};CarView={};DriverMotion={};BrakeAssist={};
            Touch.release();FootHint.Reset();Input={};WalkControl={};
            if(Stealing){
                HintTime=2.f;
                FootHint=Occupied?TEXT("Hey! That's my car!"):TEXT("Car stolen");
            }
            if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            UE_LOG(LogTemp,Display,TEXT("Breakwater %s at %.2f %.2f, car %.2f %.2f"),
                Foot.active?TEXT("on foot"):TEXT("back in car"),Foot.pose.x,Foot.pose.y,Drive.car.x,Drive.car.y);
        }else{
            HintTime=1.6f;
            FootHint=Foot.active?TEXT("Move beside a stopped car"):
                FMath::Abs(Drive.speed)>.2?TEXT("Stop before exiting"):TEXT("Leave room beside the car");
        }
    }else if(!Racing && !Foot.active && (Pad.portrait || PC->WasInputKeyJustPressed(EKeys::C)) && !Drive.demo && FMath::Abs(Drive.speed)<.2)
        Portrait=Portrait<0?2:Portrait==7?-1:Portrait+1;
    if(Foot.active)Input={};
    if(FMath::Abs(Input.pedal)>.01 || FMath::Abs(Input.steer)>.01)Portrait=-1;
    if(PriorPortrait!=Portrait){
        PortraitTurn=PortraitTilt=0.;
        CameraBoom={};CarView={};
    }
    if(!Foot.active && !Drive.demo && Portrait<0)Input=BrakeAssist.apply(Input,Drive.speed,Seconds);
    Drive.crowdEnabled=true;
#if WITH_EDITOR
    Drive.showcase=BenchmarkSeconds>0 || (CaptureStage>0 && CaptureStage<=18);
#endif
#if WITH_EDITOR
    if(CaptureStage>=bw::inspection::first){
        const auto& Shot=bw::inspection::shots[CaptureStage-bw::inspection::first];
        if(LastScene!=CaptureStage){
            LastScene=CaptureStage;
            if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            ScenarioFrame=0;
            bw::inspection::start(Drive,CaptureStage);
            if(Effects)Effects->Reset();
            Lean=Dive=0;
            ChaseYaw=Drive.car.yaw*180./bw::pi;
        }
        Input=bw::inspection::controls(CaptureStage,ScenarioFrame);
        const int End=RecordMotion?bw::inspection::duration[CaptureStage-bw::inspection::first]:Shot.ticks;
        // Land exactly on the reference image even for an odd physics tick.
        const int Next=FMath::Min(End,ScenarioFrame+2);
        const int Stop=ScenarioFrame<Shot.ticks && Next>Shot.ticks?Shot.ticks:Next;
        while(ScenarioFrame<Stop){Drive.update(Input);++ScenarioFrame;}
        Seconds=float(bw::step*2.);
    }else
#endif
    {
#if WITH_EDITOR
        // Deterministic eye close-up in the extended regression run. Stay
        // on the same path and sample two simulation ticks per frame.
        if(SampleMotion && CaptureStage==6)Seconds=1.f/30.f;
        else if(CaptureStage>=5 && CaptureStage<=10 && !CaptureInteractions)
            Seconds=FMath::Min(Seconds,1.f/24.f); // keep AA history useful in a throttled editor
#endif
        if(Foot.active)Actions.tick(Drive,Foot,Timer,WalkControl,Talk,Seconds);
        else Timer.advance(Drive,Input,Seconds);
    }
#if WITH_EDITOR
    // Reproducible visual checks following the six portrait views.
    if(CaptureStage>=11 && CaptureStage<=18){
        Portrait=-1;
        Drive.car=bw::stills::camera(CaptureStage).car;
        Drive.elevation=CaptureStage==11?.12:0.;
        Drive.damage[0][1]=CaptureStage==11?.87:0.;
        Drive.damage[0][2]=CaptureStage==11?.63:0.;
        ChaseYaw=Drive.car.yaw*180./bw::pi;
    }
#endif
    if(!Foot.active && DriverBody && (!Cockpit || !Cockpit->Open || Drive.vehicleId(0)!=0))DriverBody->Show(false);
    if(Foot.active){
        using Event=bw::Encounters::Event;
        if(Actions.event==Event::NoListener){
            HintTime=1.35f;
            FootHint=TEXT("Face someone nearby");
        }else if(Actions.event==Event::Hello || Actions.event==Event::Busy){
            static constexpr const TCHAR* Lines[]={
                TEXT("Hey! You just getting off work?"),TEXT("Catch the sunset from the pier."),
                TEXT("The ferry's running late again."),TEXT("That cafe still open?"),
                TEXT("Try the fish tacos by the marina."),TEXT("See you around!")};
            HintTime=2.25f;
            FootHint=Actions.event==Event::Busy?TEXT("Give me some space."):Lines[Actions.reply];
        }
        Foot.pitch=bw::limit(Foot.pitch,-1.16,.29);
        if(DriverBody)DriverBody->Pose(DriverMotion.update(Foot,Drive.time,Seconds,Actions.greet,Actions.aim),Drive.time,1,false);
        if(Foot.stepped){
            Synth.heel=.44+.43*bw::limit(Foot.speed/3.8,0.,1.);
            Synth.sole=Drive.wharf?(bw::wharfCurb(Foot.pose.x,Foot.pose.y)>0?.32:.45):bw::gravel(Foot.pose.x,Foot.pose.y)?.96:.34;
        }
    }
    const int DoorSlot=Foot.entrySlot(Drive);
    EnterAvailable=DoorSlot>=0;
    StealAvailable=Drive.isTheft(DoorSlot);
    TalkAvailable=Foot.active && bw::Encounters::select(Drive,Foot.pose)>=0;
    ExitAvailable=!Drive.race.active && !Foot.active && !Drive.demo && Portrait<0 && Foot.canExit(Drive);
    Touch.sliding=Drive.handbrake>.18 && Drive.speed>5.;
    Touch.driftReady=BrakeAssist.ready(Drive.speed,Input.steer);
    bw::tv::show(Touch,Drive.demo,Portrait,Foot.active,ExitAvailable,EnterAvailable,int(FMath::Abs(Drive.speed)*2.237),StealAvailable,TalkAvailable,CanRace(),Drive.race.active);
    if(RaceMarks->IsVisible()!=Drive.race.active)RaceMarks->SetVisibility(Drive.race.active);
    Synth.carGain=Foot.active?.58/(1.+.34*std::hypot(Foot.pose.x-Drive.car.x,Foot.pose.y-Drive.car.y)):1.;
    if(Drive.race.finished())Synth.carGain=0.;
    Synth.ambience.listen(Drive);
#if WITH_EDITOR
    if(WharfReel){
        const auto Mic=bw::wharfReel::sample(FrameCount).eye;
        Synth.ambience.listenAt(Drive,{Mic.x,Mic.y,0.});
        Synth.carGain=.41/(1.+.29*std::hypot(Mic.x-Drive.car.x,Mic.y-Drive.car.y));
        Synth.heel=Synth.sole=Synth.footVelocity=Synth.footLow=0.;
    }
#endif
    if(Footprints)Footprints->Refresh(Drive,Places,DriverMotion);
    auto Place=[](USceneComponent* Part,bw::Pose P,double Z){
        Part->SetWorldLocationAndRotation({P.x*100,P.y*100,Z*100},FRotator(0,P.yaw*180/bw::pi,0));
    };
    Place(GetRootComponent(),Drive.car,Drive.elevation);
    TArray<uint8>* RecordedPCM=nullptr;
    int32 FrameSamples=0;
#if WITH_EDITOR
    if(WharfTour && FrameCount<(WharfLoop?bw::wharfTour::circuitFrames:bw::wharfTour::frames)){
        // Exactly one block per simulated tick, independent of GPU frame
        // time or whether the offscreen host has a physical audio device.
        static_assert(bw::MotorState::rate%bw::wharfTour::rate==0);
        RecordedPCM=&TourPCM;
        FrameSamples=bw::MotorState::rate/bw::wharfTour::rate;
    }
#endif
    MotorSound(MotorAudio,Drive.rpm,Drive.gear<0?-Input.pedal:Input.pedal,Drive.speed,
               Drive.slip,Drive.handbrake,Drive.shift,Synth,Drive.impact,Drive.impactSpeed,&Drive,RecordedPCM,FrameSamples);
    const double Ease=1.-FMath::Exp(-9.*Seconds);
    Lean+=(bw::limit(Drive.yawRate*Drive.speed*.225,-3.,3.)-Lean)*Ease;
    Dive+=(bw::limit(Drive.acceleration*.132,-1.6,1.1)-Dive)*Ease;
    const double Heading=Drive.car.yaw*180./bw::pi;
    const double SlipView=bw::limit(Drive.slip*39.,-22.,22.)*bw::limit(Drive.speed/8.,0.,1.);
    ChaseYaw+=FMath::UnwindDegrees(Heading+SlipView-ChaseYaw)*Ease;
    const double ViewYaw=bw::limit(FMath::UnwindDegrees(ChaseYaw-Heading),-29.,29.);
    Follow->FieldOfView=float(74.+FMath::Min(11.,FMath::Abs(Drive.speed)*.4));
    const double Kick=Drive.impact*Drive.impact*bw::limit(Drive.impactSpeed/9.,0.,1.);
    const double Shake=(Kick+.22*Drive.personImpact)*std::sin(Drive.time*68.)
                      +(.18*Drive.ride.bump+.045*Drive.ride.roughness)*std::sin(Drive.time*49.);
    // Shorten the boom at solid shop walls and around the repair sheds.
    double Boom=7.25;
    const double Azimuth=Drive.car.yaw+ViewYaw*bw::pi/180.;
    for(double R=2.9;R<Boom;R+=.3){
        const double X=Drive.car.x-R*std::cos(Azimuth),Y=Drive.car.y-R*std::sin(Azimuth);
        if(Drive.wharf?!bw::wharfClear(X,Y,!Drive.race.active && !Drive.demo):
           bw::lateral(X,Y)<-8.95 || (X>23 && X<97 && Y<-129.8)){
            Boom=R-.24;
            break;
        }
    }
    Follow->SetRelativeLocationAndRotation(FRotator(0,ViewYaw,0).RotateVector(FVector(-Boom*100,Shake*8,231.-Dive*3+Shake*6)),
        FRotator(-6.9-Dive*.3+Shake-(7.25-Boom)*2.9,ViewYaw,Lean*.16+Shake*1.4));
#if WITH_EDITOR
    if(CaptureStage>=5 && CaptureStage<=10)Portrait=CaptureStage-3;
#endif
    StreetBounce->SetVisibility(Portrait>=0);

#if PLATFORM_MAC
    // Focus on the eyes in Street mode. Keep the full road in focus in Drive.
    Follow->PostProcessSettings.DepthOfFieldFocalDistance=Portrait>=0?157.f:0.f;
#endif
    if(Foot.active || ((CarView.active || CameraBoom.trackingCar()) && Portrait<0)){
        const double Degrees=180./bw::pi;
        const bool Eyes=Foot.active && FirstPerson;
        const auto Shot=Eyes?CameraBoom.eyes(Foot,Seconds,H>0?double(W)/H:1.78):
            Foot.active?CameraBoom.walk(Drive,Foot,Seconds,H>0?double(W)/H:1.78):
            CameraBoom.car(Drive,ViewYaw/Degrees+CarView.yaw,CarView.pitch,Seconds);
        if(DriverBody)DriverBody->Show(Shot.showPlayer);
        Follow->SetWorldLocationAndRotation(WorldPoint(Shot.eye),FRotator(Shot.pitch*Degrees,Shot.yaw*Degrees,Eyes?Foot.roll*Degrees*.43:0.));
        Follow->FieldOfView=float(Shot.fov);
        if(!Foot.active && !CarView.active && Shot.arm>7.285)CameraBoom={};
    }else if(Portrait>=0){
        auto Walk=Drive.personPose(Portrait);
        const auto Dir=FRotator(0,Walk.yaw*180./bw::pi,0);
        const auto Target=FVector(Walk.x*100,Walk.y*100,144.+100.*Drive.personGround(Portrait)-117.*Drive.people[Portrait].fall);
        const bool ShopSide=Walk.y<0.;
        StreetBounce->SetWorldLocation(Target+FVector(-117.,ShopSide?118.:-118.,51.));
        StreetBounce->SetLightColor(ShopSide?FLinearColor(.85f,.92f,1.f):FLinearColor(1.f,.855f,.702f));
        // Keep the camera on the curb side of the path, clear of the railing and shopfront.
        const double Side=(Walk.y>0?-1.:1.)*(FMath::Cos(Walk.yaw)>0?1.:-1.);
        const auto Arm=FRotator(PortraitTilt*180./bw::pi,PortraitTurn*180./bw::pi,0.);
        const auto Eye=Target+Dir.RotateVector(Arm.RotateVector(FVector(160.,Side*51.,9.)));
        Follow->SetWorldLocationAndRotation(Eye,(Target-Eye).Rotation());
        Follow->FieldOfView=52.f;
    }
#if WITH_EDITOR
    if(CaptureStage>=bw::inspection::first){
        const FVector Eyes[]={{-1700,-175,222},{6145,-550,230},{3440,-10930,210},{5600,-12720,241},
                              {6560,469,155},{6980,-439,141}};
        const FVector Targets[]={{-1080,483,68},{5795,286,86},{4020,-11380,85},{6220,-12520,75},
                                  {6250,37,103},{6630,-48,69}};
        const int Shot=CaptureStage-bw::inspection::first;
        FVector Pan=FVector::ZeroVector;
        if(RecordMotion || SampleMotion){
            constexpr double Reference[]={-12.59,55.48,-114.30,-124.30,59.52,64.30};
            if(Shot<2)Pan.X=100.*(Drive.car.x-Reference[Shot]);
            else if(Shot<4){
                Pan.Y=100.*(Drive.car.y-Reference[Shot]);
                // Keep the camera inside the yard railing.
                if(Shot==3)Pan.Y=FMath::Max(-82.,Pan.Y);
            }
            else if(Shot==4)Pan.X=52.*(Drive.car.x-Reference[Shot]);
        }
        Follow->SetWorldLocationAndRotation(Eyes[Shot]+Pan,(Targets[Shot]-Eyes[Shot]).Rotation());
        Follow->FieldOfView=CaptureStage>=23?57.f:68.f;
    }
    if(RoomFrame>=0){
        // Allow twelve frames for AA history, shadow cascades and reflections
        // to settle at each stop. These views are separate from Chase-1..24.
        const FVector Eyes[]={{-1065,-345,587},{530,-578,907},{4750,-658,154},{-763,-645,164},{-610,-1354,170}};
        const FVector Aims[]={{-1188,-1040,839},{666,-1110,870},{4930,-1105,151},{-908,-1123,155},{-560,-1960,151}};
        const int View=RoomFrame/12;
        Follow->SetWorldLocationAndRotation(Eyes[View],(Aims[View]-Eyes[View]).Rotation());
        Follow->FieldOfView=View==1?48.f:View==4?89.f:65.f;
        if(++RoomFrame%12==0){
            const FString File=FString::Printf(TEXT("Room-%d.png"),View+1);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/File,
                false,false,false,FIntRect(),true);
            if(View==4)RoomFrame=-1;
        }
    }
    if(WharfTour){
        if(WharfReel){
            auto Shot=bw::wharfReel::sample(FrameCount);
            const auto Aim=WorldPoint(Shot.target-Shot.eye).Rotation();
            Shot.eye.z+=float(bw::wharfGrade(Shot.eye.x,Shot.eye.y));
            Follow->SetWorldLocationAndRotation(WorldPoint(Shot.eye),Aim);
            Follow->FieldOfView=float(Shot.fov);
            if(Shot.cut && PC)
                if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        const int32 End=WharfLoop?bw::wharfTour::circuitFrames:bw::wharfTour::frames;
        // Re-check a particular shot at full frame rate, retaining the
        // full simulation and audio before and after the specified range.
        const bool SaveTick=WharfFilm?(FrameCount>=WharfFirst && FrameCount<WharfEnd):FrameCount%30==29;
        if(FrameCount<End && SaveTick){
            const auto File=TourFolder/FString::Printf(TEXT("Play-%04d.%s"),FrameCount,WharfBitmap?TEXT("bmp"):TEXT("png"));
            FScreenshotRequest::RequestScreenshot(File,false,false,false,FIntRect(),true);
        }
        const auto& P=Foot.active?Foot.pose:Drive.car;
        if(FrameCount%30==29){
            UE_LOG(LogTemp,Display,TEXT("Wharf control sample %04d %s %.3f %.3f %.3f %.3f"),
                FrameCount,Foot.active?TEXT("walk"):TEXT("drive"),P.x,P.y,P.yaw,Foot.active?Foot.speed:Drive.speed);
        }
        if(FrameCount==End+3){
            const bool SoundComplete=TourPCM.Num()==End*(bw::MotorState::rate/bw::wharfTour::rate)*sizeof(int16)
                && FFileHelper::SaveArrayToFile(TourPCM,*(TourFolder/TEXT("Wharf.s16le")));
            if(SoundComplete && WharfLoop && !Foot.active && !Drive.hits && !Drive.personHits &&
               !Drive.demo && !Drive.race.active && P.x>70. && P.x<86. && P.y<0. && P.y>-3.){
                UE_LOG(LogTemp,Display,TEXT("Wharf free drive complete"));
            }else if(SoundComplete && !WharfLoop && Foot.active && Drive.parked && P.x<0 && P.y<-4 && Drive.car.x>24 && Drive.car.x<28){
                UE_LOG(LogTemp,Display,TEXT("Wharf drive and walk complete"));
            }else{
                UE_LOG(LogTemp,Error,TEXT("Wharf tour did not finish cleanly"));
            }
            FPlatformMisc::RequestExit(false);
        }
    }
    if(WharfReview){
        #include "WharfReview.inl"
    }
    if(CaptureStage==17 || CaptureStage==18){
        const FVector Eye=CaptureStage==17?FVector(455,415,119):FVector(3210,741,166);
        const FVector Subject=CaptureStage==17?FVector(869,238,74):FVector(4210,1165,226);
        Follow->SetWorldLocationAndRotation(Eye,(Subject-Eye).Rotation());
        Follow->FieldOfView=CaptureStage==17?47.f:66.f;
    }
#endif
    {
        const auto Origin=Follow->GetComponentLocation()*.01;
        const auto Aim=Origin+Follow->GetForwardVector()*3.;
        auto Lux=[&](FVector Location){
            const auto L=Probes.sample({Location.X,Location.Y,Location.Z});
            return .213f*L.x+.715f*L.y+.072f*L.z;
        };
        bool Cut=FrameCount==0 || PriorPortrait!=Portrait || LensChanged;
#if WITH_EDITOR
        Cut|=RoomFrame>=0 && RoomFrame%12==1;
#endif
        const auto Dir=Follow->GetForwardVector();
        const bw::V Eye(Origin.X,Origin.Y,Origin.Z),Ray(Dir.X,Dir.Y,Dir.Z);
        Cut=CameraOptics.step(Eye,Ray,Follow->FieldOfView,Drive.speed,!Foot.active && Portrait<0,
                      SunMap.visibility(Eye),Seconds,Cut,Drive.wharf);
        if(Cut && PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        auto& Post=Follow->PostProcessSettings;
        Post.AutoExposureBias=Meter.step(Origin.X,Origin.Y,Lux(Origin),Lux(Aim),Portrait>=0,Seconds,Cut,Drive.wharf)+CameraOptics.compensation;
        Post.BloomIntensity=CameraOptics.bloom;
        Post.MotionBlurAmount=CameraOptics.shutter;
    }
    if(Effects)Effects->Refresh(Drive,Follow->GetComponentQuat());
#if WITH_EDITOR
    if(EncounterFrame>=0){
        const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/
            FString::Printf(TEXT("Encounter-%03d.png"),EncounterFrame);
        FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
        if(EncounterFrame==110 || EncounterFrame==270 || EncounterFrame==370)
            UE_LOG(LogTemp,Display,TEXT("Breakwater encounter %d listener %d vehicle %d former drivers %d"),
                EncounterFrame,Actions.target,Drive.vehicleId(0),Drive.formerDrivers);
        if(++EncounterFrame==bw::encounterRun::frames)EncounterFrame=-1;
    }else if(ReviewTouchHUD)ReviewTouchHUD=false;
    if(WalkFrame>=0){
        if(ShadowStudy){
            if(WalkFrame==36 || WalkFrame==67 || WalkFrame==103 || WalkFrame==136){
                const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/
                    FString::Printf(TEXT("Footlight-%03d.png"),WalkFrame);
                FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
            }
        }else if(WalkFrame>=bw::walkthrough::warmup){
            const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/
                FString::Printf(TEXT("Walk-%03d.png"),WalkFrame-bw::walkthrough::warmup);
            FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
        }
        if(++WalkFrame==(ShadowStudy?137:bw::walkthrough::end))WalkFrame=-1;
    }
    const bool Ready=CaptureStage>=bw::inspection::first?
        ScenarioFrame>=bw::inspection::shots[CaptureStage-bw::inspection::first].ticks:
        CaptureStage>=11?Drive.time>bw::stills::camera(CaptureStage).time:
        Drive.time>(CaptureStage<5?CaptureStage*4.-2:(SampleMotion && CaptureStage==6?16.9:15.+(CaptureStage-5)*1.3));
    if(SampleMotion && CaptureStage==6 && Drive.time>=16.35 && Drive.time<16.85){
        const int32 Tick=FMath::RoundToInt(Drive.time*60.);
        const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/
            FString::Printf(TEXT("Blink-%04d.png"),Tick);
        FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
    }
    const bool Filming=RecordMotion && CaptureStage>=bw::inspection::first;
    // Bounded checkpoints use the same tracking camera and 60 Hz solver as
    // full filming, without hundreds of full-size viewport readbacks.
    if(SampleMotion && !Filming && !Ready &&
       ((CaptureStage==20 && ScenarioFrame%12==0) ||
        (CaptureStage==21 && ScenarioFrame%14==0) ||
        (CaptureStage==23 && ScenarioFrame%4==0))){
        const FString File=FString::Printf(TEXT("Sample-%d-%03d.png"),CaptureStage,ScenarioFrame);
        const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/File;
        FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
    }
    if(CaptureStage>0 && (Ready || Filming)){
        if(CaptureStage>=bw::inspection::first && ScenarioFrame==bw::inspection::shots[CaptureStage-bw::inspection::first].ticks)
            UE_LOG(LogTemp,Display,TEXT("Breakwater shot %d live ticks %d vehicle impacts %d pedestrian contacts %d speed %.2f"),
                CaptureStage,ScenarioFrame,Drive.hits,Drive.personHits,Drive.speed);
        const bool Reference=!Filming || ScenarioFrame==bw::inspection::shots[CaptureStage-bw::inspection::first].ticks;
        const FString File=Reference?FString::Printf(TEXT("Chase-%d.png"),CaptureStage):
            FString::Printf(TEXT("Motion-%d-%03d.png"),CaptureStage,ScenarioFrame);
        const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/File;
        FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
        if(!Filming || ScenarioFrame>=bw::inspection::duration[CaptureStage-bw::inspection::first]){
            // Give a single retake the same opening warm-up as a full pass.
            if(SingleScene && CaptureStage==1)CaptureStage=SingleScene;
            else if((SingleScene && CaptureStage==LastRequested) || ++CaptureStage>(CaptureInteractions?bw::inspection::last:18)){
                if(SingleScene)FFileHelper::SaveStringToFile(File,*(FPaths::ProjectSavedDir()/TEXT("LastTake.txt")));
                CaptureStage=0;
                Portrait=-1;
                if(!CaptureInteractions)RoomFrame=0;
            }
        }
    }
#endif
    for(int Slot=0;Slot<bw::Drive::vehicleCount;Slot++){
        const int Id=Drive.vehicleId(Slot);
        const bool Visible=Slot<=Drive.activeTraffic();
        if(Actors[Id]->IsVisible()!=Visible)Actors[Id]->SetVisibility(Visible,true);
        if(!Visible)continue;
        const bool Player=Slot==0;
        const auto P=Player?Drive.car:Drive.trafficPose(Slot-1);
        const auto Plane=Player?bw::Drive::RoadPlane{}:bw::Drive::trafficPlane(P,Drive.wharf);
        const bool Brake=Player?(!Drive.demo && !Drive.parked && (Input.pedal*Drive.speed<0 || Drive.handbrake>.1)):
                                Drive.trafficBrake(Slot-1);
        Actors[Id]->SetWorldLocationAndRotation({P.x*100,P.y*100,(Player?Drive.elevation:Plane.height)*100},
            FRotator(Plane.pitch,P.yaw*180./bw::pi,Plane.roll));
        if(!Suspension[Id])continue;
        Suspension[Id]->SetRelativeLocationAndRotation(FVector(0,0,Player?100.*Drive.ride.heave:0.),
            Player?FRotator(Dive+Drive.ride.pitch,0,Drive.ride.roll-Lean):FRotator::ZeroRotator);
        if(Id){
            auto& VehicleBody=Fleet[Id-1]->Select(Drive.race.active?Slot-1:-1);
            VehicleBody.Update(Drive.damage[Slot],Drive.dents[Slot],Brake,!Player && Drive.trafficHazard(Slot-1),
                Drive.demo || Drive.hasDriver(Slot),Player && !Drive.parked);
        }else{
            CoupeBody->Update(Drive.damage[Slot],Drive.dents[Slot]);
            if(Paint){
                const auto Irr=Probes.sample({P.x,P.y,.85+(Player?Drive.elevation:Plane.height)});

                Paint->SetVectorParameterValue(TEXT("PortIrradiance"),FLinearColor(Irr.x,Irr.y,Irr.z));
                Paint->SetVectorParameterValue(TEXT("PortStation"),ReflectionFrame(P,Drive.wharf));
                if(Cockpit)Cockpit->Update(Drive,Slot,*CoupeBody,DriverBody.Get());
            }
            if(Paint && Braking!=Brake){
                Braking=Brake;
                Paint->SetScalarParameterValue(TEXT("EmissivePower"),Brake?8.f:1.35f);
            }
        }
        const double Spin=FMath::Fmod(-(Player?Drive.wheel:Drive.trafficWheel(Slot-1))*180/bw::pi,360.);
        const double Turn=(Player?Drive.steerAngle:Drive.trafficSteer(Slot-1))*180./bw::pi;
        for(int k=0;k<4;k++){
            auto* Rim=Wheels[Id][k];
            const auto Bounds=Rim->GetStaticMesh()->GetBoundingBox();
            const bool Flip=Bounds.GetCenter().Y*(k%2?1.:-1.)>0;
            auto MountPoint=Rim->GetRelativeLocation();
            MountPoint.Z=(Player?Drive.ride.wheelZ[k]:Plane.wheelZ[k])*100.-(Id?.899:1.)*Bounds.Min.Z;
            Rim->SetRelativeLocationAndRotation(MountPoint,FRotator(Flip?-Spin:Spin,(Flip?180.:0.)+(k<2?Turn:0.),0.));
        }
    }
    constexpr double ToDeg=180./bw::pi;
    for(int i=0;i<Objects.Num();i++){
        const auto& Object=Drive.props[i];
        if(FrameCount && Object.pose.x==Object.home.x && Object.pose.y==Object.home.y &&
           Objects[i]->GetComponentLocation().Equals(FVector(Object.home.x*100,Object.home.y*100,Object.elevation*100),.001))continue;
        const auto& P=Object.pose;
        constexpr double Widths[]={.36,.36,.36,.30,.10,.10,.21,.35,.30,.53};
        const double Z=Object.elevation+Object.lift+std::abs(std::sin(Object.tilt))*Widths[bw::streetObjects()[i].kind];
        const FQuat Roll=FRotator(0,(P.yaw+Object.fallAxis)*ToDeg,Object.tilt*ToDeg).Quaternion()
                          *FRotator(0,-Object.fallAxis*ToDeg,0).Quaternion();
        FVector Pivot(P.x*100,P.y*100,Z*100);
        if(Object.halfHeight>0.){
            // Authored geometry starts at the base. Keep the projected
            // midpoint at the solver centre even when the drum is flat.
            const FVector Axis=Roll.RotateVector(FVector::UpVector);
            Pivot.X-=100.*Axis.X*Object.halfHeight;
            Pivot.Y-=100.*Axis.Y*Object.halfHeight;
        }
        Objects[i]->SetWorldLocationAndRotation(Pivot,Roll);
    }
    if(QuayBirds)QuayBirds->Move(Drive.time);
    if(Water)Water->Tick(Boats,Drive.time,Follow->GetComponentLocation(),Follow->GetForwardVector());
    for(auto* PCC:{Streetcar,InboundPCC})
        if(PCC && PCC->IsVisible()!=(!Drive.race.active && !Drive.demo))
            PCC->SetVisibility(!Drive.race.active && !Drive.demo,true);
    if(Drive.wharf){
        for(int Axis=0;Axis<2;++Axis){
            const auto Active=bw::wharfSignals::aspect(Drive.time,Axis!=0,Drive.demo || Drive.race.active);
            for(int Lamp=0;Lamp<3;++Lamp){
                auto* Light=Signals[Axis][Lamp];
                const bool On=Lamp==int(Active);
                if(Light && Light->IsVisible()!=On)Light->SetVisibility(On);
            }
        }
    }
    if(Drive.wharf && Rotor){
        namespace Star=bw::wharf::star;
        Rotor->SetWorldLocationAndRotation(WorldPoint(Star::hub()),FRotator(0,Star::yaw*ToDeg,-Star::phase(Drive.time)*ToDeg));
        for(int i=0;i<Star::count;++i)
            Pods[i]->SetWorldLocationAndRotation(WorldPoint(Star::world(Star::pivot(i,Drive.time))),FRotator(0,Star::yaw*ToDeg,0));
    }else if(Rotor){
        Rotor->SetWorldLocationAndRotation(WorldPoint(bw::wheelHub()),FRotator(0,bw::wheelYaw*ToDeg,-bw::wheelPhase(Drive.time)*ToDeg));
        for(int i=0;i<bw::gondolaCount;i++)
            if(Pods[i])Pods[i]->SetWorldLocationAndRotation(WorldPoint(bw::gondolaPivot(i,Drive.time)),FRotator(0,bw::wheelYaw*ToDeg,0));
    }
    ++FrameCount;
    const auto Eye=Follow->GetComponentLocation();
    const auto Forward=Follow->GetForwardVector();
    #include "WharfWindow.inl"
    for(auto* RoadMaterial:{WetStreet,WetSetts})if(RoadMaterial)FBWWetStreet::Update(RoadMaterial,Drive,Probes,Eye,Forward,Quality,Foot,DriverMotion,
        !Drive.demo && !Drive.parked && (Input.pedal*Drive.speed<0 || Drive.handbrake>.1));
    for(int i=0;i<bw::Drive::maxPeople;++i){
        const int Style=bw::Drive::personStyle(i);
        if(i>=bw::Drive::replayWalkers){
            const bool Present=i<Drive.peopleCount();
            if(Present && !People[i]){
                const int Look=bw::walkerLook(Style);
                const auto Asset=FString::Printf(TEXT("/Game/Materials/Crowd/M_Inhabitant%d.M_Inhabitant%d"),Look,Look);
                auto Person=MakeShared<FBWPerson>();
                Person->Probes=&Probes;
                if(Person->Init(DistrictActor,Look,LoadObject<UMaterialInterface>(nullptr,*Asset),64+i))
                    People[i]=Person;
            }
            if(People[i])People[i]->Show(Present);
            if(!Present)continue;
        }
        if(!People[i])continue;
        const auto P=Drive.personPose(i);
        const double Dx=P.x-Eye.X*.01,Dy=P.y-Eye.Y*.01;
        // Root motion runs every frame. Stagger distant skinning work only.
        if(People[i]->ShouldPose(FrameCount,i,Dx*Dx+Dy*Dy,Dx*Forward.X+Dy*Forward.Y,Drive.wharf))
            People[i]->Pose(bw::personGait(Drive,i),Drive.time,Style,i==Portrait,Eye);
        else People[i]->Move(P,Drive.personGround(i));
    }
    const int Period=FMath::Clamp(FMath::RoundToInt(.22f/FMath::Max(Seconds,.001f)),3,24);
    bw::GuestFocus Focus;
    if(Drive.wharf){
        for(int i=0;i<Guests.Num();i++){
            const double Dx=Places[i].X-Eye.X*.01,Dy=Places[i].Y-Eye.Y*.01;
            Focus.consider(i,Dx*Dx+Dy*Dy,Dx*Forward.X+Dy*Forward.Y,Guests[i]->GuestClock.focused);
        }
    }
    for(int i=0;i<Guests.Num();i++){
        const auto& P=Places[i];
        const double Dx=P.X-Eye.X*.01,Dy=P.Y-Eye.Y*.01;
        // Preserve nearby moving shadows behind the camera in the low sun.
        const double Range2=Dx*Dx+Dy*Dy;
        if(Range2>=24.*24. || Dx*Forward.X+Dy*Forward.Y<=-14.)continue;
        const bool Reacting=Guests[i]->Observe(Drive,16+i);
        if(Drive.wharf){
            if(Guests[i]->GuestClock.sample(Drive.time,FrameCount,i,Focus.has(i),Reacting,Range2))
                Guests[i]->Idle(Drive.time,16+i,true);
        }else{
            const int Interval=Reacting && Range2<14.*14.?FMath::Max(1,Period/3):Period;
            if((i+FrameCount)%Interval==0)Guests[i]->Idle(Drive.time,16+i,false);
        }
    }
    // Measure wall-clock tick intervals separately from capped simulation time.
    const double Now=FPlatformTime::Seconds();
    if(LastFrame>0){
        Stats.add(Now-LastFrame);
        Window.add(Now-LastFrame);
#if PLATFORM_IOS
        const uint32 Cycles=RHIGetGPUFrameCycles();
        if(Cycles)GpuWindow.add(FPlatformTime::ToSeconds(Cycles));
#endif
    }
    LastFrame=Now;
    const bool Finished=BenchmarkSeconds>0 && Stats.elapsed>=BenchmarkSeconds;
    if(Window.elapsed>=5 || Finished){
        const int Heat=int(FPlatformMisc::GetDeviceThermalState());
        const int GpuP95=GpuWindow.frames?GpuWindow.p95():0;
        const FString Row=FString::Printf(TEXT("%s,%.3f,%.2f,%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%d,%d,%d%s\n"),
            Drive.demo?TEXT("replay"):Foot.active?TEXT("walk"):TEXT("manual"),Stats.elapsed,Stats.frames/Stats.elapsed,
            Stats.p95(),Stats.slow,Drive.hits,Window.elapsed,Window.frames,Window.p95(),Window.slow,
            PLATFORM_IOS?Quality.fps():0,Quality.scale,Heat,GpuWindow.frames,GpuP95,*BWReplayStats(ReplayViews,W,H,BenchmarkSeconds));
        if(!FFileHelper::SaveStringToFile(Row,*LogFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){
            UE_LOG(LogTemp,Error,TEXT("Failed to append to %s"),*LogFile);
        }
#if PLATFORM_IOS
        if(!Finished && !External && Quality.evaluate(Window.frames,Window.elapsed,Window.p95(),Heat,
                GpuWindow.frames*2>=Window.frames?GpuP95:0))
            ApplyQuality();
        if(Stats.elapsed<=35. || Drive.demo)
            UE_LOG(LogTemp,Display,TEXT("Breakwater iOS: %.1f s | %.2f ticks/s | p95 %d ms | %.1f m/s | gear %d"),
                Stats.elapsed, Window.frames/FMath::Max(.001,Window.elapsed),Window.p95(), Drive.speed, Drive.gear);
#endif
        Window={};GpuWindow={};
        if(Finished && TouchBenchmark){
            RunSummary=FString::Printf(TEXT("20 MIN COMPLETE    %.2f FPS    P95 %d ms    %d HITCHES"),
                Stats.frames/Stats.elapsed,Stats.p95(),Stats.slow);
            TouchBenchmark=false;
            BenchmarkSeconds=0;
            ReplayViews.Reset();
            Drive.showcase=false;
            StartLog();
        }else if(Finished) FPlatformMisc::RequestExit(false);
    }
}
void AHarborOverlay::DrawHUD(){
    Super::DrawHUD();
    auto* Car=Cast<AHarborCar>(GetOwningPawn());
    if(!Car||!Canvas) return;
    if(FScreenshotRequest::IsScreenshotRequested() && !Car->ReviewTouchHUD) return;
    const auto* View=Canvas->SceneView;
    const FIntPoint Output=View?View->UnscaledViewRect.Size():FIntPoint(Canvas->SizeX,Canvas->SizeY);
#if !UE_BUILD_SHIPPING
    // Read the applied view family, not just the configured defaults.
    // Dynamic resolution can go lower than its reported upper bound.
    if(View && View->Family){
        static FIntPoint LastOutput(0,0);
        if(LastOutput!=Output && View->Family->GetScreenPercentageInterface()){
            LastOutput=Output;
            const auto Limits=View->Family->GetScreenPercentageInterface()->GetResolutionFractionsUpperBound();
            UE_LOG(LogTemp,Display,TEXT("Breakwater view %dx%d AA=%s primaryLimit=%.2f%% secondary=%.2f%%"),
                Output.X,Output.Y,GetShortAntiAliasingName(View->AntiAliasingMethod),
                100.*Limits[GDynamicPrimaryResolutionFraction],100.*View->Family->SecondaryViewFraction);
        }
    }
#endif
    const float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(H/540.f,W/960.f);
    using HarborHUD::Label;
    const FLinearColor Ink(.005,.011,.019,.80),Accent(1.,.39,.085),White(.99,.985,.96);
    auto Text=[&](const FString& Str,float X,float Y,float Scale,FLinearColor Tint){
        Label(Str,11.f*Scale*S,Tint).Paint(Canvas,X,Y,false);
    };
    auto Center=[&](const FString& Str,float X,float Y,float Size,FLinearColor Color){
        Label Item(Str,11.f*Size*S,Color);
        Item.EnableShadow(FLinearColor(0,0,0,.75f),FVector2D(0,FMath::Max(1,FMath::RoundToInt(S))));
        Item.Paint(Canvas,X,Y);
    };
    auto Panel=[&](float X,float Y,float Width,float Height,float Radius){
        HarborHUD::Round(Canvas,X,Y,Width,Height,Radius,Ink);
        HarborHUD::Round(Canvas,X,Y,Width,Height,Radius,FLinearColor(1,1,1,.26),1.1f*S);
    };
    const auto& D=Car->Drive;
    const bool Close=Car->Portrait>=0;
    const bool Walking=Car->Foot.active;
    if(!Car->FootHint.IsEmpty()){
        // Preserve dialogue contrast against the sky and bright shopfronts.
        Label Hint(Car->FootHint,14*S,White);
        const FVector2D Size=Hint.Measure();
        Panel(W*.5f,H*.23f,Size.X+40*S,Size.Y+18*S,15*S);
        Hint.Paint(Canvas,W*.5f,H*.23f);
    }
    if(Walking && !Car->StealAvailable){
        const auto& P=Car->Foot.pose;
        // Reuse the parked-car compass for a nearby takeover opportunity.
        // It still points to the current ride when traffic is moving.
        int Slot=0;
        double Best=18.;
        for(int i=1;i<=6;++i)if(D.isTheft(i) && D.readyToEnter(i)){
            const auto Other=D.trafficPose(i-1);
            const double Distance=std::hypot(Other.x-P.x,Other.y-P.y);
            if(Distance<Best && bw::OnFoot::connected(bw::physics::at(P),bw::physics::at(Other),D.wharf)){
                Best=Distance;
                Slot=i;
            }
        }
        if(Slot || !Car->EnterAvailable){
            const auto Target=Slot?D.trafficPose(Slot-1):D.car;
            const double DX=Target.x-P.x,DY=Target.y-P.y;
            const double Angle=std::atan2(DY,DX)-P.yaw;
            const float X=W*.5,Y=H-49*S;
            Panel(X,Y,190*S,38*S,19*S);
            const FVector2D Direction(std::sin(Angle),-std::cos(Angle));
            for(int Sign:{-1,1}){
                FVector2D Tip=FVector2D(X-76*S,Y)+Direction*(8*S);
                FVector2D Base=Tip-Direction*(14*S)+FVector2D(-Direction.Y,Direction.X)*(Sign*6*S);
                DrawLine(Tip.X,Tip.Y,Base.X,Base.Y,Accent,2.5*S);
            }
            Center(FString::Printf(TEXT("%s  %.0f m"),Slot?TEXT("STEAL CAR"):TEXT("MY CAR"),std::hypot(DX,DY)),X+11*S,Y,1.1,White);
        }
    }else if(!Close && !Walking && !D.race.finished()){
        const float Base=H-82*S,X=W*.5f;
        Panel(X,Base+26*S,178*S,52*S,16*S);
        const int MPH=int(FMath::Abs(D.speed)*2.237);
        Center(FString::Printf(TEXT("%02d"),MPH),X-48*S,Base+21*S,2.22,White);
        Center(TEXT("MPH"),X+1*S,Base+24*S,1.,White);
        Center(D.gear<0?FString(TEXT("R")):FString::Printf(TEXT("D%d"),D.gear),
            X+54*S,Base+21*S,1.44,D.shift>0?White:Accent);
        for(int i=0;i<22;i++){
            const auto Tint=i*7200<22*D.rpm?(i>=19?FLinearColor(1,.06,.03):Accent):FLinearColor(.36,.38,.4,.52);
            DrawRect(Tint,X+(-72+i*6.55f)*S,Base+41*S,5.15*S,2.6*S);
        }
        if(!D.wharf && bw::gravel(D.car.x,D.car.y))Center(TEXT("GRAVEL"),X,Base-15*S,1.12,White);
        else if(D.speed>6 && FMath::Abs(D.slip)>.13)
            Center(FString::Printf(TEXT("SLIDE   %d°"),int(FMath::Abs(D.slip)*180/bw::pi)),X,Base-15*S,1.15,Accent);
    }
    using Menu=bw::MenuLayout;
    const Menu Layout(W/H);
    enum class Icon { None,Reset,Camera,Exit,Play,Next,Drive,Flag };
    auto Tag=[&](float Fraction,const FString& Caption,Icon Symbol=Icon::None){
        const float X=W*Fraction,Y=H*Menu::y;
        const bool HasIcon=Symbol!=Icon::None;
        const float Size=HasIcon?13.f:11.f;
        Label Item(Caption,Size*S,White);
        const float Span=Item.Measure().X+(HasIcon?30*S:0);
        Panel(X,Y,FMath::Max(float(Layout.width*W),Span+24*S),Layout.height*H,Layout.height*H*.5f);
        Item.Paint(Canvas,X+(HasIcon?15*S:0),Y);
        if(!HasIcon)return;
        const float CX=X-Span*.5f+10*S;
        auto Line=[&](float A,float B,float C,float E){
            DrawLine(CX+A*S,Y+B*S,CX+C*S,Y+E*S,Accent,2.35f*S);
        };
        auto Arc=[&](float R,float A,float B){
            for(int I=0;I<32;I++){
                const float P=A+(B-A)*I/32,Q=A+(B-A)*(I+1)/32;
                Line(R*FMath::Cos(P),R*FMath::Sin(P),R*FMath::Cos(Q),R*FMath::Sin(Q));
            }
        };
        switch(Symbol){
        case Icon::Reset:
            Arc(8,-2.74f,2.40f);
            Line(-7.5,-9,-7.5,-2);Line(-8.5,-2,-1,-2);
            break;
        case Icon::Camera:
            HarborHUD::Round(Canvas,CX,Y,21*S,14*S,3*S,Accent,2*S);
            Arc(3.6,0,2*PI);Line(-4,-9,4,-9);
            break;
        case Icon::Exit:
            Line(0,-9,-8,-9);Line(-8,-10,-8,10);Line(-8,9,0,9);
            Line(-3,0,10,0);Line(4,-6,10,0);Line(4,6,10,0);
            break;
        case Icon::Play:
        case Icon::Next:
            Line(-6,-9,-6,9);Line(-6,-8,7,0);Line(7,0,-6,8);
            if(Symbol==Icon::Next)Line(10,-9,10,9);
            break;
        case Icon::Drive:
            Arc(9,0,2*PI);Line(-9,-2,9,-2);Line(0,-2,0,9);
            break;
        case Icon::Flag:
            Line(-8,10,-8,-10);
            for(int Row=0;Row<3;++Row)for(int Col=0;Col<4;++Col)
                if((Col+Row)%2==0)DrawRect(Accent,CX+(-7+4*Col)*S,Y+(-10+4*Row)*S,4*S,4*S);
            break;
        case Icon::None:break;
        }
    };
    if(D.demo){
        Panel(W*.065+128*S,H*.099+6*S,256*S,52*S,14*S);
        Text(FString::Printf(TEXT("REPLAY   %.1f FPS    P95 %d ms"),Car->Stats.frames/FMath::Max(.001,Car->Stats.elapsed),Car->Stats.p95()),W*.065+12*S,H*.099-13*S,.99,White);
        Text(FString::Printf(TEXT("VIEWPORT   %d x %d"),Output.X,Output.Y),W*.065+12*S,H*.099+6*S,.94,White);
    }
    #include "RaceHUD.inl"
    if(PLATFORM_IOS || Car->ReviewTouchHUD){
    if(bw::tv::connected())return;
#if PLATFORM_IOS && !UE_BUILD_SHIPPING
    if(D.demo && W>=1.7f*H){
        if(Car->Testing()){
            const int Remaining=Car->SecondsLeft();
            Tag(Menu::test,FString::Printf(TEXT("%02d:%02d"),Remaining/60,Remaining%60));
            Tag(Menu::exit,FString::Printf(TEXT("%d FPS   %d%%"),Car->Quality.fps(),Car->Quality.scale));
            Tag(Menu::replay,TEXT("CANCEL"));
            return;
        }
        Tag(Menu::test,TEXT("TEST 20 MIN"));
        if(!Car->RunSummary.IsEmpty()){
            Panel(W*.5f,H*.21f,480*S,34*S,14*S);
            Center(Car->RunSummary,W*.5,H*.21,1.08,White);
        }
    }
#endif
    if(D.demo)Tag(Menu::exit,FString::Printf(TEXT("%s   %d%%"),Car->Quality.fast?TEXT("FAST 60"):TEXT("QUALITY 30"),Car->Quality.scale));
    if(!D.demo){
        Tag(Menu::reset,D.race.active?TEXT("Retry"):Close?TEXT("Drive"):TEXT("Reset"),Close?Icon::Drive:Icon::Reset);
        if(Car->CanRace())Tag(Menu::race,TEXT("Race"),Icon::Flag);
        if(Car->ExitAvailable)Tag(Menu::exit,TEXT("Exit car"),Icon::Exit);
        if(Walking && D.wharf)
            Tag(Menu::street,Car->FirstPerson?TEXT("Follow"):TEXT("Eyes"),Icon::Camera);
        if(!D.race.active && !Walking && FMath::Abs(D.speed)<.2)
            Tag(Menu::street,Close?(Car->Portrait==7?TEXT("Drive"):TEXT("Next")):TEXT("Street"),
                Close?(Car->Portrait==7?Icon::Drive:Icon::Next):Icon::Camera);
        if(!Close && !D.race.finished()){
            const float R=Car->Touch.radius*H;
            const FLinearColor Pearl(.97,.96,.92,.62);
            auto Ring=[&](float X,float Y,float Radius,float Width,FLinearColor Color){
                HarborHUD::Round(Canvas,X,Y,2*Radius,2*Radius,Radius,Color,Width);
            };
            auto Disc=[&](float X,float Y,float Radius,FLinearColor Color){
                HarborHUD::Round(Canvas,X,Y,2*Radius,2*Radius,Radius,Color);
            };
            auto Pad=[&](const bw::Stick& Stick,bool Gas){
                const float X=Stick.x*W,Y=Stick.y*H,TX=Stick.thumbX*W,TY=Stick.thumbY*H;
                Disc(X,Y,R,FLinearColor(.003,.006,.012,.36));
                Ring(X,Y,R,S*1.6,Stick.active?Accent:Pearl);
                if(Walking){
                    if(Car->Touch.running)Ring(X,Y,R*1.07f,S*3,Accent);
                    DrawLine(X,Y-.7*R,X,Y+.7*R,Pearl,S);
                    DrawLine(X-.7*R,Y,X+.7*R,Y,Pearl,S);
                    Center(Car->Touch.running?TEXT("SPRINT"):TEXT("MOVE"),X,Y-1.23*R,1.04,White);
                    if(!Stick.active)Center(TEXT("EDGE TO RUN"),X,Y+1.23*R,1.,White);
                }else if(Gas){
                    DrawLine(X,Y-.71*R,X,Y+.71*R,Pearl,S);
                    DrawLine(X,Y+.48*R,X,Y+.81*R,Car->Touch.driftReady?Accent:Pearl,3*S);
                    Center(TEXT("GAS"),X,Y-1.24*R,1.04,White);
                    const bool Ready=Car->Touch.driftReady || Car->Touch.sliding;
                    const TCHAR* Label=Car->Touch.sliding?TEXT("DRIFT"):Ready?TEXT("BRAKE TO DRIFT"):TEXT("BRAKE / R");
                    Center(Label,X,Y+1.23*R,1.04,Ready?Accent:White);
                }else{
                    DrawLine(X-.74*R,Y,X+.74*R,Y,Pearl,S);
                    for(int k:{-1,1})for(int j:{-1,1})
                        DrawLine(X+k*R*.78,Y,X+k*R*.62,Y+j*R*.14,White,2*S);
                }
                Disc(TX,TY,R*.35f,Stick.active?Accent:Pearl);
                Ring(TX,TY,R*.36f,1.5*S,White);
            };
            Pad(Car->Touch.left,false);
            if(Walking){
                const bw::WalkLayout WalkButtons(W/H);
                for(const auto& Button:WalkButtons.buttons){
                    const bool Talk=Button.key==bw::WalkKey::Talk;
                    const bool Ready=Talk?Car->TalkAvailable:Car->EnterAvailable;
                    const bool Pressed=(Car->Touch.heldActions&unsigned(Button.key))!=0;
                    const TCHAR* Caption=Talk?TEXT("TALK"):Car->StealAvailable?TEXT("STEAL"):TEXT("ENTER");
                    const float X=W*Button.x,Y=H*Button.y,B=H*Button.radius;
                    const auto Tint=Pressed?Ink:Ready?White:Pearl;
                    Disc(X,Y,B,Pressed?Accent:Ink);
                    Ring(X,Y,B,(Ready?3.f:1.5f)*S,Pressed?White:Ready?Accent:Pearl);
                    if(Pressed)Ring(X,Y,B+5*S,2*S,Accent);
                    Button.icon([&](double Ax,double Ay,double Bx,double By){
                        DrawLine(X+B*Ax,Y+B*Ay,X+B*Bx,Y+B*By,Tint,2.5*S);
                    });
                    Center(Caption,X,Y+B*.43f,1.05,Tint);
                }
                if(!Car->Touch.panning && !Car->Touch.left.active && !Car->Touch.heldActions && Car->FootHint.IsEmpty())
                    Center(TEXT("DRAG TO LOOK"),W*.71f,H*.445f,1.04,Pearl);
            }else{
                Pad(Car->Touch.right,true);
                if(!D.race.active && !Car->Touch.panning && FMath::Abs(D.speed)<.2)
                    Center(TEXT("DRAG TO LOOK"),W*.5f,H*.73f,1.04,Pearl);
            }
        }
    }
    const bool ReturnToDrive=D.demo || D.race.active;
    Tag(Menu::replay,ReturnToDrive?TEXT("Drive"):TEXT("Replay"),ReturnToDrive?Icon::Drive:Icon::Play);
    return;
    }
    if(Walking){
        if(Car->EnterAvailable)Tag(.5,Car->StealAvailable?TEXT("E   STEAL CAR"):TEXT("E   ENTER CAR"));
        Center(D.wharf?TEXT("WASD   MOVE      SHIFT   RUN      C   VIEW"):TEXT("WASD   MOVE      SHIFT   RUN      MOUSE   LOOK"),W*.215,H-49*S,1.06,White);
        Tag(.80,TEXT("Q   TALK"));
        return;
    }
    if(D.race.active){
        Tag(Menu::reset,TEXT("R   RETRY"));
        Tag(Menu::replay,TEXT("B   DRIVE"));
        return;
    }
    if(Car->CanRace())Tag(.32,TEXT("F   RACE"),Icon::Flag);
    if(Car->ExitAvailable)Tag(.5,TEXT("E   EXIT CAR"));
    if(!D.demo)Tag(.135,Close?TEXT("C   NEXT"):TEXT("C   STREET"));
    if(!Close)Center(TEXT("S + TURN   DRIFT     DRAG   LOOK     B   REPLAY     R   RESET"),W*.79,H-42*S,1.06,White);
}
