#include "RallyPlayerController.h"
#include "RallyGameMode.h"
#include "RallyCar.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
ARallyPlayerController::ARallyPlayerController() { bShowMouseCursor = false; }
FBox2D ARallyPlayerController::ButtonRect(int32 Id, float W, float H)
{
    float Safe = 0.04f;
    FParse::Value(FCommandLine::Get(), TEXT("SafeMargin="), Safe);
    const float S = H / 1080.f, Mx = W * Safe, My = H * Safe;
    auto Box = [](float X, float Y, float Bw, float Bh) { return FBox2D(FVector2D(X, Y), FVector2D(X + Bw, Y + Bh)); };
    switch (Id)
    {
    case RB_Steer: return Box(Mx, H - My - 340 * S, 660 * S, 340 * S);
    case RB_Gas: return Box(W - Mx - 300 * S, H - My - 480 * S, 300 * S, 480 * S);
    case RB_Brake: return Box(W - Mx - 620 * S, H - My - 300 * S, 300 * S, 300 * S);
    case RB_Hand: return Box(W - Mx - 620 * S, H - My - 510 * S, 300 * S, 190 * S);
    case RB_Pause: return Box(W - Mx - 180 * S, My, 180 * S, 130 * S);
    case RB_Reset: return Box(W - Mx - 375 * S, My, 180 * S, 130 * S);
    case RB_Cam: return Box(W - Mx - 570 * S, My, 180 * S, 130 * S);
    case RB_Quality: return Box(W - Mx - 765 * S, My, 180 * S, 130 * S);
    case RB_Fps: return Box(W - Mx - 960 * S, My, 180 * S, 130 * S);
    default: return Box(W * 0.5f - 280 * S, H * 0.52f, 560 * S, 170 * S);
    }
}
void ARallyPlayerController::Press(int32 Id)
{
    ARallyGameMode* GM = GetWorld()->GetAuthGameMode<ARallyGameMode>();
    if (!GM || !GM->Car) return;
    if (Id == RB_Cam) GM->Car->ToggleCamera();
    if (Id == RB_Reset) GM->ResetCar();
    if (Id == RB_Pause) GM->SetPaused(!GM->bPaused);
    if (Id == RB_Fps) bShowFps = !bShowFps;
    if (Id == RB_Quality) GM->SetQuality((GM->Quality + 1) % 3);
    if (Id == RB_Restart) GM->Restart();
}
void ARallyPlayerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    ARallyGameMode* GM = GetWorld()->GetAuthGameMode<ARallyGameMode>();
    int32 W = 0, H = 0;
    GetViewportSize(W, H);
    if (!GM || !GM->Car || W <= 0 || H <= 0) return;
    for (bool& B : Held) B = false;
    float TouchSteer = 0.f;
    for (int32 F = 0; F < 10; ++F)
    {
        float X = 0.f, Y = 0.f; bool bDown = false;
        GetInputTouchState(ETouchIndex::Type(F), X, Y, bDown);
        if (!bDown) { bWasDown[F] = false; Captured[F] = -1; continue; }
        int32 Over = -1;
        for (int32 Id = 0; Id < RB_Count; ++Id)
        {
            if (Id == RB_Restart && !GM->bPaused && !GM->bFinished) continue;
            if (ButtonRect(Id, W, H).IsInside(FVector2D(X, Y))) { Over = Id; break; }
        }
        if (!bWasDown[F]) { Captured[F] = Over; if (Over >= RB_Cam) Press(Over); }
        else if (Captured[F] >= RB_Gas && Captured[F] <= RB_Hand && Over >= RB_Gas && Over <= RB_Hand) Captured[F] = Over;
        bWasDown[F] = true;
        const int32 C = Captured[F];
        if (C < 0) continue;
        Held[C] = true;
        if (C == RB_Steer)
        {
            const FBox2D R = ButtonRect(RB_Steer, W, H);
            const float Raw = FMath::Clamp(float((X - R.GetCenter().X) / (R.GetSize().X * 0.38)), -1.f, 1.f);
            TouchSteer = FMath::Sign(Raw) * FMath::Pow(FMath::Abs(Raw), 1.25f);
        }
    }
    const bool bKeyGas = IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up);
    const bool bKeyBrake = IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down);
    const float GasWant = FMath::Max((Held[RB_Gas] || bKeyGas) ? 1.f : 0.f, GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis));
    const float BrakeWant = FMath::Max((Held[RB_Brake] || bKeyBrake) ? 1.f : 0.f, GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis));
    float SteerWant = TouchSteer;
    if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left)) SteerWant = -1.f;
    if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) SteerWant = 1.f;
    const float Stick = GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    if (FMath::Abs(Stick) > 0.15f) SteerWant = Stick;
    Gas = GasWant > 0.f ? FMath::FInterpTo(FMath::Max(Gas, 0.4f * GasWant), GasWant, DeltaSeconds, 7.f) : 0.f;
    Brk = BrakeWant > 0.f ? FMath::FInterpTo(FMath::Max(Brk, 0.4f * BrakeWant), BrakeWant, DeltaSeconds, 9.f) : 0.f;
    Steer = FMath::FInterpTo(Steer, SteerWant, DeltaSeconds, 14.f);
    SteerView = Steer;
    GM->Car->Drive.Throttle = Gas;
    GM->Car->Drive.Brake = Brk;
    GM->Car->Drive.Steer = Steer;
    GM->Car->Drive.bHand = Held[RB_Hand] || IsInputKeyDown(EKeys::SpaceBar) || IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
    if (WasInputKeyJustPressed(EKeys::C) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)) Press(RB_Cam);
    if (WasInputKeyJustPressed(EKeys::R) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)) Press(RB_Reset);
    if (WasInputKeyJustPressed(EKeys::P) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)) Press(RB_Pause);
    if (WasInputKeyJustPressed(EKeys::F)) Press(RB_Fps);
    if (WasInputKeyJustPressed(EKeys::Q)) Press(RB_Quality);
    if (WasInputKeyJustPressed(EKeys::Enter)) Press(RB_Restart);
}
