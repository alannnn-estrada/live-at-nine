#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LanHotspot.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

DECLARE_DELEGATE_OneParam(FOnHotspotClicked, FName);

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

	FOnHotspotClicked OnHotspotClicked;

	UFUNCTION(BlueprintCallable, Category = "Hotspot")
	void SetFilmed(bool bInFilmed);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Hotspot")
	TObjectPtr<UStaticMeshComponent> GlowMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlowMaterial;

	UFUNCTION()
	void HandleActorClicked(AActor* TouchedActor, FKey ButtonPressed);
};
