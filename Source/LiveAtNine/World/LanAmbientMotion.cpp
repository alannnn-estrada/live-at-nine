#include "World/LanAmbientMotion.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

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

	BaseLocation = Mesh->GetRelativeLocation();
	BaseRotation = Mesh->GetRelativeRotation();
	Phase = FMath::FRandRange(0.0f, UE_TWO_PI);
	bSway = GetOwner()->ActorHasTag(TEXT("Sway"));
	bBob = GetOwner()->ActorHasTag(TEXT("Bob"));
	bSpin = GetOwner()->ActorHasTag(TEXT("Spin"));
	SetComponentTickEnabled(bSway || bBob || bSpin);
}

void ULanAmbientMotion::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Mesh)
	{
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
