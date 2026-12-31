#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyWorld.generated.h"
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
UCLASS()
class ARallyWorld : public AActor
{
    GENERATED_BODY()
public:
    ARallyWorld();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void Build();
    void BuildAll() { Build(); }
    float HeightAt(float X, float Y) const;
    float RoadHeightAt(float X, float Y) const;
    float SurfaceHeightAt(float X, float Y) const;
    float SurfaceZ(float X, float Y) const { return SurfaceHeightAt(X, Y); }
    bool IsOnRoad(const FVector& P, float* OutDist = nullptr) const;
    bool IsOnRoad(float X, float Y, float* OutDist = nullptr, int32* OutIndex = nullptr) const { if (OutIndex) *OutIndex = NearestTrackIndex(FVector(X, Y, 0), OutDist); return IsOnRoad(FVector(X, Y, 0), OutDist); }
    int32 NearestTrackIndex(const FVector& P, float* OutDist = nullptr) const;
    float GripAt(const FVector& P) const;
    float GripAt(float X, float Y) const { return GripAt(FVector(X, Y, 0)); }
    bool IsWet(const FVector& P) const;
    bool IsWet(float X, float Y) const { return IsWet(FVector(X, Y, 0)); }
    bool IsMud(const FVector& P) const { return IsWet(P); }
    bool IsWater(const FVector& P) const { return FMath::Abs(P.Y - (0.42f * P.X - 24000.f)) < 850.f; }
    FTransform StartTransform() const;
    FVector StartLocation() const { return StartTransform().GetLocation(); }
    float StartYaw() const { return StartTransform().Rotator().Yaw; }
    int32 Wrap(int32 Index) const { return Track.Num() ? ((Index % Track.Num()) + Track.Num()) % Track.Num() : 0; }
    FVector CenterAt(int32 Index) const { return Track.Num() ? Track[Wrap(Index)] : FVector::ZeroVector; }
    FVector Dir(int32 Index) const { return Track.Num() > 1 ? (CenterAt(Index + 1) - CenterAt(Index)).GetSafeNormal2D() : FVector::ForwardVector; }
    FVector TangentAt(int32 Index) const { return Dir(Index); }
    FVector Right(int32 Index) const { const FVector D = Dir(Index); return FVector(-D.Y, D.X, 0); }
    FVector Offset(int32 Index, float Lane) const { FVector P = CenterAt(Index) + Right(Index) * Lane; P.Z = SurfaceHeightAt(P.X, P.Y); return P; }
    int32 NumPoints() const { return Track.Num(); }
    void Query(const FVector& P, int32& OutIndex, float& OutDist) const { OutIndex = NearestTrackIndex(P, &OutDist); }
    void Query(float X, float Y, int32& OutIndex, float& OutDist, float& OutZ) const { OutIndex = NearestTrackIndex(FVector(X, Y, 0), &OutDist); OutZ = SurfaceHeightAt(X, Y); }
    float Ground(const FVector& P) const { return SurfaceHeightAt(P.X, P.Y); }
    float Ground(const FVector& P, int32& OutIndex, float& OutDist) const { Query(P, OutIndex, OutDist); return Ground(P); }
    float Ground(float X, float Y) const { return SurfaceHeightAt(X, Y); }
    static constexpr float RoadHalf = 520.f;
    TArray<FVector> Track;
    TArray<FVector> Obstacles;
    TArray<FVector> Dynamic;
    TArray<FVector> Chimneys;
    FVector ChurchPos = FVector(-23400.f, 13200.f, 1200.f);
    int32 VillageIndex = 0;
    float LapLength = 0.f;
private:
    void BuildTrack(); void BuildSky(); void BuildTerrain(); void BuildRoad();
    void BuildVillage(); void BuildVegetation(); void BuildWater(); void BuildProps();
    bool bBuilt = false;
    float Time = 0.f;
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Sky;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Terrain;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Road;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Village;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Water;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trunks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Canopies;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Pines;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bushes;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Grass;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rocks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Posts;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> People;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Birds;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Smoke;
    TArray<FVector> PeopleBase;
    TArray<FVector> BirdBase;
    TArray<FVector> SmokeBase;
};
