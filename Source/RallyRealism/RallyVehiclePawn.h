#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RallyVehiclePawn.generated.h"
class UStaticMeshComponent; class USpringArmComponent; class UCameraComponent; class UInputMappingContext; class UInputAction;
UCLASS() class RALLYREALISM_API ARallyVehiclePawn:public APawn{GENERATED_BODY()
public: ARallyVehiclePawn(); virtual void Tick(float Dt) override; virtual void SetupPlayerInputComponent(UInputComponent*) override;
 void SetThrottle(float V){Throttle=FMath::Clamp(V,-1.f,1.f);} void SetSteer(float V){Steer=FMath::Clamp(V,-1.f,1.f);} void SetBrake(bool B){bBrake=B;}
 float GetSpeedKmh() const {return Velocity.Size()*0.036f;} float GetDriftDeg() const;
 UPROPERTY(EditAnywhere) float EngineAccel=1400.f; UPROPERTY(EditAnywhere) float MaxSpeed=3800.f; UPROPERTY(EditAnywhere) float Grip=7.5f; UPROPERTY(EditAnywhere) float DriftGrip=2.2f;
protected: virtual void BeginPlay() override;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body; UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Arm; UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels; FVector Velocity=FVector::ZeroVector; float Throttle=0,Steer=0,YawRate=0; bool bBrake=false; float SuspPhase=0;
};