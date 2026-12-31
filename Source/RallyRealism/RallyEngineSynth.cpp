#include "RallyEngineSynth.h"
URallyEngineSynth::URallyEngineSynth(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) { NumChannels = 1; }
bool URallyEngineSynth::Init(int32& SampleRate) { NumChannels = 1; Rate = float(SampleRate); return true; }
int32 URallyEngineSynth::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
    const float L = Load.load();
    const float Target = Rpm.load();
    for (int32 I = 0; I < NumSamples; ++I)
    {
        SmoothRpm += (Target - SmoothRpm) * 0.0008f;
        Phase += (SmoothRpm / 30.f) / Rate;
        if (Phase > 1024.0) Phase -= 1024.0;
        const float P = float(Phase);
        const float S = 0.5f * FMath::Sin(2.f * PI * P) + 0.25f * FMath::Sin(4.f * PI * P) + 0.3f * (2.f * FMath::Frac(P * 0.5f) - 1.f) + (FMath::FRand() - 0.5f) * 0.25f * L;
        OutAudio[I] = S * (0.16f + 0.14f * L);
    }
    return NumSamples;
}
