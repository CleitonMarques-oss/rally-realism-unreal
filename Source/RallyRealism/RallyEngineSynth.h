#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include <atomic>
#include "RallyEngineSynth.generated.h"
UCLASS()
class URallyEngineSynth : public USceneComponent
{
    GENERATED_BODY()
public:
    URallyEngineSynth(const FObjectInitializer& ObjectInitializer);
    void SetEngine(float InRpm, float InLoad) { Rpm.store(InRpm); Load.store(InLoad); }
    void Start() {}
    std::atomic<float> Rpm{900.f};
    std::atomic<float> Load{0.f};
};
