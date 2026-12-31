#include "RallyHUD.h"
#include "RallyGameMode.h"
#include "RallyCar.h"
#include "RallyPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
void ARallyHUD::Label(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color, bool bCenter)
{
    UFont* Font = GEngine->GetLargeFont();
    float Tw = 0.f, Th = 0.f;
    GetTextSize(Text, Tw, Th, Font, Scale);
    if (bCenter) { X -= Tw * 0.5f; Y -= Th * 0.5f; }
    DrawText(Text, FLinearColor(0, 0, 0, 0.8f), X + 2, Y + 2, Font, Scale);
    DrawText(Text, Color, X, Y, Font, Scale);
}
void ARallyHUD::DrawHUD()
{
    Super::DrawHUD();
    ARallyGameMode* GM = GetWorld()->GetAuthGameMode<ARallyGameMode>();
    ARallyPlayerController* PC = Cast<ARallyPlayerController>(GetOwningPlayerController());
    if (!Canvas || !GM || !GM->Car || !PC) return;
    const float W = Canvas->SizeX, H = Canvas->SizeY, S = H / 1080.f;
    const FLinearColor White = FLinearColor::White, Yellow(1.f, 0.8f, 0.1f);
    const TCHAR* Names[RB_Count] = { TEXT(""), TEXT("ACELERA"), TEXT("FREIO / RE"), TEXT("MAO"), TEXT("CAMERA"), TEXT("RESET"), TEXT("PAUSA"), TEXT("FPS"), TEXT("QUAL"), TEXT("REINICIAR") };
    for (int32 Id = 0; Id < RB_Count; ++Id)
    {
        if (Id == RB_Restart && !GM->bPaused && !GM->bFinished) continue;
        const FBox2D R = ARallyPlayerController::ButtonRect(Id, W, H);
        const FVector2D Size = R.GetSize(), Center = R.GetCenter();
        DrawRect(PC->Held[Id] ? FLinearColor(1.f, 0.7f, 0.1f, 0.55f) : FLinearColor(0.02f, 0.02f, 0.02f, 0.3f), R.Min.X, R.Min.Y, Size.X, Size.Y);
        if (Id == RB_Steer)
        {
            const float Knob = Center.X + PC->SteerView * Size.X * 0.38f;
            DrawRect(FLinearColor(1, 1, 1, 0.35f), Center.X - 2, R.Min.Y + 20 * S, 4, Size.Y - 40 * S);
            DrawRect(FLinearColor(1, 1, 1, 0.65f), Knob - 60 * S, Center.Y - 90 * S, 120 * S, 180 * S);
            Label(TEXT("<"), R.Min.X + 50 * S, Center.Y, 3.f * S, White, true);
            Label(TEXT(">"), R.Max.X - 50 * S, Center.Y, 3.f * S, White, true);
        }
        else Label(Names[Id], Center.X, Center.Y, 1.7f * S, White, true);
    }
    auto Time = [](float T) { return FString::Printf(TEXT("%02d:%05.2f"), int32(T) / 60, FMath::Fmod(T, 60.f)); };
    const float X = W * 0.04f, Y = H * 0.04f;
    Label(Time(GM->LapTime), X, Y, 3.f * S, White, false);
    Label(FString::Printf(TEXT("CP %d/%d MELHOR %s"), GM->NextCheckpoint - 1, ARallyGameMode::Checkpoints, GM->BestTime > 0.f ? *Time(GM->BestTime) : TEXT("--")), X, Y + 80 * S, 1.6f * S, White, false);
    Label(FString::Printf(TEXT("%3.0f km/h %d"), GM->Car->SpeedKmh, GM->Car->Gear), W * 0.5f, H - 100 * S, 3.f * S, White, true);
    DrawRect(Yellow, W * 0.5f - 150 * S, H - 55 * S, 300 * S * FMath::Clamp(GM->Car->Rpm / 7000.f, 0.f, 1.f), 14 * S);
    if (PC->bShowFps) Label(FString::Printf(TEXT("FPS %.0f Q%d %dx%d"), GM->Fps, GM->Quality, Canvas->SizeX, Canvas->SizeY), X, Y + 130 * S, 1.6f * S, Yellow, false);
    if (GM->bPaused) Label(TEXT("PAUSADO - toque em PAUSA para continuar"), W * 0.5f, H * 0.35f, 2.4f * S, Yellow, true);
    else if (GM->bFinished) Label(FString::Printf(TEXT("VOLTA COMPLETA %s"), *Time(GM->LastTime)), W * 0.5f, H * 0.35f, 3.f * S, Yellow, true);
    else if (GM->Countdown > 1.f) Label(FString::FromInt(int32(GM->Countdown)), W * 0.5f, H * 0.35f, 8.f * S, Yellow, true);
    else if (GM->Countdown > 0.f) Label(TEXT("VAI!"), W * 0.5f, H * 0.35f, 6.f * S, Yellow, true);
}
