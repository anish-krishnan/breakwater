#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Drive.h"
#include "MotorState.h"
#include "TouchDrive.h"
#include "OnFoot.h"
#include "DrivingControls.h"
#include "Encounters.h"
#include "PlayerGait.h"
#include "LightProbes.h"
#include "PhoneQuality.h"
#include "CameraLight.h"
#include "Optics.h"
#include "Harbor.generated.h"

class UProceduralMeshComponent;
class UCameraComponent;

UCLASS()
class AHarborMode : public AGameModeBase {
    GENERATED_BODY()
public:
    AHarborMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};

UCLASS()
class AHarborCar : public APawn {
    GENERATED_BODY()
public:
    AHarborCar();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    bw::Drive Drive;
    bw::Timing Stats;
    bw::PhoneQuality Quality;
    bw::TouchDrive Touch;
    bw::OnFoot Foot;
    bool FirstPerson=false;
    int Portrait=-1;
    FString FootHint;
    bool ExitAvailable=false, EnterAvailable=false, StealAvailable=false;
    bool TalkAvailable=false;
    bw::Encounters Actions;
    bool ReviewTouchHUD=false;
    bool CanRace()const{
        return !Drive.race.active && !Drive.demo && !Foot.active && Portrait<0 && FMath::Abs(Drive.speed)<.2;
    }
    bool Testing()const{return BenchmarkSeconds>0;}
    int SecondsLeft()const{return FMath::Max(0,BenchmarkSeconds-int(Stats.elapsed));}
    FString RunSummary;
private:
    bw::LightProbes Probes;
    bw::CameraLight Meter;
    bw::SolarVisibility SunMap;
    bw::Optics CameraOptics;
    TSharedPtr<class FBWReplayViews,ESPMode::ThreadSafe> ReplayViews;
    class UMaterialInstanceDynamic* WetStreet=nullptr;
    class UMaterialInstanceDynamic* WetSetts=nullptr;
    class UMaterialInstanceDynamic* WharfDisplay=nullptr;
    class UMaterialInstanceDynamic* WharfClear=nullptr;
    TArray<FVector> WindowGuests;
    void ApplyQuality();
    void StartLog();
    bool TouchBenchmark=false;
    bw::Clock Timer;
    bool TVInput=false;
    bw::PlayerGait DriverMotion;
    bw::Orbit CameraBoom;
    bw::CarLook CarView;
    bw::CornerBrake BrakeAssist;
    double PortraitTurn=0., PortraitTilt=0.;
    float HintTime=0.f;
    TSharedPtr<struct FBWPerson> People[bw::Drive::maxPeople],DriverBody;
    AActor* DistrictActor=nullptr;
    TSharedPtr<struct FBWBody> CoupeBody;
    TSharedPtr<struct FBWQuayBirds> QuayBirds;
    TSharedPtr<struct FBWCockpit> Cockpit;
    TSharedPtr<struct FBWTraffic> Fleet[bw::Drive::trafficCount];
    TSharedPtr<struct FBWFootprints> Footprints;
    TArray<TSharedPtr<struct FBWPerson>> Guests;
    TArray<FVector> Places;
    TArray<UProceduralMeshComponent*> Boats,Objects;
    int FrameCount=0;
    UCameraComponent* Follow=nullptr;
    class UPointLightComponent* StreetBounce=nullptr;
    USceneComponent* Actors[bw::Drive::vehicleCount]={};
    class UStaticMeshComponent *Wheels[bw::Drive::vehicleCount][4]={};
    class UMaterialInstanceDynamic* Paint=nullptr;
    bool Braking=false;
    UProceduralMeshComponent* RaceMarks=nullptr;
    UProceduralMeshComponent *Streetcar=nullptr,*InboundPCC=nullptr;
    UProceduralMeshComponent* Signals[2][3]={};
    UProceduralMeshComponent *Rotor=nullptr, *Pods[36]={};
    class UAudioComponent* MotorAudio=nullptr;
    bw::MotorState Synth;
    double ChaseYaw=0, Lean=0, Dive=0;
    class USceneComponent* Suspension[bw::Drive::vehicleCount]={};
    TSharedPtr<struct FBWRoadEffects> Effects;
    TSharedPtr<struct FBWWater> Water;
#if WITH_EDITOR
    bool WharfReview=false,WharfReel=false;
    int32 WharfFirst=0,WharfEnd=MAX_int32;
    bool WharfTour=false,WharfFilm=false,WharfLoop=false,WharfBitmap=false;
    FString TourFolder;
    TArray<uint8> TourPCM;
    int32 WalkFrame=-1, EncounterFrame=-1, RoomFrame=-1;
    int32 CaptureStage=0;
    bool ShadowStudy=false, CaptureInteractions=false, RecordMotion=false, SampleMotion=false;
    int32 ScenarioFrame=0;
    int32 LastScene=0, SingleScene=0, LastRequested=0;
#endif
    bw::Timing Window,GpuWindow;
    double LastFrame=0;
    int32 BenchmarkSeconds=0;
    FString LogFile;
};

UCLASS()
class AHarborOverlay : public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
