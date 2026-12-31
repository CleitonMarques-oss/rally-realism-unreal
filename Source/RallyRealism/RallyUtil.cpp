#include "RallyUtil.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace RallyUtil
{
UMaterialInterface* Mat(UObject* Outer, bool bVertexColor)
{
    const TCHAR* Path = bVertexColor ? TEXT("/Game/Rally/M_RallyVC.M_RallyVC") : TEXT("/Game/Rally/M_Rally.M_Rally");
    if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Path)) return M;
    if (bVertexColor) { if (UMaterialInterface* V = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/VertexColorMaterial.VertexColorMaterial"))) return V; if (UMaterialInterface* V = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"))) return V; } return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}
UMaterialInterface* MatTranslucent(UObject* Outer)
{
    return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultParticleMaterial.DefaultParticleMaterial"));
}
static UStaticMesh* LoadMesh(const TCHAR* Path) { return LoadObject<UStaticMesh>(nullptr, Path); }
UStaticMesh* UnitCube() { return LoadMesh(TEXT("/Engine/BasicShapes/Cube.Cube")); }
UStaticMesh* UnitSphere() { return LoadMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")); }
UStaticMesh* UnitCylinder() { return LoadMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); }
UStaticMesh* UnitCone() { return LoadMesh(TEXT("/Engine/BasicShapes/Cone.Cone")); }

void FMeshBuilder::Tri(const FVector& A, const FVector& B, const FVector& Cc, const FLinearColor& Col)
{
    const int32 Base = V.Num();
    FVector Nrm = FVector::CrossProduct(B - A, Cc - A);
    Nrm = Nrm.IsNearlyZero() ? FVector::UpVector : Nrm.GetSafeNormal();
    V.Add(A); V.Add(B); V.Add(Cc);
    T.Add(Base); T.Add(Base + 1); T.Add(Base + 2);
    for (int32 i = 0; i < 3; ++i) { N.Add(Nrm); C.Add(Col); }
    UV.Add(FVector2D(A.X, A.Y) * 0.001f); UV.Add(FVector2D(B.X, B.Y) * 0.001f); UV.Add(FVector2D(Cc.X, Cc.Y) * 0.001f);
}
void FMeshBuilder::Quad(const FVector& A, const FVector& B, const FVector& Cc, const FVector& D, const FLinearColor& Col)
{
    Tri(A, B, Cc, Col); Tri(A, Cc, D, Col);
}
void FMeshBuilder::Box(const FVector& Center, const FVector& Half, float YawDeg, const FLinearColor& Col)
{
    const float Y = FMath::DegreesToRadians(YawDeg);
    const FVector F(FMath::Cos(Y), FMath::Sin(Y), 0.f), R(-FMath::Sin(Y), FMath::Cos(Y), 0.f), U(0.f, 0.f, 1.f);
    auto P = [&](float sx, float sy, float sz) { return Center + F * (sx * Half.X) + R * (sy * Half.Y) + U * (sz * Half.Z); };
    Quad(P(-1,-1,1), P(1,-1,1), P(1,1,1), P(-1,1,1), Col);
    Quad(P(1,-1,-1), P(-1,-1,-1), P(-1,1,-1), P(1,1,-1), Col);
    Quad(P(1,-1,-1), P(1,-1,1), P(-1,-1,1), P(-1,-1,-1), Col);
    Quad(P(-1,1,-1), P(-1,1,1), P(1,1,1), P(1,1,-1), Col);
    Quad(P(1,1,-1), P(1,1,1), P(1,-1,1), P(1,-1,-1), Col);
    Quad(P(-1,-1,-1), P(-1,-1,1), P(-1,1,1), P(-1,1,-1), Col);
}
void FMeshBuilder::Prism(const FVector& Center, float HalfX, float HalfY, float ZBase, float ZTop, float YawDeg, const FLinearColor& Col)
{
    const float Y = FMath::DegreesToRadians(YawDeg);
    const FVector F(FMath::Cos(Y), FMath::Sin(Y), 0.f), R(-FMath::Sin(Y), FMath::Cos(Y), 0.f);
    auto P = [&](float sx, float sy, float z) { return Center + F * (sx * HalfX) + R * (sy * HalfY) + FVector(0.f, 0.f, z); };
    const FVector A = P(-1,-1,ZBase), B = P(1,-1,ZBase), Cc = P(1,1,ZBase), D = P(-1,1,ZBase);
    const FVector E = P(-1,0,ZTop), G = P(1,0,ZTop);
    Quad(A, B, G, E, Col); Quad(Cc, D, E, G, Col);
    Tri(B, Cc, G, Col); Tri(D, A, E, Col);
    Quad(B, A, D, Cc, Col);
}
void FMeshBuilder::Finish(UProceduralMeshComponent* Mesh)
{
    Mesh->CreateMeshSection_LinearColor(0, V, T, N, UV, C, TArray<FProcMeshTangent>(), false);
    Mesh->SetMaterial(0, Mat(Mesh, true));
}
USceneComponent* AddPart(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, const FRotator& Rot)
{
    UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
    C->SetupAttachment(Parent);
    C->SetStaticMesh(Mesh);
    C->SetRelativeLocation(Loc);
    C->SetRelativeRotation(Rot);
    C->SetRelativeScale3D(Scale);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->RegisterComponent();
    if (UMaterialInterface* M = Mat(Owner, false))
    {
        UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, Owner);
        D->SetVectorParameterValue(TEXT("Color"), Col);
        D->SetVectorParameterValue(TEXT("BaseColor"), Col);
        C->SetMaterial(0, D);
    }
    return C;
}
USceneComponent* AddBox(AActor* Owner, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, const FRotator& Rot)
{
    return AddPart(Owner, Parent, UnitCube(), Loc, Scale, Col, Rot);
}
UInstancedStaticMeshComponent* MakeISM(AActor* Owner, UStaticMesh* Mesh, bool bShadow)
{
    UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(Owner);
    ISM->SetupAttachment(Owner->GetRootComponent());
    ISM->SetStaticMesh(Mesh);
    ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ISM->SetCastShadow(bShadow);
    ISM->NumCustomDataFloats = 3;
    ISM->RegisterComponent();
    if (UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mat(Owner, false), Owner)) { D->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.10f, 0.30f, 0.09f)); ISM->SetMaterial(0, D); } else ISM->SetMaterial(0, Mat(Owner, false));
    return ISM;
}
void AddInstance(UInstancedStaticMeshComponent* ISM, const FTransform& Xf, const FLinearColor& Col)
{
    const int32 Idx = ISM->AddInstance(Xf);
    ISM->SetCustomDataValue(Idx, 0, Col.R);
    ISM->SetCustomDataValue(Idx, 1, Col.G);
    ISM->SetCustomDataValue(Idx, 2, Col.B);
}
float Rand01(uint32& State)
{
    State ^= State << 13; State ^= State >> 17; State ^= State << 5;
    return float(State & 0xFFFFFF) / float(0x1000000);
}
float RandRange(uint32& State, float A, float B) { return A + (B - A) * Rand01(State); }
FLinearColor Vary(const FLinearColor& Base, uint32& State, float Amount)
{
    const float K = 1.f + RandRange(State, -Amount, Amount);
    return FLinearColor(FMath::Clamp(Base.R * K, 0.f, 1.f), FMath::Clamp(Base.G * K, 0.f, 1.f), FMath::Clamp(Base.B * K, 0.f, 1.f), Base.A);
}
}

