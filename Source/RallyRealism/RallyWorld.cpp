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
static UStaticMesh* Mesh(const TCHAR* P){return LoadObject<UStaticMesh>(nullptr,P);}
static UMaterialInstanceDynamic* Mat(UObject* O,FLinearColor C,float Rough,float Metal=0){auto* M=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")),O);if(M){M->SetVectorParameterValue(TEXT("Color"),C);M->SetScalarParameterValue(TEXT("Roughness"),Rough);M->SetScalarParameterValue(TEXT("Metallic"),Metal);}return M;}
ARallyWorld::ARallyWorld(){PrimaryActorTick.bCanEverTick=false;}
FVector ARallyWorld::TrackPoint(float T) const {float A=T*2*PI;float R=TrackRadius*(1.f+0.28f*FMath::Sin(A*3.f)+0.12f*FMath::Cos(A*5.f));return FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0);}
void ARallyWorld::BeginPlay(){Super::BeginPlay();BuildSkyRainFog();BuildTrack();Scatter();}
void ARallyWorld::BuildTrack(){
 // ground
 auto* G=NewObject<UStaticMeshComponent>(this);G->RegisterComponent();G->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Plane.Plane")));G->SetWorldScale3D(FVector(1600,1600,1));G->SetMaterial(0,Mat(this,FLinearColor(0.05f,0.09f,0.03f),0.95f));G->SetCollisionProfileName(TEXT("BlockAll"));
 // road segments + puddles (reflective low-roughness discs) + start arch markers
 auto* Road=NewObject<UInstancedStaticMeshComponent>(this);Road->RegisterComponent();Road->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cube.Cube")));Road->SetMaterial(0,Mat(this,FLinearColor(0.16f,0.11f,0.07f),0.55f));
 auto* Puddle=NewObject<UInstancedStaticMeshComponent>(this);Puddle->RegisterComponent();Puddle->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));Puddle->SetMaterial(0,Mat(this,FLinearColor(0.25f,0.35f,0.45f),0.03f,0.1f));
 FRandomStream Rnd(42);
 for(int i=0;i<360;i++){float T=i/360.f;FVector P=TrackPoint(T),N=TrackPoint(T+1/360.f);FRotator Rot=(N-P).Rotation();
  Road->AddInstance(FTransform(Rot,P+FVector(0,0,6),FVector(9.f,11.f,0.12f)));
  if(i%9==0)Puddle->AddInstance(FTransform(FRotator::ZeroRotator,P+FVector(Rnd.FRandRange(-300,300),Rnd.FRandRange(-300,300),14),FVector(Rnd.FRandRange(4,9),Rnd.FRandRange(3,7),0.04f)));}
}
void ARallyWorld::Scatter(){
 // NOTE placeholders: import pine.glb/fir.glb/rock.glb (CC0, in rally-game) via Interchange and assign here for photoreal foliage.
 auto* Trunk=NewObject<UInstancedStaticMeshComponent>(this);Trunk->RegisterComponent();Trunk->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));Trunk->SetMaterial(0,Mat(this,FLinearColor(0.16f,0.09f,0.05f),0.9f));
 auto* Canopy=NewObject<UInstancedStaticMeshComponent>(this);Canopy->RegisterComponent();Canopy->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cone.Cone")));Canopy->SetMaterial(0,Mat(this,FLinearColor(0.02f,0.14f,0.04f),0.85f));
 auto* Rock=NewObject<UInstancedStaticMeshComponent>(this);Rock->RegisterComponent();Rock->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));Rock->SetMaterial(0,Mat(this,FLinearColor(0.22f,0.22f,0.21f),0.8f));
 FRandomStream Rnd(1337);int Placed=0;
 while(Placed<TreeCount){FVector P(Rnd.FRandRange(-75000,75000),Rnd.FRandRange(-75000,75000),0);bool Near=false;
  for(int i=0;i<72;i++)if(FVector::Dist2D(P,TrackPoint(i/72.f))<1400.f){Near=true;break;} if(Near)continue;
  float S=Rnd.FRandRange(0.8f,1.7f);Trunk->AddInstance(FTransform(FRotator(0,Rnd.FRandRange(0,360),0),P+FVector(0,0,500*S),FVector(0.5f*S,0.5f*S,10.f*S)));
  Canopy->AddInstance(FTransform(FRotator(0,Rnd.FRandRange(0,360),0),P+FVector(0,0,1500*S),FVector(6.f*S,6.f*S,16.f*S)));Placed++;}
 for(int i=0;i<RockCount;i++){FVector P(Rnd.FRandRange(-70000,70000),Rnd.FRandRange(-70000,70000),60);float S=Rnd.FRandRange(0.6f,3.2f);
  Rock->AddInstance(FTransform(FRotator(Rnd.FRandRange(0,30),Rnd.FRandRange(0,360),0),P,FVector(S,S*0.7f,S*0.6f)));}
}
void ARallyWorld::BuildSkyRainFog(){
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();Sun->SetActorRotation(FRotator(-38.f,35.f,0));
 if(auto* C=Sun->GetComponentByClass<UDirectionalLightComponent>()){C->SetIntensity(2.2f);C->SetLightColor(FLinearColor(1.f,0.82f,0.62f));C->SetCastShadows(true);}
 auto* Sky=GetWorld()->SpawnActor<ASkyLight>();if(auto* C=Sky->GetComponentByClass<USkyLightComponent>())C->SetIntensity(0.7f);
 auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>();if(auto* C=Fog->GetComponentByClass<UExponentialHeightFogComponent>()){C->SetFogDensity(0.012f);C->SetFogInscatteringColor(FLinearColor(0.55f,0.65f,0.75f));C->SetVolumetricFog(true);}
 // Rain: attach a Niagara system in editor (NS_Rain) or spawn streak instancing here; volumetric fog + sun = god rays through canopy.
}
