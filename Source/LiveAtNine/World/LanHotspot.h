#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LanHotspot.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

DECLARE_DELEGATE_OneParam(FOnHotspotClicked, FName);

/**
 * Main must bind OnHotspotClicked to ILanRunView::FilmClip(EventId), then bind
 * ULanRunSubsystem::OnClipFilmed to SetFilmed so accepted clips switch to the filmed state.
 */
UCLASS()
class LIVEATNINE_API ALanHotspot : public AActor
{
	GENERATED_BODY()

public:
	ALanHotspot();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	FName EventId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	FName District;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	bool bFilmed = false;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float UnfilmedScale = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float FilmedScaleMultiplier = 0.7f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseMinGlow = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseMaxGlow = 1.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseSpeed = 3.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FLinearColor UnfilmedColor = FLinearColor(1.0f, 0.887923f, 0.19807f);

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FLinearColor FilmedColor = FLinearColor(0.01161f, 0.01444f, 0.04231f);

	FOnHotspotClicked OnHotspotClicked;

	UFUNCTION(BlueprintCallable, Category = "Hotspot")
	void SetFilmed(bool bInFilmed);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<UStaticMeshComponent> GlowMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlowMaterial;

	float PulseTime = 0.0f;

	UFUNCTION()
	void HandleActorClicked(AActor* TouchedActor, FKey ButtonPressed);
};
