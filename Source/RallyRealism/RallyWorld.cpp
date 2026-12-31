#include "RallyWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyAtmosphere.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
static UStaticMesh* Mesh(const TCHAR* P){return LoadObject<UStaticMesh>(nullptr,P);}
// Imported CC0 GLB (see Docs/ASSETS-PBR.md): if the editor import exists use it, else placeholder.
static UStaticMesh* TryImported(const TCHAR* P){return LoadObject<UStaticMesh>(nullptr,P);}
static UMaterialInstanceDynamic* Mat(UObject* O,FLinearColor C,float Rough,float Metal=0){auto* M=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")),O);if(M){M->SetVectorParameterValue(TEXT("Color"),C);M->SetScalarParameterValue(TEXT("Roughness"),Rough);M->SetScalarParameterValue(TEXT("Metallic"),Metal);}return M;}
ARallyWorld::ARallyWorld(){PrimaryActorTick.bCanEverTick=true;}
FVector ARallyWorld::TrackPoint(float T) const {float A=T*2*PI;float R=TrackRadius*(1.f+0.28f*FMath::Sin(A*3.f)+0.12f*FMath::Cos(A*5.f));return FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0);}
void ARallyWorld::BeginPlay(){Super::BeginPlay();BuildSkyRainFog();BuildTrack();Scatter();BuildRain();}
void ARallyWorld::BuildRain(){
 // Fine falling streaks (thin stretched cylinders), recycled in a box around the start area.
 RainISM=NewObject<UInstancedStaticMeshComponent>(this);RainISM->RegisterComponent();
 RainISM->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
 RainISM->SetMaterial(0,Mat(this,FLinearColor(0.65f,0.78f,0.92f),0.05f));
 RainISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);RainISM->SetCastShadow(false);
 FRandomStream Rnd(777);FVector C=TrackPoint(0);
 for(int i=0;i<RainCount;i++){FVector P=C+FVector(Rnd.FRandRange(-6000,6000),Rnd.FRandRange(-6000,6000),Rnd.FRandRange(0,4500));RainPos.Add(P);
  RainISM->AddInstance(FTransform(FRotator(8.f,0,0),P,FVector(0.012f,0.012f,0.55f)));}
}
void ARallyWorld::Tick(float DeltaSeconds){Super::Tick(DeltaSeconds);if(!RainISM)return;RainTime+=DeltaSeconds;
 FVector C=TrackPoint(0);
 for(int i=0;i<RainPos.Num();i++){FVector& P=RainPos[i];P.Z-=RainSpeed*DeltaSeconds;P.X+=220.f*DeltaSeconds; // wind slant
  if(P.Z<20.f){P.Z=4500.f;P.X=C.X+FMath::FRandRange(-6000.f,6000.f);P.Y=C.Y+FMath::FRandRange(-6000.f,6000.f);}
  RainISM->UpdateInstanceTransform(i,FTransform(FRotator(8.f,0,0),P,FVector(0.012f,0.012f,0.55f)),false,false);}
 RainISM->MarkRenderStateDirty();
}
void ARallyWorld::BuildTrack(){
 // ground
 auto* G=NewObject<UStaticMeshComponent>(this);G->RegisterComponent();G->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Plane.Plane")));G->SetWorldScale3D(FVector(1600,1600,1));G->SetMaterial(0,Mat(this,FLinearColor(0.05f,0.09f,0.03f),0.95f));G->SetCollisionProfileName(TEXT("BlockAll"));
 // road segments + puddles (reflective low-roughness discs) + start arch markers
 auto* Road=NewObject<UInstancedStaticMeshComponent>(this);Road->RegisterComponent();Road->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cube.Cube")));Road->SetMaterial(0,Mat(this,FLinearColor(0.13f,0.09f,0.055f),0.32f)); // wet mud: low roughness = sky reflection
 auto* Rut=NewObject<UInstancedStaticMeshComponent>(this);Rut->RegisterComponent();Rut->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cube.Cube")));Rut->SetMaterial(0,Mat(this,FLinearColor(0.05f,0.035f,0.02f),0.18f));Rut->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 auto* Post=NewObject<UInstancedStaticMeshComponent>(this);Post->RegisterComponent();Post->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cube.Cube")));Post->SetMaterial(0,Mat(this,FLinearColor(0.85f,0.85f,0.85f),0.4f));
 auto* PostRed=NewObject<UInstancedStaticMeshComponent>(this);PostRed->RegisterComponent();PostRed->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cube.Cube")));PostRed->SetMaterial(0,Mat(this,FLinearColor(0.75f,0.05f,0.03f),0.4f));
 auto* Puddle=NewObject<UInstancedStaticMeshComponent>(this);Puddle->RegisterComponent();Puddle->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));Puddle->SetMaterial(0,Mat(this,FLinearColor(0.32f,0.42f,0.52f),0.02f,0.0f));
 FRandomStream Rnd(42);
 for(int i=0;i<360;i++){float T=i/360.f;FVector P=TrackPoint(T),N=TrackPoint(T+1/360.f);FRotator Rot=(N-P).Rotation();
  Road->AddInstance(FTransform(Rot,P+FVector(0,0,6),FVector(9.f,11.f,0.12f)));
  FVector Side=Rot.RotateVector(FVector(0,1,0));
  Rut->AddInstance(FTransform(Rot,P+Side*260.f+FVector(0,0,16),FVector(9.f,1.1f,0.05f)));
  Rut->AddInstance(FTransform(Rot,P-Side*260.f+FVector(0,0,16),FVector(9.f,1.1f,0.05f)));
  if(i%15==0){Post->AddInstance(FTransform(Rot,P+Side*1250.f+FVector(0,0,90),FVector(0.18f,0.18f,1.8f)));
   PostRed->AddInstance(FTransform(Rot,P+Side*1250.f+FVector(0,0,185),FVector(0.22f,0.22f,0.35f)));}
  if(i%9==0)Puddle->AddInstance(FTransform(FRotator::ZeroRotator,P+FVector(Rnd.FRandRange(-300,300),Rnd.FRandRange(-300,300),14),FVector(Rnd.FRandRange(4,9),Rnd.FRandRange(3,7),0.04f)));}
}
void ARallyWorld::Scatter(){
 // CC0 GLB import (Docs/ASSETS-PBR.md): /Game/Imported/{pine,fir,rock}; fallback = placeholders below.
 UStaticMesh* PineMesh=TryImported(TEXT("/Game/Imported/pine.pine"));
 UStaticMesh* FirMesh=TryImported(TEXT("/Game/Imported/fir.fir"));
 UStaticMesh* RockMesh=TryImported(TEXT("/Game/Imported/rock.rock"));
 auto* PineISM=NewObject<UInstancedStaticMeshComponent>(this);PineISM->RegisterComponent();if(PineMesh)PineISM->SetStaticMesh(PineMesh);
 auto* FirISM=NewObject<UInstancedStaticMeshComponent>(this);FirISM->RegisterComponent();if(FirMesh)FirISM->SetStaticMesh(FirMesh);
 auto* Trunk=NewObject<UInstancedStaticMeshComponent>(this);Trunk->RegisterComponent();Trunk->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));Trunk->SetMaterial(0,Mat(this,FLinearColor(0.16f,0.09f,0.05f),0.9f));
 auto* Canopy=NewObject<UInstancedStaticMeshComponent>(this);Canopy->RegisterComponent();Canopy->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cone.Cone")));Canopy->SetMaterial(0,Mat(this,FLinearColor(0.02f,0.14f,0.04f),0.85f));
 auto* Rock=NewObject<UInstancedStaticMeshComponent>(this);Rock->RegisterComponent();Rock->SetStaticMesh(RockMesh?RockMesh:Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));Rock->SetMaterial(0,Mat(this,FLinearColor(0.22f,0.22f,0.21f),0.8f));
 FRandomStream Rnd(1337);int Placed=0;
 while(Placed<TreeCount){FVector P(Rnd.FRandRange(-75000,75000),Rnd.FRandRange(-75000,75000),0);bool Near=false;
  for(int i=0;i<72;i++)if(FVector::Dist2D(P,TrackPoint(i/72.f))<1400.f){Near=true;break;} if(Near)continue;
  float S=Rnd.FRandRange(0.8f,1.7f);
  if(PineMesh||FirMesh){ // real CC0 tree, scale tuned in Docs/ASSETS-PBR.md after import check
   auto* Tgt=(FirMesh&&(Placed%3==0))?FirISM:PineISM; if(!Tgt->GetStaticMesh())Tgt=(Tgt==PineISM)?FirISM:PineISM;
   Tgt->AddInstance(FTransform(FRotator(0,Rnd.FRandRange(0,360),0),P,FVector(S,S,S)));Placed++;continue;}
  Trunk->AddInstance(FTransform(FRotator(0,Rnd.FRandRange(0,360),0),P+FVector(0,0,500*S),FVector(0.5f*S,0.5f*S,10.f*S)));
  Canopy->AddInstance(FTransform(FRotator(0,Rnd.FRandRange(0,360),0),P+FVector(0,0,1500*S),FVector(6.f*S,6.f*S,16.f*S)));Placed++;}
 for(int i=0;i<RockCount;i++){FVector P(Rnd.FRandRange(-70000,70000),Rnd.FRandRange(-70000,70000),60);float S=Rnd.FRandRange(0.6f,3.2f);
  Rock->AddInstance(FTransform(FRotator(Rnd.FRandRange(0,30),Rnd.FRandRange(0,360),0),P,FVector(S,S*0.7f,S*0.6f)));}
 auto* Bush=NewObject<UInstancedStaticMeshComponent>(this);Bush->RegisterComponent();Bush->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));Bush->SetMaterial(0,Mat(this,FLinearColor(0.03f,0.16f,0.05f),0.9f));
 auto* Grass=NewObject<UInstancedStaticMeshComponent>(this);Grass->RegisterComponent();Grass->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cone.Cone")));Grass->SetMaterial(0,Mat(this,FLinearColor(0.08f,0.28f,0.07f),0.85f));Grass->SetCastShadow(false);
 auto* Log=NewObject<UInstancedStaticMeshComponent>(this);Log->RegisterComponent();Log->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));Log->SetMaterial(0,Mat(this,FLinearColor(0.2f,0.12f,0.07f),0.95f));
 for(int i=0;i<700;i++){FVector P(Rnd.FRandRange(-72000,72000),Rnd.FRandRange(-72000,72000),0);bool Near=false;
  for(int j=0;j<72;j++)if(FVector::Dist2D(P,TrackPoint(j/72.f))<1150.f){Near=true;break;} if(Near)continue;
  float S=Rnd.FRandRange(0.7f,2.0f);Bush->AddInstance(FTransform(FRotator(0,Rnd.FRandRange(0,360),0),P+FVector(0,0,70*S),FVector(2.2f*S,2.2f*S,1.1f*S)));}
 for(int i=0;i<4000;i++){FVector P(Rnd.FRandRange(-72000,72000),Rnd.FRandRange(-72000,72000),0);bool Near=false;
  for(int j=0;j<72;j++)if(FVector::Dist2D(P,TrackPoint(j/72.f))<1050.f){Near=true;break;} if(Near)continue;
  float S=Rnd.FRandRange(0.5f,1.3f);Grass->AddInstance(FTransform(FRotator(Rnd.FRandRange(-8,8),Rnd.FRandRange(0,360),0),P+FVector(0,0,45*S),FVector(0.55f*S,0.55f*S,0.9f*S)));}
 for(int i=0;i<90;i++){FVector P(Rnd.FRandRange(-70000,70000),Rnd.FRandRange(-70000,70000),45);
  Log->AddInstance(FTransform(FRotator(90.f,Rnd.FRandRange(0,360),0),P,FVector(0.45f,0.45f,Rnd.FRandRange(3.f,6.f))));}
}
void ARallyWorld::BuildSkyRainFog(){
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();Sun->SetActorRotation(FRotator(-38.f,35.f,0));
 if(auto* C=Sun->GetComponentByClass<UDirectionalLightComponent>()){C->SetIntensity(2.2f);C->SetLightColor(FLinearColor(1.f,0.82f,0.62f));C->SetCastShadows(true);}
 auto* Sky=GetWorld()->SpawnActor<ASkyLight>();if(auto* C=Sky->GetComponentByClass<USkyLightComponent>()){C->SetIntensity(0.85f);C->SetCastShadows(true);}
 GetWorld()->SpawnActor<ASkyAtmosphere>();
 auto* PP=GetWorld()->SpawnActor<APostProcessVolume>();PP->bUnbound=true;
 PP->Settings.bOverride_BloomIntensity=true;PP->Settings.BloomIntensity=0.55f;
 PP->Settings.bOverride_VignetteIntensity=true;PP->Settings.VignetteIntensity=0.32f;
 PP->Settings.bOverride_ColorSaturation=true;PP->Settings.ColorSaturation=FVector4(1.08f,1.08f,1.08f,1.f);
 PP->Settings.bOverride_ColorContrast=true;PP->Settings.ColorContrast=FVector4(1.06f,1.06f,1.06f,1.f);
 PP->Settings.bOverride_AutoExposureBias=true;PP->Settings.AutoExposureBias=0.15f;
 auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>();if(auto* C=Fog->GetComponentByClass<UExponentialHeightFogComponent>()){C->SetFogDensity(0.010f);C->SetFogInscatteringColor(FLinearColor(0.55f,0.65f,0.75f));C->SetVolumetricFog(true);}
 // Rain streaks in BuildRain(); volumetric fog + low sun = god rays. Niagara NS_Rain can replace streaks later.
}
