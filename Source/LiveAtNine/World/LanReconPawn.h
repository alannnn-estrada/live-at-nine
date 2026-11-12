#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "LanReconPawn.generated.h"

class UCameraComponent;
class USceneComponent;

UCLASS()
class LIVEATNINE_API ALanReconPawn : public APawn
{
	GENERATED_BODY()

public:
	ALanReconPawn();

	UFUNCTION(BlueprintCallable, Category = "Recon Camera")
	void SetActive(bool bInActive);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	FVector FocusPoint = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera", meta = (ClampMin = "600.0", ClampMax = "4000.0"))
	float Distance = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera", meta = (ClampMin = "0.0"))
	float PanRadius = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	float OrbitSensitivity = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	float PanSensitivity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	float ZoomStep = 180.0f;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Recon Camera")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Recon Camera")
	TObjectPtr<UCameraComponent> Camera;

	FVector TargetFocusPoint = FVector::ZeroVector;
	FVector CurrentFocusPoint = FVector::ZeroVector;
	float TargetDistance = 1800.0f;
	float CurrentDistance = 1800.0f;
	float TargetYaw = 0.0f;
	float CurrentYaw = 0.0f;
	float TargetPitch = 45.0f;
	float CurrentPitch = 45.0f;
	bool bRmbDown = false;
	bool bMmbDown = false;
	bool bShiftDown = false;
	bool bActive = true;

	static void RegisterInputMappings();
	void BeginOrbit();
	void EndOrbit();
	void BeginPan();
	void EndPan();
	void BeginShift();
	void EndShift();
	void OrbitX(float Value);
	void OrbitY(float Value);
	void Zoom(float Value);
	void ClampFocus();
	void UpdateTickEnabled();
	bool IsSmoothingActive() const;
};

UCLASS()
class LIVEATNINE_API ALanReconPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
