#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace RallyUtil
{
    UMaterialInterface* Mat(UObject* Outer, bool bVertexColor);
    UMaterialInterface* MatTranslucent(UObject* Outer);
    UStaticMesh* UnitCube();
    UStaticMesh* UnitSphere();
    UStaticMesh* UnitCylinder();
    UStaticMesh* UnitCone();

    struct FMeshBuilder
    {
        TArray<FVector> V;
        TArray<int32> T;
        TArray<FVector> N;
        TArray<FVector2D> UV;
        TArray<FLinearColor> C;
        void Tri(const FVector& A, const FVector& B, const FVector& Cc, const FLinearColor& Col);
        void Quad(const FVector& A, const FVector& B, const FVector& Cc, const FVector& D, const FLinearColor& Col);
        void Box(const FVector& Center, const FVector& Half, float YawDeg, const FLinearColor& Col);
        void Prism(const FVector& Center, float HalfX, float HalfY, float ZBase, float ZTop, float YawDeg, const FLinearColor& Col);
        void Finish(UProceduralMeshComponent* Mesh);
    };

    USceneComponent* AddBox(AActor* Owner, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, const FRotator& Rot = FRotator::ZeroRotator);
    USceneComponent* AddPart(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, const FRotator& Rot = FRotator::ZeroRotator);
    UInstancedStaticMeshComponent* MakeISM(AActor* Owner, UStaticMesh* Mesh, bool bShadow);
    void AddInstance(UInstancedStaticMeshComponent* ISM, const FTransform& Xf, const FLinearColor& Col);
    float Rand01(uint32& State);
    float RandRange(uint32& State, float A, float B);
    FLinearColor Vary(const FLinearColor& Base, uint32& State, float Amount);
}

enum class ERallyShape : uint8 { Box, Cube, Sphere, Cylinder, Cone };
namespace Rally
{
    UStaticMesh* Shape(ERallyShape Kind);
    UMaterialInterface* DustMaterial();
    USceneComponent* Group(AActor* Owner, USceneComponent* Parent, const FVector& Loc);
    USceneComponent* Part(AActor* Owner, USceneComponent* Parent, ERallyShape Kind, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, const FRotator& Rot = FRotator::ZeroRotator, float Roughness = 0.8f, float Metallic = 0.f);
}
