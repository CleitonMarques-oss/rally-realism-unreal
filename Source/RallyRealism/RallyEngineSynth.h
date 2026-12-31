#pragma once
#include "CoreMinimal.h"
#include "Sound/SynthComponent.h"
#include <atomic>
#include "RallyEngineSynth.generated.h"
UCLASS()
class URallyEngineSynth : public USynthComponent
{
    GENERATED_BODY()
public:
    URallyEngineSynth(const FObjectInitializer& ObjectInitializer);
    void SetEngine(float InRpm, float InLoad) { Rpm.store(InRpm); Load.store(InLoad); }
protected:
    virtual bool Init(int32& SampleRate) override;
    virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;
private:
    std::atomic<float> Rpm{900.f};
    std::atomic<float> Load{0.f};
    double Phase = 0.0;
    float SmoothRpm = 900.f;
    float Rate = 48000.f;
};
