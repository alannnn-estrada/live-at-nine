#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LanAmbientMotion.generated.h"

class UStaticMeshComponent;

/** Cheap transform-only motion for tagged static mesh actors in the diorama. */
UCLASS(ClassGroup = (World), meta = (BlueprintSpawnableComponent))
class LIVEATNINE_API ULanAmbientMotion : public UActorComponent
{
	GENERATED_BODY()

public:
	ULanAmbientMotion();

	UPROPERTY(EditAnywhere, Category = "Ambient Motion")
	float SwayDegrees = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Ambient Motion")
	float BobAmplitude = 6.0f;

	UPROPERTY(EditAnywhere, Category = "Ambient Motion")
	float SpinDegreesPerSecond = 12.0f;

	UPROPERTY(EditAnywhere, Category = "Ambient Motion")
	float MotionFrequency = 0.25f;

	/** Used by ALanCityMood after dynamically attaching the component at runtime. */
	void InitializeMotion();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Mesh;

	FVector BaseLocation = FVector::ZeroVector;
	FRotator BaseRotation = FRotator::ZeroRotator;
	float Phase = 0.0f;
	float Elapsed = 0.0f;
	bool bSway = false;
	bool bBob = false;
	bool bSpin = false;

	void InitializeFromOwner();
};
