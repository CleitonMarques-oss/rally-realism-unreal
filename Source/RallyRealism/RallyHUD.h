#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RallyHUD.generated.h"
UCLASS() class RALLYREALISM_API ARallyHUD:public AHUD{GENERATED_BODY() public: virtual void DrawHUD() override;};