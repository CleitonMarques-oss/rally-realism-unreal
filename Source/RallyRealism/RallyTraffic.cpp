#include "RallyTraffic.h"
#include "RallyWorld.h"
#include "RallyCar.h"
#include "RallyUtil.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
ARallyTraffic::ARallyTraffic() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
void ARallyTraffic::Init(ARallyWorld* InTerrain, ARallyCar* InCar)
{
    Terrain = InTerrain; Car = InCar;
    const FLinearColor Colors[6] = { {0.6f,0.02f,0.02f}, {0.8f,0.55f,0.02f}, {0.7f,0.7f,0.7f}, {0.02f,0.25f,0.08f}, {0.3f,0.05f,0.35f}, {0.85f,0.25f,0.02f} };
    const FLinearColor Dark(0.015f, 0.015f, 0.018f);
    for (int32 N = 0; N < 6; ++N)
    {
        FRallyMover M;
        M.Node = Rally::Group(this, RootComponent, FVector::ZeroVector);
        M.Sign = N % 3 == 2 ? -1.f : 1.f;
        M.S = 40.f + N * 110.f;
        M.Cruise = M.Speed = 700.f + N * 90.f;
        M.Lane = 230.f * M.Sign;
        Rally::Part(this, M.Node, ERallyShape::Cube, FVector(0, 0, 60), FVector(340, 160, 70), Colors[N], FRotator::ZeroRotator, 0.3f, 0.3f);
        Rally::Part(this, M.Node, ERallyShape::Cube, FVector(-30, 0, 125), FVector(180, 150, 65), Dark, FRotator::ZeroRotator, 0.1f, 0.5f);
        Rally::Part(this, M.Node, ERallyShape::Cube, FVector(-30, 0, 162), FVector(170, 152, 10), Colors[N]);
        for (int32 W = 0; W < 4; ++W) Rally::Part(this, M.Node, ERallyShape::Cylinder, FVector(W < 2 ? 110 : -110, W % 2 ? 80 : -80, 32), FVector(62, 62, 28), Dark, FRotator(0, 0, 90));
        Cars.Add(M);
    }
    for (int32 N = 0; N < 16; ++N)
    {
        FRallyMover M;
        M.Node = Rally::Group(this, RootComponent, FVector::ZeroVector);
        M.S = N < 10 ? Terrain->VillageIndex - 30 + N * 6.f : 4.f + (N - 10) * 3.f;
        M.Cruise = N < 10 ? 0.6f + 0.1f * (N % 4) : 0.f;
        M.Lane = (N % 2 ? 1.f : -1.f) * (N < 10 ? 780.f : 850.f);
        Rally::Part(this, M.Node, ERallyShape::Cylinder, FVector(0, 0, 40), FVector(30, 40, 80), Dark);
        Rally::Part(this, M.Node, ERallyShape::Cylinder, FVector(0, 0, 112), FVector(40, 50, 68), Colors[N % 6]);
        Rally::Part(this, M.Node, ERallyShape::Sphere, FVector(0, 0, 162), FVector(34, 34, 34), FLinearColor(0.45f, 0.24f, 0.13f));
        People.Add(M);
    }
    for (int32 N = 0; N < 14; ++N)
    {
        USceneComponent* B = Rally::Group(this, RootComponent, FVector::ZeroVector);
        Rally::Part(this, B, ERallyShape::Cube, FVector::ZeroVector, FVector(40, 10, 8), Dark);
        Rally::Part(this, B, ERallyShape::Cube, FVector::ZeroVector, FVector(14, 110, 3), Dark);
        Birds.Add(B);
    }
    Smoke = NewObject<UInstancedStaticMeshComponent>(this);
    Smoke->SetMobility(EComponentMobility::Movable);
    Smoke->SetupAttachment(RootComponent);
    Smoke->SetStaticMesh(Rally::Shape(ERallyShape::Sphere));
    if (UMaterialInterface* Mt = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/M_Dust.M_Dust"))) Smoke->SetMaterial(0, Mt);
    Smoke->SetCastShadow(false);
    Smoke->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Smoke->RegisterComponent();
    for (int32 I = 0; I < Terrain->Chimneys.Num() * 4; ++I) Smoke->AddInstance(FTransform(Terrain->Chimneys[I / 4]), true);
}
void ARallyTraffic::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Terrain || !Car || bHalted) return;
    const float Dt = FMath::Min(DeltaSeconds, 0.05f);
    Clock += Dt;
    const FVector Me = Car->GetActorLocation();
    int32 MyIdx; float MyDist, MyZ;
    Terrain->Query(float(Me.X), float(Me.Y), MyIdx, MyDist, MyZ);
    Terrain->Dynamic.Reset();
    for (FRallyMover& M : Cars)
    {
        const FVector Here = M.Node->GetComponentLocation();
        const FVector To = Me - Here;
        const float D = float(To.Size2D());
        const FVector Heading = Terrain->Dir(int32(M.S)) * M.Sign;
        const bool bAhead = FVector::DotProduct(To.GetSafeNormal2D(), Heading) > 0.5;
        const float Want = (bAhead && D < 1500.f) ? M.Cruise * FMath::Clamp((D - 600.f) / 900.f, 0.f, 1.f) : M.Cruise;
        M.Speed = FMath::FInterpTo(M.Speed, Want, Dt, 3.f);
        const int32 I = int32(M.S);
        const float Seg = float(FVector::Dist(Terrain->Track[Terrain->Wrap(I)], Terrain->Track[Terrain->Wrap(I + 1)]));
        const float TrackN = float(Terrain->Track.Num());
        M.S = FMath::Fmod(M.S + M.Sign * M.Speed * Dt / FMath::Max(Seg, 1.f) + TrackN, TrackN);
        const int32 A = int32(M.S);
        const float T = M.S - A;
        FVector P = FMath::Lerp(Terrain->Track[Terrain->Wrap(A)], Terrain->Track[Terrain->Wrap(A + 1)], T) + Terrain->Right(A) * M.Lane;
        P.Z = Terrain->Ground(float(P.X), float(P.Y));
        M.Node->SetWorldLocationAndRotation(P, (Terrain->Dir(A) * M.Sign).Rotation());
        Terrain->Dynamic.Add(P);
        if (FVector::Dist2D(P, Me) > 17000.f)
        {
            const int32 Spot = Terrain->Wrap(MyIdx + (M.Sign > 0.f ? -90 : 130));
            if (FVector::Dist2D(Terrain->Track[Spot], Me) > 8000.f) M.S = float(Spot);
        }
    }
    for (int32 N = 0; N < People.Num(); ++N)
    {
        FRallyMover& M = People[N];
        const float Walk = M.Cruise > 0.f ? FMath::Sin(Clock * M.Cruise * 0.4f + N) * 7.f : 0.f;
        const int32 I = int32(M.S + Walk);
        FVector P = Terrain->Offset(I, M.Lane);
        const float Hop = M.Cruise > 0.f ? FMath::Abs(FMath::Sin(Clock * 7.f + N)) * 6.f : FMath::Max(0.f, FMath::Sin(Clock * 5.f + N)) * 14.f;
        P.Z += Hop;
        M.Node->SetWorldLocationAndRotation(P, Terrain->Right(Terrain->Wrap(I)).Rotation());
    }
    for (int32 N = 0; N < Birds.Num(); ++N)
    {
        const float A = Clock * 0.35f + N * 0.45f;
        const FVector C = N < 7 ? Terrain->ChurchPos : Terrain->Track[20];
        const float R = 1200.f + N * 90.f;
        Birds[N]->SetWorldLocationAndRotation(C + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 2100.f + 120.f * FMath::Sin(A * 3.f)), FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 25.f * FMath::Sin(Clock * 8.f + N)));
    }
    for (int32 I = 0; I < Smoke->GetInstanceCount(); ++I)
    {
        const float A = FMath::Frac(Clock * 0.25f + (I % 4) * 0.25f);
        const FVector P = Terrain->Chimneys[I / 4] + FVector(150.f * A, 60.f * A, 350.f * A);
        Smoke->UpdateInstanceTransform(I, FTransform(FQuat::Identity, P, FVector(0.3f + 1.2f * A) * (1.f - A * 0.5f)), true, false, true);
    }
    Smoke->MarkRenderStateDirty();
}
