#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyWorld.generated.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UDirectionalLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UStaticMeshComponent;

UCLASS()
class ARallyWorld : public AActor
{
    GENERATED_BODY()
public:
    ARallyWorld();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void BuildAll();
    float HeightAt(float X, float Y) const;
    float RoadHeightAt(float X, float Y) const;
    bool IsOnRoad(float X, float Y, float* OutDist = nullptr, int32* OutIndex = nullptr) const;
    FVector CenterAt(int32 Index) const;
    FVector TangentAt(int32 Index) const;
    float SurfaceZ(float X, float Y) const;
    float GripAt(float X, float Y) const;
    bool IsWet(float X, float Y) const;
    float LapLength() const { return LapLen; }
    int32 NumPoints() const { return Center.Num(); }
    FVector StartLocation() const;
    float StartYaw() const;
private:
    void BuildSpline();
    void BuildSky();
    void BuildTerrain();
    void BuildRoad();
    void BuildVillage();
    void BuildVegetation();
    void BuildWater();
    void BuildProps();
    float BaseHeight(float X, float Y) const;
    float RoadProfileZ(int32 Index) const;
    float DistToRoad(float X, float Y, int32* OutIndex) const;
    bool InVillage(float X, float Y) const;
    bool NearRiver(float X, float Y) const;
    float RiverZ() const { return -260.f; }
    bool bBuilt = false;
    TArray<FVector> Center;
    TArray<FVector> Tangent;
    TArray<float> CumLen;
    float LapLen = 0.f;
    float TimeSec = 0.f;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> TerrainMesh;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RoadMesh;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> VillageMesh;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> WaterMesh;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Sky;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trunks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Canopies;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Pines;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bushes;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Grass;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rocks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Posts;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Birds;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> People;
    TArray<FVector> BirdBase;
    TArray<float> BirdPhase;
    TArray<FVector> PeopleBase;
    TArray<float> PeoplePhase;
};
