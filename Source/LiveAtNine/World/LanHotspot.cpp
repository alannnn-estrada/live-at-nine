#include "World/LanHotspot.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "UI/LanUiMotion.h"
#include "World/LanWorldMotion.h"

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
	GlowBaseLocation = GlowMesh->GetRelativeLocation();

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
	OnBeginCursorOver.AddDynamic(this, &ALanHotspot::HandleBeginCursorOver);
	OnEndCursorOver.AddDynamic(this, &ALanHotspot::HandleEndCursorOver);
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
	GlowBaseLocation = GlowMesh->GetRelativeLocation();
}

void ALanHotspot::SetFilmed(const bool bInFilmed)
{
	const bool bReduceMotion = LanMotion::ReduceMotion();
	const bool bWasFilmed = bFilmed;
	bFilmed = bInFilmed;
	PulseTime = 0.0f;
	IdleTime = 0.0f;
	HoverScale = 1.0f;
	HoverScaleVelocity = 0.0f;
	bHovered = false;
	bPopActive = !bReduceMotion && bFilmed && !bWasFilmed;
	PopElapsed = 0.0f;
	GlowMesh->SetRelativeLocation(GlowBaseLocation);
	GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * (bFilmed ? (bReduceMotion ? FilmedScaleMultiplier : 1.4f) : 1.0f)));
	FilmedAccentMesh->SetRelativeLocation(FilmedAccentLocation);
	FilmedAccentMesh->SetRelativeScale3D(FilmedAccentScale);
	FilmedAccentMesh->SetVisibility(bFilmed);
	SetActorTickEnabled(!bFilmed || bPopActive);

	if (GlowMaterial)
	{
		GlowMaterial->SetScalarParameterValue(TEXT("Glow"), bFilmed ? 0.0f : (bReduceMotion ? PulseMinGlow : PulseMaxGlow));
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
	if (LanMotion::ReduceMotion())
	{
		bPopActive = false;
		PulseTime = 0.0f;
		IdleTime = 0.0f;
		HoverScale = bHovered ? HoverScaleMultiplier : 1.0f;
		HoverScaleVelocity = 0.0f;
		GlowMesh->SetRelativeLocation(GlowBaseLocation);
		GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * (bFilmed ? FilmedScaleMultiplier : HoverScale)));
		if (GlowMaterial)
		{
			GlowMaterial->SetScalarParameterValue(TEXT("Glow"), bFilmed ? 0.0f : PulseMinGlow);
		}
		return;
	}

	if (bPopActive)
	{
		PopElapsed += DeltaSeconds;
		const float Pop = LanWorldMotion::HotspotPopScale(PopElapsed, PopDuration);
		GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * Pop));
		if (GlowMaterial)
		{
			GlowMaterial->SetScalarParameterValue(TEXT("Glow"), PulseMaxGlow * FMath::Clamp(Pop / 1.4f, 0.0f, 1.0f));
		}
		if (PopElapsed >= PopDuration)
		{
			bPopActive = false;
			GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * FilmedScaleMultiplier));
			if (GlowMaterial)
			{
				GlowMaterial->SetScalarParameterValue(TEXT("Glow"), 0.0f);
			}
			SetActorTickEnabled(false);
		}
		return;
	}

	if (!bFilmed)
	{
		PulseTime += DeltaSeconds;
		IdleTime += DeltaSeconds;
		HoverScale = LanWorldMotion::CriticallyDampedStep(HoverScale, bHovered ? HoverScaleMultiplier : 1.0f, HoverScaleVelocity, DeltaSeconds, 18.0f);
		const float Pulse = 0.5f + 0.5f * FMath::Sin(PulseTime * PulseSpeed);
		const float Bob = FMath::Sin(IdleTime * UE_TWO_PI / FMath::Max(IdleBobPeriod, KINDA_SMALL_NUMBER)) * IdleBobAmplitude;
		GlowMesh->SetRelativeLocation(GlowBaseLocation + FVector(0.0f, 0.0f, Bob));
		GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * FMath::Lerp(PulseMinScale, PulseMaxScale, Pulse) * HoverScale));
		if (GlowMaterial)
		{
			GlowMaterial->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(PulseMinGlow, PulseMaxGlow, Pulse));
		}
	}
}

void ALanHotspot::HandleActorClicked(AActor* TouchedActor, FKey ButtonPressed)
{
	if (TouchedActor == this)
	{
		Activate();
	}
}

void ALanHotspot::Activate()
{
	// A phone tap can arrive twice (emulated mouse click plus the touch picker); the second one must not film again.
	static double LastActivateSeconds = -10.0;
	const double Now = FPlatformTime::Seconds();
	if (bFilmed || Now - LastActivateSeconds < 0.4)
	{
		return;
	}

	LastActivateSeconds = Now;
	OnHotspotClicked.ExecuteIfBound(EventId);
}

void ALanHotspot::HandleBeginCursorOver(AActor* TouchedActor)
{
	if (TouchedActor == this && !bFilmed)
	{
		bHovered = true;
		if (LanMotion::ReduceMotion())
		{
			HoverScale = HoverScaleMultiplier;
			GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale * HoverScale));
		}
		else
		{
			SetActorTickEnabled(true);
		}
	}
}

void ALanHotspot::HandleEndCursorOver(AActor* TouchedActor)
{
	if (TouchedActor == this)
	{
		bHovered = false;
		if (!bFilmed && LanMotion::ReduceMotion())
		{
			HoverScale = 1.0f;
			GlowMesh->SetRelativeScale3D(FVector(UnfilmedScale));
		}
		if (bFilmed && !bPopActive)
		{
			SetActorTickEnabled(false);
		}
	}
}
