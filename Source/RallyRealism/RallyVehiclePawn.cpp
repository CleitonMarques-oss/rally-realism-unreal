#include "RallyVehiclePawn.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/InputComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
ARallyVehiclePawn::ARallyVehiclePawn(){PrimaryActorTick.bCanEverTick=true;AutoPossessPlayer=EAutoReceiveInput::Player0;
 Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));RootComponent=Body;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 if(Cube.Succeeded())Body->SetStaticMesh(Cube.Object); Body->SetRelativeScale3D(FVector(4.2f,1.9f,0.75f)); Body->SetCollisionProfileName(TEXT("Pawn"));
 for(int i=0;i<4;i++){auto* W=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"),i));W->SetupAttachment(Body);
  if(Cyl.Succeeded())W->SetStaticMesh(Cyl.Object);W->SetRelativeScale3D(FVector(0.65f,0.65f,0.35f));
  W->SetRelativeLocation(FVector(i<2?145.f:-145.f,(i%2?85.f:-85.f),-55.f));W->SetRelativeRotation(FRotator(0,0,90));Wheels.Add(W);}
 Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));Arm->SetupAttachment(RootComponent);Arm->TargetArmLength=750.f;Arm->SetRelativeRotation(FRotator(-14.f,0,0));Arm->bEnableCameraLag=true;Arm->CameraLagSpeed=4.f;
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));Camera->SetupAttachment(Arm);Camera->FieldOfView=72.f;}
void ARallyVehiclePawn::BeginPlay(){Super::BeginPlay();
 // blue/white livery via dynamic material (replace with imported car.glb mesh in editor)
 if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
  if(auto* M=UMaterialInstanceDynamic::Create(Base,this)){M->SetVectorParameterValue(TEXT("Color"),FLinearColor(0.02f,0.12f,0.85f));Body->SetMaterial(0,M);}}
float ARallyVehiclePawn::GetDriftDeg() const { if(Velocity.Size()<100)return 0; return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Velocity.GetSafeNormal(),GetActorForwardVector()),-1.f,1.f))); }
void ARallyVehiclePawn::Tick(float Dt){Super::Tick(Dt);
 // Pixel Streaming no celular: toque/mouse segurado dirige (cima acelera, baixo freia/re, lados viram)
 if(APlayerController* PC=Cast<APlayerController>(GetController())){
   float MX=0,MY=0; int32 SX=0,SY=0; PC->GetViewportSize(SX,SY);
   if(SX>0&&SY>0&&PC->GetMousePosition(MX,MY)&&PC->IsInputKeyDown(EKeys::LeftMouseButton)){
     Steer=FMath::Clamp((MX/SX-0.5f)*2.4f,-1.f,1.f);
     Throttle=MY<SY*0.62f?1.f:-0.65f;
   }
 }
 FVector Fwd=GetActorForwardVector(),Right=GetActorRightVector();
 float ForwardSpeed=FVector::DotProduct(Velocity,Fwd);
 bool Drifting=FMath::Abs(Steer)>0.55f&&ForwardSpeed>900.f;
 Velocity+=Fwd*Throttle*EngineAccel*Dt;
 if(bBrake)Velocity*=FMath::Exp(-2.2f*Dt);
 // lateral grip: kill sideways velocity, less while drifting = controlled slide
 float Lat=FVector::DotProduct(Velocity,Right); Velocity-=Right*Lat*(1.f-FMath::Exp(-(Drifting?DriftGrip:Grip)*Dt));
 Velocity*=FMath::Exp(-0.22f*Dt); if(Velocity.Size()>MaxSpeed)Velocity=Velocity.GetSafeNormal()*MaxSpeed;
 float TargetYaw=Steer*FMath::Clamp(ForwardSpeed/1400.f,-1.f,1.f)*(Drifting?95.f:62.f);
 YawRate=FMath::FInterpTo(YawRate,TargetYaw,Dt,5.f);
 AddActorWorldRotation(FRotator(0,YawRate*Dt,0));
 // simple suspension: body bob/roll from speed+steer (replace with Chaos raycast wheels for production)
 SuspPhase+=Dt*(2.f+Velocity.Size()/300.f);
 Body->SetRelativeLocation(FVector(0,0,FMath::Sin(SuspPhase)*4.f));
 Body->SetRelativeRotation(FRotator(FMath::Sin(SuspPhase*0.7f)*1.2f,0,-Steer*FMath::Clamp(ForwardSpeed/2000.f,0.f,1.f)*4.f));
 SetActorLocation(GetActorLocation()+Velocity*Dt,true);
 for(auto W:Wheels)W->AddLocalRotation(FRotator(ForwardSpeed*Dt*0.9f,0,0));
}
void ARallyVehiclePawn::SetupPlayerInputComponent(UInputComponent* I){Super::SetupPlayerInputComponent(I);
 I->BindAxis(TEXT("Throttle"),this,&ARallyVehiclePawn::SetThrottle); I->BindAxis(TEXT("Steer"),this,&ARallyVehiclePawn::SetSteer);}
