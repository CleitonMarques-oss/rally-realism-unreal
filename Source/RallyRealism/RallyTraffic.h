#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyTraffic.generated.h"
class ARallyWorld;
class ARallyCar;
class UInstancedStaticMeshComponent;
USTRUCT()
struct FRallyMover
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Node;
    float S = 0.f; float Sign = 1.f; float Cruise = 900.f; float Speed = 900.f; float Lane = 0.f;
};
UCLASS()
class ARallyTraffic : public AActor
{
    GENERATED_BODY()
public:
    ARallyTraffic();
    void Init(ARallyWorld* InTerrain, ARallyCar* InCar);
    virtual void Tick(float DeltaSeconds) override;
    bool bHalted = false;
private:
    UPROPERTY() TObjectPtr<ARallyWorld> Terrain;
    UPROPERTY() TObjectPtr<ARallyCar> Car;
    UPROPERTY() TArray<FRallyMover> Cars;
    UPROPERTY() TArray<FRallyMover> People;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Birds;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Smoke;
    float Clock = 0.f;
};
