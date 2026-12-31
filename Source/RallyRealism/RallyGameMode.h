#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RallyGameMode.generated.h"
class ARallyWorld; class ARallyCar; class ARallyTraffic;
UCLASS()
class ARallyGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARallyGameMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void Restart();
    void SetPaused(bool bValue);
    void SetQuality(int32 Level);
    void ResetCar();
    bool bPaused = false;
    bool bFinished = false;
    float Countdown = 3.99f;
    float LapTime = 0.f;
    float LastTime = 0.f;
    float BestTime = 0.f;
    float Fps = 60.f;
    int32 NextCheckpoint = 1;
    int32 Quality = 1;
    static constexpr int32 Checkpoints = 8;
    UPROPERTY() TObjectPtr<ARallyWorld> Terrain;
    UPROPERTY() TObjectPtr<ARallyCar> Car;
    UPROPERTY() TObjectPtr<ARallyTraffic> Traffic;
private:
    float SlowTime = 0.f;
    float Uptime = 0.f;
};
