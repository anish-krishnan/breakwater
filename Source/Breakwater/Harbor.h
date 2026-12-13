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
    int Portrait=-1;
    FString FootHint;
    bool ExitAvailable=false, EnterAvailable=false, StealAvailable=false;
    bool PunchAvailable=false, TalkAvailable=false;
    bw::Encounters Actions;
    bool ReviewTouchHUD=false;
private:
    bw::LightProbes Probes;
    void ApplyQuality();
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
    TSharedPtr<struct FBWBody> Panels[7];
    TSharedPtr<struct FBWTraffic> Fleet[6];
    TSharedPtr<struct FBWFootprints> Footprints;
    TArray<TSharedPtr<struct FBWPerson>> Guests;
    TArray<FVector> Places;
    TArray<UProceduralMeshComponent*> Boats,Objects;
    int FrameCount=0;
    UCameraComponent* Follow=nullptr;
    class UPointLightComponent* StreetBounce=nullptr;
    USceneComponent* Actors[7]={};
    class UStaticMeshComponent *Wheels[7][4]={};
    class UMaterialInstanceDynamic* Paint=nullptr;
    bool Braking=false;
    UProceduralMeshComponent *Rotor=nullptr, *Pods[24]={};
    class UAudioComponent* MotorAudio=nullptr;
    bw::MotorState Synth;
    double ChaseYaw=0, Lean=0, Dive=0;
    class USceneComponent* Suspension[7]={};
    TSharedPtr<struct FBWRoadEffects> Effects;
    TSharedPtr<struct FBWWater> Water;
#if WITH_EDITOR
    int32 WalkFrame=-1, EncounterFrame=-1, RoomFrame=-1;
    int32 CaptureStage=0;
    bool ShadowStudy=false, CaptureInteractions=false, RecordMotion=false, SampleMotion=false;
    int32 ScenarioFrame=0;
    int32 LastScene=0, SingleScene=0, LastRequested=0;
#endif
    bw::Timing Window;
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
