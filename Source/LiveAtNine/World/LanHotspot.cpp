#include "World/LanHotspot.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ALanHotspot::ALanHotspot()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	RootComponent = Collision;
	Collision->InitSphereRadius(100.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	GlowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlowMesh"));
	GlowMesh->SetupAttachment(Collision);
	GlowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GlowMesh->SetRelativeScale3D(FVector(1.5f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		GlowMesh->SetStaticMesh(SphereMesh.Object);
	}

	// Hard reference so cooking pulls it in. Placeholder emissive "Color" material until the art pass.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMat(TEXT("/Game/_Game/VFX/M_HotspotGlow.M_HotspotGlow"));
	if (GlowMat.Succeeded())
	{
		GlowMesh->SetMaterial(0, GlowMat.Object);
	}

	OnClicked.AddDynamic(this, &ALanHotspot::HandleActorClicked);
}

void ALanHotspot::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInterface* BaseMaterial = GlowMesh->GetMaterial(0);
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (BaseMaterial)
	{
		GlowMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		GlowMesh->SetMaterial(0, GlowMaterial);
	}

	SetFilmed(bFilmed);
}

void ALanHotspot::SetFilmed(const bool bInFilmed)
{
	bFilmed = bInFilmed;
	if (GlowMaterial)
	{
		GlowMaterial->SetScalarParameterValue(TEXT("Glow"), bFilmed ? 0.2f : 1.0f);
		// BasicShapeMaterial exposes "Color": placeholder look until the art pass (docs/ART.md palette)
		GlowMaterial->SetVectorParameterValue(TEXT("Color"), bFilmed ? FLinearColor(0.15f, 0.15f, 0.18f) : FLinearColor(1.0f, 0.62f, 0.05f));
	}
}

void ALanHotspot::HandleActorClicked(AActor* TouchedActor, FKey ButtonPressed)
{
	if (TouchedActor != this || bFilmed)
	{
		return;
	}

	OnHotspotClicked.ExecuteIfBound(EventId);
}
