#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyWorld.generated.h"
UCLASS() class RALLYREALISM_API ARallyWorld:public AActor{GENERATED_BODY()
public: ARallyWorld(); virtual void BeginPlay() override;
 UPROPERTY(EditAnywhere) int32 TreeCount=900; UPROPERTY(EditAnywhere) int32 RockCount=220; UPROPERTY(EditAnywhere) float TrackRadius=32000.f;
private: void BuildTrack(); void Scatter(); void BuildSkyRainFog(); FVector TrackPoint(float T) const;
};