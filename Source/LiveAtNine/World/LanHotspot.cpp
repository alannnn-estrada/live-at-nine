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
	GlowMesh->SetRelativeScale3D(FVector(0.75f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		GlowMesh->SetStaticMesh(SphereMesh.Object);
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
	}
}

void ALanHotspot::HandleActorClicked(AActor* TouchedActor, FKey ButtonPressed)
{
	if (TouchedActor != this || bFilmed)
	{
		return;
	}

	SetFilmed(true);
	OnHotspotClicked.ExecuteIfBound(Id);
}