namespace Rally
{
UStaticMesh* Shape(ERallyShape Kind)
{
    switch (Kind)
    {
    case ERallyShape::Sphere: return RallyUtil::UnitSphere();
    case ERallyShape::Cylinder: return RallyUtil::UnitCylinder();
    case ERallyShape::Cone: return RallyUtil::UnitCone();
    default: return RallyUtil::UnitCube();
    }
}
UMaterialInterface* DustMaterial()
{
    if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/M_Dust.M_Dust"))) return M;
    return RallyUtil::MatTranslucent(nullptr);
}
USceneComponent* Group(AActor* Owner, USceneComponent* Parent, const FVector& Loc)
{
    USceneComponent* C = NewObject<USceneComponent>(Owner);
    C->SetupAttachment(Parent);
    C->SetRelativeLocation(Loc);
    C->RegisterComponent();
    return C;
}
USceneComponent* Part(AActor* Owner, USceneComponent* Parent, ERallyShape Kind, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, const FRotator& Rot, float Roughness, float Metallic)
{
    FVector S = Scale;
    if (FMath::Max3(FMath::Abs(S.X), FMath::Abs(S.Y), FMath::Abs(S.Z)) > 20.f) S *= 0.01f;
    USceneComponent* C = RallyUtil::AddPart(Owner, Parent, Shape(Kind), Loc, S, Col, Rot);
    if (UStaticMeshComponent* MC = Cast<UStaticMeshComponent>(C))
    {
        if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(MC->GetMaterial(0)))
        {
            D->SetScalarParameterValue(TEXT("Roughness"), Roughness);
            D->SetScalarParameterValue(TEXT("Metallic"), Metallic);
        }
    }
    return C;
}
}
