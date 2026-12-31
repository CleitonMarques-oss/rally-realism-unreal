#include "RallyGameMode.h"
#include "RallyVehiclePawn.h"
#include "RallyWorld.h"
#include "RallyHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
ARallyGameMode::ARallyGameMode(){DefaultPawnClass=ARallyVehiclePawn::StaticClass();HUDClass=ARallyHUD::StaticClass();}
void ARallyGameMode::BeginPlay(){Super::BeginPlay();GetWorld()->SpawnActor<ARallyWorld>(FVector::ZeroVector,FRotator::ZeroRotator);
 if(auto* P=GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr)P->SetActorLocation(FVector(32000,0,160));}
