#include "RallyHUD.h"
#include "RallyVehiclePawn.h"
#include "Engine/Canvas.h"
void ARallyHUD::DrawHUD(){Super::DrawHUD();auto* P=Cast<ARallyVehiclePawn>(GetOwningPawn());if(!P||!Canvas)return;
 FString S=FString::Printf(TEXT("%.0f km/h   drift %.0f deg"),P->GetSpeedKmh(),P->GetDriftDeg());
 DrawText(S,FLinearColor::White,40,60,nullptr,2.f);
 // Touch zones (also bind EnhancedInput Touch): left/right steer bottom-left, brake/gas bottom-right. Drawn as guides.
 float W=Canvas->SizeX,H=Canvas->SizeY;FLinearColor C(1,1,1,0.18f);
 DrawRect(C,20,H-220,150,180);DrawRect(C,190,H-220,150,180);DrawRect(C,W-340,H-220,150,180);DrawRect(C,W-170,H-220,150,180);
 DrawText(TEXT("<"),FLinearColor::White,75,H-160,nullptr,3.f);DrawText(TEXT(">"),FLinearColor::White,245,H-160,nullptr,3.f);
 DrawText(TEXT("FREIO"),FLinearColor::White,W-320,H-160,nullptr,1.6f);DrawText(TEXT("ACELERA"),FLinearColor::White,W-165,H-160,nullptr,1.6f);}
