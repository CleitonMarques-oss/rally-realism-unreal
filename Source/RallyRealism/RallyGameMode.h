#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RallyGameMode.generated.h"
UCLASS() class RALLYREALISM_API ARallyGameMode:public AGameModeBase{GENERATED_BODY() public: ARallyGameMode(); virtual void BeginPlay() override;};