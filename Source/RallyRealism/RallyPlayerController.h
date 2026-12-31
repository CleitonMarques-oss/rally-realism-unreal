#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RallyPlayerController.generated.h"
enum ERallyButton : int32 { RB_Steer, RB_Gas, RB_Brake, RB_Hand, RB_Cam, RB_Reset, RB_Pause, RB_Fps, RB_Quality, RB_Restart, RB_Count };
UCLASS()
class ARallyPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    ARallyPlayerController();
    virtual void PlayerTick(float DeltaSeconds) override;
    static FBox2D ButtonRect(int32 Id, float W, float H);
    bool Held[RB_Count] = {};
    float SteerView = 0.f;
    bool bShowFps = false;
private:
    void Press(int32 Id);
    int32 Captured[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    bool bWasDown[10] = {};
    float Gas = 0.f, Brk = 0.f, Steer = 0.f;
};
