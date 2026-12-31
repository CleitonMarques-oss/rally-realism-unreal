#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyWorld.generated.h"
class UInstancedStaticMeshComponent;
UCLASS() class RALLYREALISM_API ARallyWorld:public AActor{GENERATED_BODY()
public: ARallyWorld(); virtual void BeginPlay() override; virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(EditAnywhere) int32 TreeCount=900; UPROPERTY(EditAnywhere) int32 RockCount=220; UPROPERTY(EditAnywhere) float TrackRadius=32000.f;
 UPROPERTY(EditAnywhere) int32 RainCount=900; UPROPERTY(EditAnywhere) float RainSpeed=2600.f;
private: void BuildTrack(); void Scatter(); void BuildSkyRainFog(); void BuildRain(); FVector TrackPoint(float T) const;
 UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> RainISM; TArray<FVector> RainPos; float RainTime=0.f;
};
