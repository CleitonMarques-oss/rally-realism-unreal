#include "RallyWorld.h"
#include "RallyUtil.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

using namespace RallyUtil;
static const float WorldHalf = 52000.f;
static const float RoadHalfWidth = 520.f;
static const int32 TrackSamples = 900;
static const FVector VillageCenter(-26000.f, 15000.f, 0.f);
static const float VillageRadius = 9500.f;
static float Smooth01(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
static float HashNoise(float X, float Y) { const float S = FMath::Sin(X * 0.0131f + Y * 0.0077f) * 43758.5453f; return S - FMath::FloorToFloat(S); }
static FLinearColor LC(float R, float G, float B, float A = 1.f) { return FLinearColor(R, G, B, A); }

ARallyWorld::ARallyWorld()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
    Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun")); Sun->SetupAttachment(Root);
    SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight")); SkyLight->SetupAttachment(Root);
    Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky")); Sky->SetupAttachment(Root);
    Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog")); Fog->SetupAttachment(Root);
    Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post")); Post->SetupAttachment(Root);
    Terrain = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Terrain")); Terrain->SetupAttachment(Root);
    Road = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Road")); Road->SetupAttachment(Root);
    Village = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Village")); Village->SetupAttachment(Root);
    Water = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Water")); Water->SetupAttachment(Root);
    for (UProceduralMeshComponent* M : {Terrain, Road, Village, Water}) { M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->bUseAsyncCooking = false; }
    Village->SetCastShadow(true);
}
void ARallyWorld::BeginPlay() { Super::BeginPlay(); Build(); }
void ARallyWorld::Build()
{
    if (bBuilt) return; bBuilt = true;
    BuildTrack(); BuildSky(); BuildTerrain(); BuildRoad(); BuildVillage(); BuildVegetation(); BuildWater(); BuildProps();
}
void ARallyWorld::BuildTrack()
{
    const FVector Ctrl[] = { FVector(0, -32000, 0), FVector(19000, -29000, 0), FVector(33000, -17000, 0), FVector(36000, 3000, 0), FVector(27000, 18000, 0), FVector(9000, 28000, 0), VillageCenter + FVector(6500, 5200, 0), VillageCenter + FVector(-1500, 1200, 0), VillageCenter + FVector(-7200, -2600, 0), FVector(-33000, -3000, 0), FVector(-30000, -19000, 0), FVector(-15000, -30000, 0) };
    const int32 NC = UE_ARRAY_COUNT(Ctrl);
    Track.Reset();
    for (int32 i = 0; i < TrackSamples; ++i)
    {
        const float U = float(i) / float(TrackSamples) * NC;
        const int32 I = int32(U) % NC;
        const float T = U - FMath::FloorToFloat(U);
        const FVector P0 = Ctrl[(I + NC - 1) % NC], P1 = Ctrl[I], P2 = Ctrl[(I + 1) % NC], P3 = Ctrl[(I + 2) % NC];
        FVector P = 0.5f * ((2.f * P1) + (-P0 + P2) * T + (2.f * P0 - 5.f * P1 + 4.f * P2 - P3) * T * T + (-P0 + 3.f * P1 - 3.f * P2 + P3) * T * T * T);
        P.Z = RoadHeightAt(P.X, P.Y);
        Track.Add(P);
    }
    LapLength = 0.f;
    for (int32 i = 0; i < Track.Num(); ++i) LapLength += FVector::Dist(Track[i], Track[(i + 1) % Track.Num()]);
    float Best = 1e30f; VillageIndex = 0;
    for (int32 i = 0; i < Track.Num(); ++i) { const float D = FVector::DistSquared2D(Track[i], VillageCenter); if (D < Best) { Best = D; VillageIndex = i; } }
}
float ARallyWorld::HeightAt(float X, float Y) const
{
    float H = 900.f * FMath::Sin(X * 0.000045f + 1.7f) * FMath::Cos(Y * 0.000052f - 0.6f);
    H += 520.f * FMath::Sin(X * 0.00013f - Y * 0.00009f);
    H += 180.f * FMath::Sin(X * 0.00061f + Y * 0.00043f);
    H += 55.f * FMath::Sin(X * 0.0021f) * FMath::Sin(Y * 0.0017f);
    const float Edge = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
    H += 2600.f * Smooth01((Edge - 43000.f) / 9000.f);
    const float RiverD = FMath::Abs(Y - (0.42f * X - 24000.f));
    H -= 780.f * FMath::Exp(-FMath::Square(RiverD / 2600.f));
    return H;
}
float ARallyWorld::RoadHeightAt(float X, float Y) const
{
    float H = 620.f * FMath::Sin(X * 0.000045f + 1.7f) * FMath::Cos(Y * 0.000052f - 0.6f);
    H += 300.f * FMath::Sin(X * 0.00013f - Y * 0.00009f);
    const float RiverD = FMath::Abs(Y - (0.42f * X - 24000.f));
    H += 900.f * FMath::Exp(-FMath::Square(RiverD / 1800.f));
    const float VD = FVector::Dist2D(FVector(X, Y, 0), VillageCenter);
    H = FMath::Lerp(140.f, H, Smooth01((VD - 4200.f) / 5200.f));
    return H;
}
int32 ARallyWorld::NearestTrackIndex(const FVector& P, float* OutDist) const
{
    int32 BestI = 0; float Best = 1e30f;
    for (int32 i = 0; i < Track.Num(); ++i) { const float D = FVector::DistSquared2D(P, Track[i]); if (D < Best) { Best = D; BestI = i; } }
    if (OutDist) *OutDist = FMath::Sqrt(Best);
    return BestI;
}
bool ARallyWorld::IsOnRoad(const FVector& P, float* OutDist) const
{
    float D = 0.f; NearestTrackIndex(P, &D);
    if (OutDist) *OutDist = D;
    return D <= RoadHalfWidth;
}
float ARallyWorld::SurfaceHeightAt(float X, float Y) const
{
    float D = 0.f; const int32 I = NearestTrackIndex(FVector(X, Y, 0), &D);
    const float TerrainH = HeightAt(X, Y);
    if (Track.Num() == 0) return TerrainH;
    const float Blend = Smooth01((D - RoadHalfWidth) / 2400.f);
    return FMath::Lerp(Track[I].Z, TerrainH, Blend);
}
bool ARallyWorld::IsWet(const FVector& P) const
{
    const float RiverD = FMath::Abs(P.Y - (0.42f * P.X - 24000.f));
    if (RiverD < 1500.f) return true;
    return HashNoise(FMath::FloorToFloat(P.X / 6500.f), FMath::FloorToFloat(P.Y / 6500.f)) > 0.86f && IsOnRoad(P);
}
float ARallyWorld::GripAt(const FVector& P) const
{
    if (IsWet(P)) return 0.62f;
    return IsOnRoad(P) ? 0.92f : 0.72f;
}
FTransform ARallyWorld::StartTransform() const
{
    if (Track.Num() < 2) return FTransform(FVector(0, -32000, 300));
    const FVector Dir = (Track[1] - Track[0]).GetSafeNormal2D();
    return FTransform(FRotator(0.f, Dir.Rotation().Yaw, 0.f), Track[0] + FVector(0, 0, 90.f));
}
void ARallyWorld::BuildSky()
{
    Sun->SetRelativeRotation(FRotator(-38.f, -122.f, 0.f));
    Sun->SetIntensity(10.f);
    Sun->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
    Sun->SetCastShadows(true);
    Sun->DynamicShadowDistanceMovableLight = 45000.f;
    Sun->CascadeDistributionExponent = 2.2f;
    SkyLight->SetIntensity(0.85f);
    SkyLight->SetLightColor(FLinearColor(0.72f, 0.82f, 1.f));
    SkyLight->bRealTimeCapture = true;
    Fog->SetFogDensity(0.000085f);
    Fog->SetFogHeightFalloff(0.08f);
    Fog->SetFogInscatteringColor(FLinearColor(0.72f, 0.80f, 0.90f));
    Fog->SetDirectionalInscatteringColor(FLinearColor(1.f, 0.88f, 0.70f));
    Fog->SetDirectionalInscatteringExponent(24.f);
    Fog->SetStartDistance(9000.f);
    Post->bUnbound = true;
    FPostProcessSettings& S = Post->Settings;
    S.bOverride_AutoExposureMethod = true; S.AutoExposureMethod = AEM_Histogram;
    S.bOverride_AutoExposureBias = true; S.AutoExposureBias = 1.0f;
    S.bOverride_ColorSaturation = true; S.ColorSaturation = FVector4(1.06f, 1.06f, 1.06f, 1.f);
    S.bOverride_ColorContrast = true; S.ColorContrast = FVector4(1.04f, 1.04f, 1.04f, 1.f);
    S.bOverride_VignetteIntensity = true; S.VignetteIntensity = 0.22f;
    S.bOverride_BloomIntensity = true; S.BloomIntensity = 0.25f;
    S.bOverride_MotionBlurAmount = true; S.MotionBlurAmount = 0.f;
}
void ARallyWorld::BuildTerrain()
{
    const int32 N = 150;
    FMeshBuilder B;
    auto GroundColor = [&](float X, float Y, float H, float Slope)
    {
        const float Nse = HashNoise(X * 0.01f, Y * 0.01f);
        const float Patch = 0.5f + 0.5f * FMath::Sin(X * 0.00035f + Y * 0.00021f + Nse * 4.f);
        FLinearColor Grass = FLinearColor::LerpUsingHSV(LC(0.10f, 0.28f, 0.05f), LC(0.32f, 0.42f, 0.10f), Patch);
        FLinearColor Dry = LC(0.48f, 0.38f, 0.16f);
        FLinearColor C = FLinearColor::LerpUsingHSV(Grass, Dry, Smooth01((H - 500.f) / 900.f) * 0.55f);
        C = FLinearColor::LerpUsingHSV(C, LC(0.30f, 0.26f, 0.22f), Smooth01((Slope - 0.35f) / 0.5f));
        const float RiverD = FMath::Abs(Y - (0.42f * X - 24000.f));
        C = FLinearColor::LerpUsingHSV(C, LC(0.24f, 0.19f, 0.12f), Smooth01((2200.f - RiverD) / 2200.f) * 0.8f);
        const float K = 0.92f + 0.16f * Nse;
        return LC(C.R * K, C.G * K, C.B * K);
    };
    TArray<FVector> Grid; Grid.SetNum((N + 1) * (N + 1));
    for (int32 j = 0; j <= N; ++j) for (int32 i = 0; i <= N; ++i)
    {
        const float X = -WorldHalf + 2.f * WorldHalf * i / N;
        const float Y = -WorldHalf + 2.f * WorldHalf * j / N;
        Grid[j * (N + 1) + i] = FVector(X, Y, SurfaceHeightAt(X, Y));
    }
    for (int32 j = 0; j < N; ++j) for (int32 i = 0; i < N; ++i)
    {
        const FVector& A = Grid[j * (N + 1) + i]; const FVector& Bb = Grid[j * (N + 1) + i + 1];
        const FVector& Cc = Grid[(j + 1) * (N + 1) + i + 1]; const FVector& D = Grid[(j + 1) * (N + 1) + i];
        const float Slope = FMath::Abs(Cc.Z - A.Z) / 900.f;
        const FLinearColor Col = GroundColor((A.X + Cc.X) * 0.5f, (A.Y + Cc.Y) * 0.5f, (A.Z + Cc.Z) * 0.5f, Slope);
        B.Quad(A, Bb, Cc, D, Col);
    }
    B.Finish(Terrain);
}
void ARallyWorld::BuildRoad()
{
    FMeshBuilder B;
    uint32 Seed = 12345;
    for (int32 i = 0; i < Track.Num(); ++i)
    {
        const int32 J = (i + 1) % Track.Num();
        const FVector P0 = Track[i], P1 = Track[J];
        const FVector Dir = (P1 - P0).GetSafeNormal2D();
        const FVector Side(-Dir.Y, Dir.X, 0.f);
        const bool bVillage = FVector::Dist2D(P0, VillageCenter) < VillageRadius;
        const float W = bVillage ? 620.f : RoadHalfWidth;
        auto Pt = [&](const FVector& P, float S, float Lift) { return P + Side * S + FVector(0, 0, Lift); };
        const float V = RandRange(Seed, -0.05f, 0.05f);
        const FLinearColor Shoulder = LC(0.36f + V, 0.28f + V, 0.17f);
        const FLinearColor Dirt = LC(0.47f + V, 0.36f + V, 0.22f);
        const FLinearColor Rut = LC(0.34f + V, 0.26f + V, 0.16f);
        const FLinearColor Crown = LC(0.52f + V, 0.41f + V, 0.26f);
        const FLinearColor Asphalt = LC(0.16f + V, 0.16f + V, 0.17f);
        const FLinearColor Line = LC(0.85f, 0.82f, 0.70f);
        if (bVillage)
        {
            B.Quad(Pt(P0, -W - 160, -6), Pt(P1, -W - 160, -6), Pt(P1, W + 160, -6), Pt(P0, W + 160, -6), LC(0.42f, 0.40f, 0.36f));
            B.Quad(Pt(P0, -W, 4), Pt(P1, -W, 4), Pt(P1, W, 4), Pt(P0, W, 4), Asphalt);
            if ((i / 6) % 2 == 0) B.Quad(Pt(P0, -28, 9), Pt(P1, -28, 9), Pt(P1, 28, 9), Pt(P0, 28, 9), Line);
        }
        else
        {
            B.Quad(Pt(P0, -W - 260, -14), Pt(P1, -W - 260, -14), Pt(P1, -W, 0), Pt(P0, -W, 0), Shoulder);
            B.Quad(Pt(P0, W, 0), Pt(P1, W, 0), Pt(P1, W + 260, -14), Pt(P0, W + 260, -14), Shoulder);
            B.Quad(Pt(P0, -W, 2), Pt(P1, -W, 2), Pt(P1, -250, 7), Pt(P0, -250, 7), Dirt);
            B.Quad(Pt(P0, -250, 7), Pt(P1, -250, 7), Pt(P1, -120, 3), Pt(P0, -120, 3), Rut);
            B.Quad(Pt(P0, -120, 3), Pt(P1, -120, 3), Pt(P1, 120, 10), Pt(P0, 120, 10), Crown);
            B.Quad(Pt(P0, 120, 10), Pt(P1, 120, 10), Pt(P1, 250, 3), Pt(P0, 250, 3), Rut);
            B.Quad(Pt(P0, 250, 3), Pt(P1, 250, 3), Pt(P1, W, 2), Pt(P0, W, 2), Dirt);
            if (IsWet(P0)) B.Quad(Pt(P0, -330, 12), Pt(P1, -330, 12), Pt(P1, 330, 12), Pt(P0, 330, 12), LC(0.13f, 0.11f, 0.09f));
        }
    }
    B.Finish(Road);
}
void ARallyWorld::BuildVillage()
{
    FMeshBuilder B;
    uint32 Seed = 777;
    const FLinearColor Walls[] = { LC(0.86f,0.80f,0.68f), LC(0.92f,0.88f,0.80f), LC(0.78f,0.62f,0.48f), LC(0.70f,0.74f,0.78f), LC(0.88f,0.72f,0.58f) };
    const FLinearColor Roofs[] = { LC(0.48f,0.20f,0.12f), LC(0.36f,0.16f,0.10f), LC(0.25f,0.25f,0.28f), LC(0.55f,0.28f,0.14f) };
    auto House = [&](const FVector& Pos, float Yaw, float Wd, float Dp, float Ht)
    {
        const float Z = SurfaceHeightAt(Pos.X, Pos.Y);
        const FVector C(Pos.X, Pos.Y, Z + Ht * 0.5f);
        B.Box(C, FVector(Wd * 0.5f, Dp * 0.5f, Ht * 0.5f), Yaw, Vary(Walls[int32(Rand01(Seed) * 5) % 5], Seed, 0.06f));
        B.Prism(FVector(Pos.X, Pos.Y, 0), Wd * 0.58f, Dp * 0.60f, Z + Ht, Z + Ht + Dp * 0.42f, Yaw, Vary(Roofs[int32(Rand01(Seed) * 4) % 4], Seed, 0.08f));
        const float Yr = FMath::DegreesToRadians(Yaw);
        const FVector F(FMath::Cos(Yr), FMath::Sin(Yr), 0), R(-FMath::Sin(Yr), FMath::Cos(Yr), 0);
        B.Box(FVector(Pos.X, Pos.Y, Z + 105.f) + F * (Wd * 0.5f + 6.f), FVector(10, 55, 105), Yaw, LC(0.16f, 0.10f, 0.06f));
        for (float S : {-0.28f, 0.28f})
            B.Box(FVector(Pos.X, Pos.Y, Z + Ht * 0.58f) + F * (Wd * 0.5f + 6.f) + R * (Dp * S), FVector(10, 62, 72), Yaw, LC(0.55f, 0.72f, 0.85f));
        if (Rand01(Seed) > 0.45f)
            B.Box(FVector(Pos.X, Pos.Y, Z + Ht + Dp * 0.30f) + R * (Dp * 0.22f), FVector(42, 42, 150), Yaw, LC(0.45f, 0.30f, 0.24f));
    };
    for (int32 i = 0; i < Track.Num(); i += 7)
    {
        if (FVector::Dist2D(Track[i], VillageCenter) > VillageRadius) continue;
        const FVector Dir = (Track[(i + 1) % Track.Num()] - Track[i]).GetSafeNormal2D();
        const FVector Side(-Dir.Y, Dir.X, 0);
        for (float Sgn : {-1.f, 1.f})
        {
            if (Rand01(Seed) < 0.22f) continue;
            const FVector Pos = Track[i] + Side * Sgn * RandRange(Seed, 1250.f, 2100.f) + Dir * RandRange(Seed, -500.f, 500.f);
            House(Pos, Dir.Rotation().Yaw + (Sgn > 0 ? 180.f : 0.f) + RandRange(Seed, -12.f, 12.f), RandRange(Seed, 750.f, 1150.f), RandRange(Seed, 650.f, 950.f), RandRange(Seed, 320.f, 520.f));
        }
    }
    for (int32 k = 0; k < 46; ++k)
    {
        const float A = RandRange(Seed, 0.f, 360.f), Rr = RandRange(Seed, 1800.f, 8200.f);
        const FVector Pos = VillageCenter + FVector(FMath::Cos(FMath::DegreesToRadians(A)) * Rr, FMath::Sin(FMath::DegreesToRadians(A)) * Rr, 0);
        float D = 0; NearestTrackIndex(Pos, &D); if (D < 1150.f) continue;
        House(Pos, RandRange(Seed, 0.f, 360.f), RandRange(Seed, 700.f, 1200.f), RandRange(Seed, 600.f, 1000.f), RandRange(Seed, 300.f, 560.f));
    }
    {
        const FVector Pos = VillageCenter + FVector(2600, -1800, 0);
        float D = 0; NearestTrackIndex(Pos, &D);
        const FVector P = (D < 1500.f) ? VillageCenter + FVector(4200, -3200, 0) : Pos;
        const float Z = SurfaceHeightAt(P.X, P.Y);
        B.Box(FVector(P.X, P.Y, Z + 330), FVector(650, 420, 330), 24.f, LC(0.93f, 0.90f, 0.84f));
        B.Prism(FVector(P.X, P.Y, 0), 720, 500, Z + 660, Z + 1080, 24.f, LC(0.42f, 0.18f, 0.12f));
        B.Box(FVector(P.X, P.Y, Z + 1050) + FVector(520, 210, 0), FVector(190, 190, 1050), 24.f, LC(0.90f, 0.86f, 0.78f));
        B.Prism(FVector(P.X + 520, P.Y + 210, 0), 260, 260, Z + 2100, Z + 2750, 24.f, LC(0.20f, 0.22f, 0.26f));
        B.Box(FVector(P.X + 520, P.Y + 210, Z + 2920), FVector(16, 16, 190), 0.f, LC(0.85f, 0.70f, 0.25f));
        B.Box(FVector(P.X + 520, P.Y + 210, Z + 2980), FVector(90, 16, 16), 0.f, LC(0.85f, 0.70f, 0.25f));
    }
    B.Finish(Village);
}
void ARallyWorld::BuildVegetation()
{
    Trunks = MakeISM(this, UnitCylinder(), true);
    Canopies = MakeISM(this, UnitSphere(), true);
    Pines = MakeISM(this, UnitCone(), true);
    Bushes = MakeISM(this, UnitSphere(), false);
    Grass = MakeISM(this, UnitCone(), false);
    Rocks = MakeISM(this, UnitSphere(), true);
    uint32 Seed = 4242;
    auto Tree = [&](const FVector& Pos, float Scale)
    {
        const float Z = SurfaceHeightAt(Pos.X, Pos.Y);
        const float Yaw = RandRange(Seed, 0.f, 360.f);
        AddInstance(Trunks, FTransform(FRotator(0, Yaw, 0), FVector(Pos.X, Pos.Y, Z + 190.f * Scale), FVector(0.42f * Scale, 0.42f * Scale, 3.8f * Scale)), Vary(LC(0.30f, 0.20f, 0.12f), Seed, 0.15f));
        if (Rand01(Seed) > 0.55f)
        {
            for (int32 k = 0; k < 3; ++k)
                AddInstance(Pines, FTransform(FRotator(0, Yaw + k * 40.f, 0), FVector(Pos.X, Pos.Y, Z + (520.f + k * 330.f) * Scale), FVector((3.6f - k * 0.8f) * Scale, (3.6f - k * 0.8f) * Scale, 6.5f * Scale)), Vary(LC(0.07f, 0.26f, 0.10f), Seed, 0.18f));
        }
        else
        {
            for (int32 k = 0; k < 3; ++k)
            {
                const FVector Off(RandRange(Seed, -130, 130) * Scale, RandRange(Seed, -130, 130) * Scale, (620.f + k * 190.f) * Scale);
                const float S = (5.2f - k * 0.9f) * Scale;
                AddInstance(Canopies, FTransform(FRotator(0, Yaw, 0), FVector(Pos.X, Pos.Y, Z) + Off, FVector(S, S, S * 0.82f)), Vary(LC(0.13f, 0.36f, 0.09f), Seed, 0.22f));
            }
        }
    };
    int32 Placed = 0;
    for (int32 Try = 0; Try < 26000 && Placed < 2600; ++Try)
    {
        const FVector Pos(RandRange(Seed, -WorldHalf + 1500, WorldHalf - 1500), RandRange(Seed, -WorldHalf + 1500, WorldHalf - 1500), 0);
        float D = 0; NearestTrackIndex(Pos, &D);
        const float RiverD = FMath::Abs(Pos.Y - (0.42f * Pos.X - 24000.f));
        const float Density = D < 9000.f ? 0.95f : 0.38f;
        if (D < 1050.f || RiverD < 900.f || Rand01(Seed) > Density) continue;
        if (FVector::Dist2D(Pos, VillageCenter) < 5200.f && Rand01(Seed) > 0.25f) continue;
        Tree(Pos, RandRange(Seed, 0.75f, 1.65f));
        ++Placed;
    }
    for (int32 i = 0; i < 5200; ++i)
    {
        const int32 Idx = int32(Rand01(Seed) * Track.Num()) % Track.Num();
        const FVector Dir = (Track[(Idx + 1) % Track.Num()] - Track[Idx]).GetSafeNormal2D();
        const FVector Side(-Dir.Y, Dir.X, 0);
        const float Sgn = Rand01(Seed) > 0.5f ? 1.f : -1.f;
        const FVector Pos = Track[Idx] + Side * Sgn * RandRange(Seed, 760.f, 2600.f) + Dir * RandRange(Seed, -700.f, 700.f);
        const float Z = SurfaceHeightAt(Pos.X, Pos.Y);
        if (i % 5 == 0)
        {
            const float S = RandRange(Seed, 0.8f, 2.2f);
            AddInstance(Rocks, FTransform(FRotator(RandRange(Seed, -18, 18), RandRange(Seed, 0, 360), 0), FVector(Pos.X, Pos.Y, Z + 30.f * S), FVector(S * 1.5f, S, S * 0.8f)), Vary(LC(0.42f, 0.40f, 0.38f), Seed, 0.2f));
        }
        else if (i % 2 == 0)
        {
            const float S = RandRange(Seed, 1.2f, 2.6f);
            AddInstance(Bushes, FTransform(FRotator(0, RandRange(Seed, 0, 360), 0), FVector(Pos.X, Pos.Y, Z + 55.f * S), FVector(S, S, S * 0.62f)), Vary(LC(0.16f, 0.34f, 0.10f), Seed, 0.25f));
        }
        else
        {
            const float S = RandRange(Seed, 0.55f, 1.15f);
            AddInstance(Grass, FTransform(FRotator(RandRange(Seed, -9, 9), RandRange(Seed, 0, 360), 0), FVector(Pos.X, Pos.Y, Z + 42.f * S), FVector(S * 0.75f, S * 0.75f, S * 1.5f)), Vary(LC(0.30f, 0.46f, 0.13f), Seed, 0.28f));
        }
    }
}
void ARallyWorld::BuildWater()
{
    FMeshBuilder B;
    for (float X = -WorldHalf; X < WorldHalf; X += 2600.f)
    {
        const float Y0 = 0.42f * X - 24000.f, Y1 = 0.42f * (X + 2600.f) - 24000.f;
        const float Z = -330.f;
        B.Quad(FVector(X, Y0 - 850, Z), FVector(X + 2600, Y1 - 850, Z), FVector(X + 2600, Y1 + 850, Z), FVector(X, Y0 + 850, Z), LC(0.10f, 0.30f, 0.42f, 0.88f));
    }
    B.Finish(Water);
    Water->SetMaterial(0, MatTranslucent(this));
}
void ARallyWorld::BuildProps()
{
    Posts = MakeISM(this, UnitCube(), true);
    People = MakeISM(this, UnitCylinder(), true);
    Birds = MakeISM(this, UnitCone(), false);
    Smoke = MakeISM(this, UnitSphere(), false);
    uint32 Seed = 999;
    for (int32 i = 0; i < Track.Num(); i += 18)
    {
        const FVector Dir = (Track[(i + 1) % Track.Num()] - Track[i]).GetSafeNormal2D();
        const FVector Side(-Dir.Y, Dir.X, 0);
        for (float Sgn : {-1.f, 1.f})
        {
            const FVector Pos = Track[i] + Side * Sgn * (RoadHalfWidth + 190.f);
            const float Z = SurfaceHeightAt(Pos.X, Pos.Y);
            AddInstance(Posts, FTransform(FRotator(0, Dir.Rotation().Yaw, 0), FVector(Pos.X, Pos.Y, Z + 62.f), FVector(0.16f, 0.16f, 1.25f)), LC(0.92f, 0.90f, 0.86f));
            AddInstance(Posts, FTransform(FRotator(0, Dir.Rotation().Yaw, 0), FVector(Pos.X, Pos.Y, Z + 112.f), FVector(0.20f, 0.20f, 0.28f)), LC(0.78f, 0.12f, 0.08f));
        }
        if (i % 90 == 0)
        {
            const FVector Pos = Track[i] + Side * (RoadHalfWidth + 620.f);
            const float Z = SurfaceHeightAt(Pos.X, Pos.Y);
            const float Yaw = Dir.Rotation().Yaw;
            AddInstance(Posts, FTransform(FRotator(0, Yaw, 0), FVector(Pos.X, Pos.Y, Z + 210.f), FVector(0.14f, 0.14f, 4.2f)), LC(0.35f, 0.35f, 0.37f));
            AddInstance(Posts, FTransform(FRotator(0, Yaw, 0), FVector(Pos.X, Pos.Y, Z + 430.f), FVector(0.08f, 2.4f, 1.5f)), LC(0.10f, 0.28f, 0.62f));
        }
    }
    for (int32 i = 0; i < Track.Num(); i += 45)
    {
        if (FVector::Dist2D(Track[i], VillageCenter) > VillageRadius) continue;
        const FVector Dir = (Track[(i + 1) % Track.Num()] - Track[i]).GetSafeNormal2D();
        const FVector Side(-Dir.Y, Dir.X, 0);
        const float Sgn = (i / 45) % 2 == 0 ? 1.f : -1.f;
        const FVector Pos = Track[i] + Side * Sgn * 980.f;
        const float Z = SurfaceHeightAt(Pos.X, Pos.Y);
        AddInstance(Posts, FTransform(FRotator(0, Dir.Rotation().Yaw, 0), FVector(Pos.X, Pos.Y, Z + 330.f), FVector(0.18f, 0.18f, 6.6f)), LC(0.22f, 0.22f, 0.24f));
        AddInstance(Posts, FTransform(FRotator(0, Dir.Rotation().Yaw, 0), FVector(Pos.X - Side.X * Sgn * 130.f, Pos.Y - Side.Y * Sgn * 130.f, Z + 660.f), FVector(0.55f, 0.55f, 0.55f)), LC(1.f, 0.86f, 0.55f));
    }
    const FLinearColor Clothes[] = { LC(0.75f,0.20f,0.16f), LC(0.16f,0.34f,0.72f), LC(0.92f,0.78f,0.20f), LC(0.20f,0.55f,0.30f), LC(0.85f,0.85f,0.85f) };
    for (int32 k = 0; k < 42; ++k)
    {
        const int32 Idx = VillageIndex + int32(RandRange(Seed, -130.f, 130.f));
        const int32 I = ((Idx % Track.Num()) + Track.Num()) % Track.Num();
        const FVector Dir = (Track[(I + 1) % Track.Num()] - Track[I]).GetSafeNormal2D();
        const FVector Side(-Dir.Y, Dir.X, 0);
        const float Sgn = Rand01(Seed) > 0.5f ? 1.f : -1.f;
        FVector Pos = Track[I] + Side * Sgn * RandRange(Seed, 820.f, 1250.f);
        Pos.Z = SurfaceHeightAt(Pos.X, Pos.Y);
        PeopleBase.Add(Pos);
        AddInstance(People, FTransform(FRotator(0, RandRange(Seed, 0, 360), 0), Pos + FVector(0, 0, 88), FVector(0.42f, 0.42f, 1.75f)), Clothes[k % 5]);
        AddInstance(People, FTransform(FRotator::ZeroRotator, Pos + FVector(0, 0, 205), FVector(0.34f, 0.34f, 0.42f)), LC(0.82f, 0.62f, 0.48f));
    }
    for (int32 k = 0; k < 26; ++k)
    {
        const FVector Pos(RandRange(Seed, -34000, 34000), RandRange(Seed, -34000, 34000), RandRange(Seed, 5200, 9000));
        BirdBase.Add(Pos);
        AddInstance(Birds, FTransform(FRotator(90, RandRange(Seed, 0, 360), 0), Pos, FVector(0.55f, 0.55f, 1.6f)), LC(0.12f, 0.12f, 0.14f));
    }
    for (int32 k = 0; k < 30; ++k)
    {
        const float A = RandRange(Seed, 0.f, 360.f), Rr = RandRange(Seed, 1500.f, 7600.f);
        FVector Pos = VillageCenter + FVector(FMath::Cos(FMath::DegreesToRadians(A)) * Rr, FMath::Sin(FMath::DegreesToRadians(A)) * Rr, 0);
        Pos.Z = SurfaceHeightAt(Pos.X, Pos.Y) + RandRange(Seed, 850.f, 1250.f);
        SmokeBase.Add(Pos);
        AddInstance(Smoke, FTransform(FRotator::ZeroRotator, Pos, FVector(1.6f, 1.6f, 1.2f)), LC(0.82f, 0.84f, 0.86f, 0.55f));
    }
}
void ARallyWorld::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Time += DeltaSeconds;
    if (Birds)
    {
        for (int32 i = 0; i < BirdBase.Num(); ++i)
        {
            const float A = Time * 0.16f + i * 1.7f;
            const FVector Pos = BirdBase[i] + FVector(FMath::Cos(A) * 2600.f, FMath::Sin(A) * 2600.f, FMath::Sin(Time * 1.4f + i) * 160.f);
            Birds->UpdateInstanceTransform(i, FTransform(FRotator(90, FMath::RadiansToDegrees(A) + 90.f, 0), Pos, FVector(0.55f, 0.55f, 1.6f)), false, false);
        }
        Birds->MarkRenderStateDirty();
    }
    if (People)
    {
        for (int32 i = 0; i < PeopleBase.Num(); ++i)
        {
            const float Bob = FMath::Abs(FMath::Sin(Time * 3.2f + i * 1.3f)) * 14.f;
            People->UpdateInstanceTransform(i * 2, FTransform(FRotator(0, i * 37.f, 0), PeopleBase[i] + FVector(0, 0, 88 + Bob), FVector(0.42f, 0.42f, 1.75f)), false, false);
            People->UpdateInstanceTransform(i * 2 + 1, FTransform(FRotator::ZeroRotator, PeopleBase[i] + FVector(0, 0, 205 + Bob), FVector(0.34f, 0.34f, 0.42f)), false, false);
        }
        People->MarkRenderStateDirty();
    }
    if (Smoke)
    {
        for (int32 i = 0; i < SmokeBase.Num(); ++i)
        {
            const float Ph = FMath::Frac(Time * 0.05f + i * 0.137f);
            const FVector Pos = SmokeBase[i] + FVector(Ph * 900.f, Ph * 260.f, Ph * 1500.f);
            const float S = 1.4f + Ph * 3.4f;
            Smoke->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Pos, FVector(S, S, S * 0.75f)), false, false);
        }
        Smoke->MarkRenderStateDirty();
    }
}
