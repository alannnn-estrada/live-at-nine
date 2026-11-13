#include "World/LanAmbientMotion.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "UI/LanUiMotion.h"

ULanAmbientMotion::ULanAmbientMotion()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void ULanAmbientMotion::BeginPlay()
{
	Super::BeginPlay();
	InitializeFromOwner();
}

void ULanAmbientMotion::InitializeMotion()
{
	InitializeFromOwner();
}

void ULanAmbientMotion::InitializeFromOwner()
{
	if (Mesh || !GetOwner())
	{
		return;
	}

	Mesh = GetOwner()->FindComponentByClass<UStaticMeshComponent>();
	if (!Mesh)
	{
		return;
	}

	// Level actors are placed Static; moving a Static component does nothing and spams a warning every frame.
	Mesh->SetMobility(EComponentMobility::Movable);
	BaseLocation = Mesh->GetRelativeLocation();
	BaseRotation = Mesh->GetRelativeRotation();
	Phase = FMath::FRandRange(0.0f, UE_TWO_PI);
	bSway = GetOwner()->ActorHasTag(TEXT("Sway"));
	bBob = GetOwner()->ActorHasTag(TEXT("Bob"));
	bSpin = GetOwner()->ActorHasTag(TEXT("Spin"));
	if (LanMotion::ReduceMotion())
	{
		Mesh->SetRelativeLocationAndRotation(BaseLocation, BaseRotation);
	}
	SetComponentTickEnabled(bSway || bBob || bSpin);
}

void ULanAmbientMotion::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Mesh)
	{
		return;
	}
	if (LanMotion::ReduceMotion())
	{
		Mesh->SetRelativeLocationAndRotation(BaseLocation, BaseRotation);
		return;
	}

	Elapsed += DeltaTime;
	const float Wave = Elapsed * UE_TWO_PI * FMath::Max(MotionFrequency, 0.01f) + Phase;
	FVector Location = BaseLocation;
	FRotator Rotation = BaseRotation;
	if (bSway)
	{
		Rotation.Pitch += FMath::Sin(Wave) * SwayDegrees;
		Rotation.Roll += FMath::Cos(Wave * 0.91f) * SwayDegrees;
	}
	if (bBob)
	{
		Location.Z += FMath::Sin(Wave * 0.8f) * BobAmplitude;
	}
	if (bSpin)
	{
		Rotation.Yaw += Elapsed * SpinDegreesPerSecond;
	}

	Mesh->SetRelativeLocationAndRotation(Location, Rotation);
}
