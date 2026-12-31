#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RallyCar.generated.h"
class ARallyWorld;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class URallyEngineSynth;
struct FRallyDrive { float Throttle = 0.f; float Brake = 0.f; float Steer = 0.f; bool bHand = false; };
UCLASS()
class ARallyCar : public APawn
{
    GENERATED_BODY()
public:
    ARallyCar();
    void Init(ARallyWorld* InTerrain);
    virtual void Tick(float DeltaSeconds) override;
    void ResetToTrack(int32 Index);
    void ResetNearest();
    void ToggleCamera() { bHood = !bHood; }
    FRallyDrive Drive;
    bool bFrozen = true;
    bool bHalted = false;
    float SpeedKmh = 0.f;
    float Rpm = 900.f;
    int32 Gear = 1;
private:
    void BuildBody();
    void Simulate(float Dt);
    void UpdateVisuals(float Dt);
    UPROPERTY() TObjectPtr<ARallyWorld> Terrain;
    UPROPERTY() TObjectPtr<USceneComponent> Body;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Hubs;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Spins;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Dust;
    UPROPERTY() TObjectPtr<URallyEngineSynth> Synth;
    static constexpr int32 DustN = 90;
    TArray<FVector> DustPos;
    TArray<float> DustAge;
    int32 DustNext = 0;
    float DustTimer = 0.f;
    FVector Pos = FVector::ZeroVector;
    FVector CamPos = FVector::ZeroVector;
    FVector2D Vel = FVector2D::ZeroVector;
    float Yaw = 0.f, YawRate = 0.f, Vz = 0.f, PrevTarget = 0.f, Pitch = 0.f, Roll = 0.f, Spin = 0.f, SteerVis = 0.f;
    bool bHood = false;
};
