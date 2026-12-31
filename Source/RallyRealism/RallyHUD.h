#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RallyHUD.generated.h"
UCLASS()
class ARallyHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void Label(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color, bool bCenter);
};
