#include "RallyCar.h"
#include "RallyWorld.h"
#include "RallyUtil.h"
#include "RallyEngineSynth.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

ARallyCar::ARallyCar()
{
    PrimaryActorTick.bCanEverTick = true;
    Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
    RootComponent = Body;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Body);
    Camera->bUsePawnControlRotation = false;
    Camera->FieldOfView = 72.f;
    Synth = CreateDefaultSubobject<URallyEngineSynth>(TEXT("Synth"));
    Synth->SetupAttachment(Body);
    Synth->bAutoActivate = true;
    Dust = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Dust"));
    Dust->SetupAttachment(Body);
    Dust->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Dust->SetCastShadow(false);
}
void ARallyCar::Init(ARallyWorld* InTerrain)
{
    Terrain = InTerrain;
    BuildBody();
    Dust->SetStaticMesh(Rally::Shape(ERallyShape::Sphere));
    Dust->SetMaterial(0, Rally::DustMaterial());
    DustPos.SetNum(DustN); DustAge.SetNum(DustN);
    for (int32 i = 0; i < DustN; ++i) { DustAge[i] = 99.f; Dust->AddInstance(FTransform(FVector(0, 0, -5000))); }
    ResetToTrack(0);
    Synth->Start();
}
void ARallyCar::BuildBody()
{
    using namespace Rally;
    const FLinearColor Paint(0.72f, 0.10f, 0.06f), White(0.94f, 0.94f, 0.92f), Glass(0.10f, 0.16f, 0.22f), Dark(0.08f, 0.08f, 0.09f);
    Part(this, Body, ERallyShape::Box, FVector(0, 0, 55), FVector(4.35f, 1.92f, 0.62f), Paint);
    Part(this, Body, ERallyShape::Box, FVector(118, 0, 78), FVector(1.65f, 1.84f, 0.38f), Paint, FRotator(-9, 0, 0));
    Part(this, Body, ERallyShape::Box, FVector(-28, 0, 112), FVector(2.25f, 1.72f, 0.62f), Glass);
    Part(this, Body, ERallyShape::Box, FVector(-28, 0, 146), FVector(2.35f, 1.80f, 0.10f), White);
    Part(this, Body, ERallyShape::Box, FVector(0, 0, 88), FVector(4.42f, 0.62f, 0.10f), White);
    Part(this, Body, ERallyShape::Box, FVector(-205, 0, 128), FVector(0.38f, 1.95f, 0.09f), Dark);
    Part(this, Body, ERallyShape::Box, FVector(-196, -72, 96), FVector(0.16f, 0.14f, 0.62f), Dark);
    Part(this, Body, ERallyShape::Box, FVector(-196, 72, 96), FVector(0.16f, 0.14f, 0.62f), Dark);
    Part(this, Body, ERallyShape::Box, FVector(214, 0, 42), FVector(0.30f, 1.98f, 0.42f), Dark);
    Part(this, Body, ERallyShape::Box, FVector(-214, 0, 42), FVector(0.30f, 1.98f, 0.42f), Dark);
    Part(this, Body, ERallyShape::Box, FVector(0, -99, 34), FVector(3.6f, 0.14f, 0.34f), Dark);
    Part(this, Body, ERallyShape::Box, FVector(0, 99, 34), FVector(3.6f, 0.14f, 0.34f), Dark);
    for (float Y : {-58.f, -20.f, 20.f, 58.f})
        Part(this, Body, ERallyShape::Cylinder, FVector(226, Y, 72), FVector(0.34f, 0.34f, 0.18f), FLinearColor(1.f, 0.95f, 0.78f), FRotator(90, 0, 0));
    Part(this, Body, ERallyShape::Box, FVector(-228, -62, 66), FVector(0.08f, 0.52f, 0.18f), FLinearColor(0.85f, 0.08f, 0.05f));
    Part(this, Body, ERallyShape::Box, FVector(-228, 62, 66), FVector(0.08f, 0.52f, 0.18f), FLinearColor(0.85f, 0.08f, 0.05f));
    Part(this, Body, ERallyShape::Cylinder, FVector(-226, 42, 28), FVector(0.16f, 0.16f, 0.34f), FLinearColor(0.55f, 0.55f, 0.58f), FRotator(0, 0, 90));
    const FVector HubPos[4] = { FVector(145, -92, 36), FVector(145, 92, 36), FVector(-145, -92, 36), FVector(-145, 92, 36) };
    for (int32 i = 0; i < 4; ++i)
    {
        USceneComponent* Hub = Group(this, Body, HubPos[i]);
        USceneComponent* SpinC = Group(this, Hub, FVector::ZeroVector);
        Part(this, SpinC, ERallyShape::Cylinder, FVector::ZeroVector, FVector(0.72f, 0.72f, 0.30f), Dark, FRotator(90, 0, 0));
        Part(this, SpinC, ERallyShape::Cylinder, FVector(0, i % 2 ? 16 : -16, 0), FVector(0.42f, 0.42f, 0.06f), FLinearColor(0.82f, 0.78f, 0.66f), FRotator(90, 0, 0));
        Hubs.Add(Hub); Spins.Add(SpinC);
    }
}
void ARallyCar::ResetToTrack(int32 Index)
{
    if (!Terrain || Terrain->Track.Num() == 0) return;
    const int32 I = Terrain->Wrap(Index);
    Pos = Terrain->Track[I] + FVector(0, 0, 8);
    Yaw = Terrain->Dir(I).Rotation().Yaw;
    Vel = FVector2D::ZeroVector; YawRate = 0; Vz = 0; PrevTarget = Pos.Z;
    CamPos = Pos - FVector(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)), 0) * 780.f + FVector(0, 0, 300);
    SetActorLocationAndRotation(Pos, FRotator(0, Yaw, 0));
}
void ARallyCar::ResetNearest()
{
    if (!Terrain) return;
    int32 I = 0; float D = 0; Terrain->Query(Pos, I, D);
    ResetToTrack(I);
}
void ARallyCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Terrain) return;
    const float Dt = FMath::Min(DeltaSeconds, 0.05f);
    if (!bFrozen && !bHalted) Simulate(Dt);
    UpdateVisuals(Dt);
}
void ARallyCar::Simulate(float Dt)
{
    const float Y = FMath::DegreesToRadians(Yaw);
    const FVector2D Fwd(FMath::Cos(Y), FMath::Sin(Y));
    const FVector2D Right(-Fwd.Y, Fwd.X);
    float U = FVector2D::DotProduct(Vel, Fwd);
    float V = FVector2D::DotProduct(Vel, Right);
    int32 QI = 0; float QD = 0;
    const float GroundZ = Terrain->Ground(Pos, QI, QD);
    const bool bRoad = QD <= ARallyWorld::RoadHalf;
    const bool bMud = Terrain->IsMud(Pos);
    const bool bWater = Terrain->IsWater(Pos);
    const float Grip = bWater ? 0.45f : (bMud ? 0.62f : (bRoad ? 1.f : 0.78f));
    const float MaxSteer = FMath::Lerp(0.62f, 0.16f, FMath::Clamp(FMath::Abs(U) / 5200.f, 0.f, 1.f));
    const float SteerAngle = Drive.Steer * MaxSteer;
    const float WheelBase = 290.f;
    float TargetYawRate = 0.f;
    if (FMath::Abs(U) > 30.f) TargetYawRate = FMath::RadiansToDegrees(U / WheelBase * FMath::Tan(SteerAngle)) * Grip;
    if (Drive.bHand && FMath::Abs(U) > 500.f) TargetYawRate *= 1.55f;
    YawRate = FMath::FInterpTo(YawRate, TargetYawRate, Dt, Drive.bHand ? 5.5f : 7.f);
    Yaw += YawRate * Dt;
    const float Y2 = FMath::DegreesToRadians(Yaw);
    const FVector2D Fwd2(FMath::Cos(Y2), FMath::Sin(Y2));
    const FVector2D Right2(-Fwd2.Y, Fwd2.X);
    const float LatGrip = (Drive.bHand ? 1.15f : 6.2f) * Grip;
    V *= FMath::Exp(-LatGrip * Dt);
    const float Engine = 2350.f * Grip;
    if (Drive.Throttle > 0.f) U += Drive.Throttle * Engine * FMath::Clamp(1.f - U / 6100.f, 0.f, 1.f) * Dt;
    if (Drive.Brake > 0.f)
    {
        if (U > 80.f) U -= Drive.Brake * 3600.f * Dt;
        else U = FMath::Max(U - Drive.Brake * 1050.f * Dt, -1250.f);
    }
    if (Drive.bHand) U *= FMath::Exp(-1.15f * Dt);
    U *= FMath::Exp(-(bRoad ? 0.055f : 0.34f) * Dt);
    U -= U * FMath::Abs(U) * 0.0000045f * Dt;
    if (Drive.Throttle == 0.f && Drive.Brake == 0.f && FMath::Abs(U) < 45.f) U = 0.f;
    Vel = Fwd2 * U + Right2 * V;
    Pos.X += Vel.X * Dt; Pos.Y += Vel.Y * Dt;
    for (const FVector& O : Terrain->Obstacles)
    {
        const FVector2D D(Pos.X - O.X, Pos.Y - O.Y);
        const float R = O.Z + 105.f;
        const float D2 = D.SizeSquared();
        if (D2 < R * R && D2 > 1.f)
        {
            const FVector2D N = D / FMath::Sqrt(D2);
            Pos.X = O.X + N.X * R; Pos.Y = O.Y + N.Y * R;
            const float Vn = FVector2D::DotProduct(Vel, N);
            if (Vn < 0.f) { Vel -= N * Vn * 1.35f; Vel *= 0.55f; YawRate *= 0.4f; }
        }
    }
    for (const FVector& O : Terrain->Dynamic)
    {
        const FVector2D D(Pos.X - O.X, Pos.Y - O.Y);
        const float R = 330.f;
        const float D2 = D.SizeSquared();
        if (D2 < R * R && D2 > 1.f)
        {
            const FVector2D N = D / FMath::Sqrt(D2);
            Pos.X = O.X + N.X * R; Pos.Y = O.Y + N.Y * R;
            const float Vn = FVector2D::DotProduct(Vel, N);
            if (Vn < 0.f) { Vel -= N * Vn * 1.2f; Vel *= 0.62f; }
        }
    }
    const float Target = GroundZ + 8.f;
    const float SlopeVel = (Target - PrevTarget) / FMath::Max(Dt, 0.001f);
    PrevTarget = Target;
    if (Pos.Z <= Target + 2.f)
    {
        Pos.Z = Target;
        Vz = FMath::Max(Vz, SlopeVel * 0.55f);
        if (SlopeVel < -900.f) Vz = SlopeVel * 0.35f;
    }
    else
    {
        Vz -= 2100.f * Dt;
        Pos.Z += Vz * Dt;
        if (Pos.Z < Target) { Pos.Z = Target; Vz = 0; }
    }
    SpeedKmh = FMath::Abs(U) * 0.036f;
    const float GearTop[] = { 62.f, 96.f, 138.f, 182.f, 235.f };
    Gear = 1;
    while (Gear < 5 && SpeedKmh > GearTop[Gear - 1]) ++Gear;
    if (U < -20.f) Gear = 0;
    const float Low = Gear <= 1 ? 0.f : GearTop[Gear - 2];
    const float High = Gear == 0 ? 45.f : GearTop[Gear - 1];
    const float Frac = FMath::Clamp((SpeedKmh - Low) / FMath::Max(High - Low, 1.f), 0.f, 1.f);
    Rpm = 950.f + Frac * 5600.f + Drive.Throttle * 650.f;
    if (Synth) Synth->SetEngine(Rpm, Drive.Throttle);
    SteerVis = FMath::FInterpTo(SteerVis, Drive.Steer * 32.f, Dt, 9.f);
    Spin += U / 36.f * Dt;
    Pitch = FMath::FInterpTo(Pitch, FMath::Clamp(-SlopeVel * 0.006f, -9.f, 9.f) - Drive.Throttle * 1.6f + Drive.Brake * 2.2f, Dt, 4.f);
    Roll = FMath::FInterpTo(Roll, FMath::Clamp(YawRate * U * 0.000012f, -7.f, 7.f), Dt, 4.f);
    DustTimer -= Dt;
    const float Slip = FMath::Abs(V) + (Drive.bHand ? FMath::Abs(U) * 0.35f : 0.f);
    if (Dust && DustTimer <= 0.f && FMath::Abs(U) > 650.f && (Slip > 260.f || !bRoad))
    {
        DustTimer = 0.035f;
        const int32 I = DustNext; DustNext = (DustNext + 1) % DustN;
        DustPos[I] = Pos - FVector(Fwd2.X, Fwd2.Y, 0) * 190.f + FVector(FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-70.f, 70.f), 26.f);
        DustAge[I] = 0.f;
    }
}
void ARallyCar::UpdateVisuals(float Dt)
{
    SetActorLocationAndRotation(Pos, FRotator(Pitch, Yaw, Roll));
    for (int32 i = 0; i < Hubs.Num(); ++i)
    {
        if (i < 2) Hubs[i]->SetRelativeRotation(FRotator(0, SteerVis, 0));
        Spins[i]->SetRelativeRotation(FRotator(0, 0, FMath::RadiansToDegrees(Spin)));
    }
    if (Dust)
    {
        bool bDirty = false;
        for (int32 i = 0; i < DustN; ++i)
        {
            if (DustAge[i] > 1.6f) continue;
            DustAge[i] += Dt;
            DustPos[i] += FVector(FMath::FRandRange(-8.f, 8.f), FMath::FRandRange(-8.f, 8.f), 95.f * Dt);
            const float S = 0.7f + DustAge[i] * 2.6f;
            Dust->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, DustPos[i] - Pos, FVector(S, S, S * 0.7f)), false, false);
            bDirty = true;
        }
        if (bDirty) Dust->MarkRenderStateDirty();
    }
    const float Y = FMath::DegreesToRadians(Yaw);
    const FVector Fwd(FMath::Cos(Y), FMath::Sin(Y), 0);
    if (bHood)
    {
        Camera->SetRelativeLocation(FVector(96, 0, 128));
        Camera->SetRelativeRotation(FRotator(-3, 0, 0));
        Camera->FieldOfView = 74.f;
    }
    else
    {
        const FVector Desired = Pos - Fwd * 820.f + FVector(0, 0, 310);
        CamPos = FMath::VInterpTo(CamPos, Desired, Dt, 3.2f);
        if (Terrain) CamPos.Z = FMath::Max(CamPos.Z, Terrain->Ground(CamPos) + 130.f);
        Camera->SetWorldLocation(CamPos);
        Camera->SetWorldRotation((Pos + Fwd * 420.f + FVector(0, 0, 95) - CamPos).Rotation());
        Camera->FieldOfView = FMath::Lerp(70.f, 79.f, FMath::Clamp(SpeedKmh / 220.f, 0.f, 1.f));
    }
}
