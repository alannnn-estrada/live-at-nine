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
	float PulseMinGlow = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseMaxGlow = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseMinScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseMaxScale = 1.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Motion")
	float IdleBobAmplitude = 12.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Motion")
	float IdleBobPeriod = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Motion")
	float HoverScaleMultiplier = 1.08f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Motion")
	float PopDuration = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	float PulseSpeed = 12.56637f;

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FLinearColor UnfilmedColor = FLinearColor(1.0f, 0.887923f, 0.19807f);

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FLinearColor FilmedColor = FLinearColor(1.0f, 0.921582f, 0.783538f);

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FLinearColor FilmedAccentColor = FLinearColor(1.0f, 0.102242f, 0.045186f);

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FVector FilmedAccentScale = FVector(1.2f, 1.2f, 0.1f);

	UPROPERTY(EditDefaultsOnly, Category = "Hotspot|Look")
	FVector FilmedAccentLocation = FVector(0.0f, 0.0f, -48.0f);

	FOnHotspotClicked OnHotspotClicked;

	UFUNCTION(BlueprintCallable, Category = "Hotspot")
	void SetFilmed(bool bInFilmed);

	/** Click/tap entry point shared by the mouse path and the touch picker; ignores a second activation within 0.4 s. */
	void Activate();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<UStaticMeshComponent> GlowMesh;

	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<UStaticMeshComponent> FilmedAccentMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlowMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FilmedAccentMaterial;

	float PulseTime = 0.0f;
	float HoverScale = 1.0f;
	float HoverScaleVelocity = 0.0f;
	float IdleTime = 0.0f;
	float PopElapsed = 0.0f;
	FVector GlowBaseLocation = FVector::ZeroVector;
	bool bHovered = false;
	bool bPopActive = false;

	UFUNCTION()
	void HandleActorClicked(AActor* TouchedActor, FKey ButtonPressed);

	UFUNCTION()
	void HandleBeginCursorOver(AActor* TouchedActor);

	UFUNCTION()
	void HandleEndCursorOver(AActor* TouchedActor);
};
