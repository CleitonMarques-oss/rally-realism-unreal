#include "RallyGameMode.h"
#include "RallyWorld.h"
#include "RallyCar.h"
#include "RallyTraffic.h"
#include "RallyPlayerController.h"
#include "RallyHUD.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Async/Async.h"
#if PLATFORM_WINDOWS && __has_include("PixelStreamingDelegates.h")
#include "PixelStreamingDelegates.h"
#define RALLY_PIXEL_DELEGATES 1
#endif
ARallyGameMode::ARallyGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ARallyPlayerController::StaticClass();
    HUDClass = ARallyHUD::StaticClass();
}
void ARallyGameMode::StartPlay()
{
    Super::StartPlay();
    Terrain = GetWorld()->SpawnActor<ARallyWorld>();
    Terrain->Build();
    Car = GetWorld()->SpawnActor<ARallyCar>();
    Car->Init(Terrain);
    Traffic = GetWorld()->SpawnActor<ARallyTraffic>();
    Traffic->Init(Terrain, Car);
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->Possess(Car);
    int32 Level = 1;
    FParse::Value(FCommandLine::Get(), TEXT("RallyQuality="), Level);
    SetQuality(Level);
    Car->ResetToTrack(712);
#ifdef RALLY_PIXEL_DELEGATES
    if (UPixelStreamingDelegates* Delegates = UPixelStreamingDelegates::GetPixelStreamingDelegates())
    {
        TWeakObjectPtr<ARallyGameMode> Weak(this);
        Delegates->OnAllConnectionsClosedNative.AddLambda([Weak](auto&&...) { AsyncTask(ENamedThreads::GameThread, [Weak]() { if (Weak.IsValid()) Weak->SetPaused(true); }); });
    }
#endif
}
void ARallyGameMode::SetPaused(bool bValue) { bPaused = bValue; if (Car) Car->bHalted = bValue; if (Traffic) Traffic->bHalted = bValue; }
void ARallyGameMode::SetQuality(int32 Level)
{
    Quality = FMath::Clamp(Level, 0, 2);
    if (UGameUserSettings* Settings = GEngine->GetGameUserSettings()) { Settings->SetOverallScalabilityLevel(Quality + 1); Settings->ApplyNonResolutionSettings(); }
    const int32 Percent[3] = { 67, 85, 100 };
    GEngine->Exec(GetWorld(), *FString::Printf(TEXT("r.ScreenPercentage %d"), Percent[Quality]));
    GEngine->Exec(GetWorld(), TEXT("t.MaxFPS 60"));
}
void ARallyGameMode::Restart() { SetPaused(false); bFinished = false; Countdown = 3.99f; LapTime = 0.f; NextCheckpoint = 1; Car->ResetToTrack(712); }
void ARallyGameMode::ResetCar() { if (!bPaused) Car->ResetNearest(); }
void ARallyGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Car) return;
    Fps = FMath::Lerp(Fps, 1.f / FMath::Max(DeltaSeconds, 0.001f), 0.05f);
    Uptime += DeltaSeconds;
    SlowTime = (Uptime > 15.f && Fps < 50.f) ? SlowTime + DeltaSeconds : 0.f;
    if (SlowTime > 5.f && Quality > 0) { SetQuality(Quality - 1); SlowTime = 0.f; }
    Car->bFrozen = Countdown > 1.f;
    if (bPaused) return;
    if (Countdown > 0.f) Countdown -= DeltaSeconds;
    if (Countdown > 1.f || bFinished) return;
    LapTime += DeltaSeconds;
    const FVector P = Car->GetActorLocation();
    int32 I; float D, Z;
    Terrain->Query(float(P.X), float(P.Y), I, D, Z);
    const int32 TrackN = Terrain->Track.Num();
    const int32 Goal = (NextCheckpoint % Checkpoints) * (TrackN / Checkpoints);
    const int32 Raw = FMath::Abs(I - Goal);
    if (D < 1800.f && FMath::Min(Raw, TrackN - Raw) < 16)
    {
        if (NextCheckpoint < Checkpoints) { ++NextCheckpoint; return; }
        bFinished = true;
        LastTime = LapTime;
        if (BestTime <= 0.f || LapTime < BestTime) BestTime = LapTime;
        const FString Line = FString::Printf(TEXT("%s;%.3f\n"), *FDateTime::Now().ToString(), LapTime);
        FFileHelper::SaveStringToFile(Line, *(FPaths::ProjectSavedDir() / TEXT("Telemetria/voltas.csv")), FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
    }
}
