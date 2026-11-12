#include "World/LanHotspot.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ALanHotspot::ALanHotspot()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	RootComponent = Collision;
	Collision->InitSphereRadius(100.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	GlowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlowMesh"));
	GlowMesh->SetupAttachment(Collision);
	GlowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale));

	FilmedAccentMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FilmedAccentMesh"));
	FilmedAccentMesh->SetupAttachment(Collision);
	FilmedAccentMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FilmedAccentMesh->SetRelativeLocation(FilmedAccentLocation);
	FilmedAccentMesh->SetRelativeScale3D(FilmedAccentScale);
	FilmedAccentMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		GlowMesh->SetStaticMesh(SphereMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		FilmedAccentMesh->SetStaticMesh(CylinderMesh.Object);
	}

	// Hard reference so cooking pulls it in. Placeholder emissive "Color" material until the art pass.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMat(TEXT("/Game/_Game/VFX/M_HotspotGlow.M_HotspotGlow"));
	if (GlowMat.Succeeded())
	{
		GlowMesh->SetMaterial(0, GlowMat.Object);
		FilmedAccentMesh->SetMaterial(0, GlowMat.Object);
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

		FilmedAccentMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		FilmedAccentMesh->SetMaterial(0, FilmedAccentMaterial);
	}

	SetFilmed(bFilmed);
}

void ALanHotspot::SetFilmed(const bool bInFilmed)
{
	bFilmed = bInFilmed;
	PulseTime = 0.0f;
	GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * (bFilmed ? FilmedScaleMultiplier : 1.0f)));
	FilmedAccentMesh->SetRelativeLocation(FilmedAccentLocation);
	FilmedAccentMesh->SetRelativeScale3D(FilmedAccentScale);
	FilmedAccentMesh->SetVisibility(bFilmed);
	SetActorTickEnabled(!bFilmed);

	if (GlowMaterial)
	{
		GlowMaterial->SetScalarParameterValue(TEXT("Glow"), bFilmed ? 0.0f : PulseMaxGlow);
		GlowMaterial->SetVectorParameterValue(TEXT("Color"), bFilmed ? FilmedColor : UnfilmedColor);
	}
	if (FilmedAccentMaterial)
	{
		FilmedAccentMaterial->SetScalarParameterValue(TEXT("Glow"), 0.0f);
		FilmedAccentMaterial->SetVectorParameterValue(TEXT("Color"), FilmedAccentColor);
	}
}

void ALanHotspot::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bFilmed && GlowMaterial)
	{
		PulseTime += DeltaSeconds;
		const float Pulse = 0.5f + 0.5f * FMath::Sin(PulseTime * PulseSpeed);
		GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * FMath::Lerp(PulseMinScale, PulseMaxScale, Pulse)));
		GlowMaterial->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(PulseMinGlow, PulseMaxGlow, Pulse));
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
