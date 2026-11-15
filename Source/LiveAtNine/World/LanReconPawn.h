#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "LanReconPawn.generated.h"

class UCameraComponent;
class USceneComponent;

namespace LanReconCameraTuning
{
	constexpr float DefaultPitchDegrees = 36.0f; // Retuned 45 -> 42 -> 36 so the sprawl and its skyline fill the view behind the board.
	constexpr float SprawlPanRadiusUU = 18000.0f; // Retuned from 1200 uu to 0.6 * the 30000 uu sprawl extent.
}

namespace LanReconCameraInput
{
	constexpr float StickDeadZone = 0.1f;
	constexpr float StickReferenceHz = 60.0f;

	LIVEATNINE_API float ApplyDeadZone(float Value);
	LIVEATNINE_API FVector2D StickToPanDelta(const FVector2D& Stick, float Sensitivity, float DeltaSeconds);
	LIVEATNINE_API FVector2D StickToOrbitDelta(const FVector2D& Stick, float Sensitivity, float DeltaSeconds);
}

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
	float Distance = 3600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera", meta = (ClampMin = "0.0"))
	float PanRadius = LanReconCameraTuning::SprawlPanRadiusUU;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	float OrbitSensitivity = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	float PanSensitivity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recon Camera")
	float ZoomStep = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "600.0", ClampMax = "4000.0"))
	float BroadcastFocusDistance = 1750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "20.0", ClampMax = "80.0"))
	float BroadcastFocusPitch = 33.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float BroadcastFocusInterpSpeed = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float BroadcastDriftDegreesPerSecond = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float BroadcastFocusTransitionSeconds = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BroadcastSwayDegrees = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Broadcast Camera", meta = (ClampMin = "0.01", ClampMax = "2.0"))
	float BroadcastSwayHz = 0.15f;

	UFUNCTION(BlueprintCallable, Category = "Broadcast Camera")
	void BeginBroadcastFocus(const FVector& Point, float InDistance, float InYawOffsetDeg);

	UFUNCTION(BlueprintCallable, Category = "Broadcast Camera")
	void EndBroadcastFocus(bool bWide);

	UFUNCTION(BlueprintPure, Category = "Broadcast Camera")
	bool IsBroadcastFocused() const;

	/** Temporarily drives the recon camera to an exact world-space shot. */
	UFUNCTION(BlueprintCallable, Category = "Broadcast Camera")
	void BeginFreeShot(const FVector& Location, const FRotator& Rotation, float FovDegrees, float BlendSeconds);

	/** Restores the recon camera state that was active before BeginFreeShot. */
	UFUNCTION(BlueprintCallable, Category = "Broadcast Camera")
	void EndFreeShot();

	/** Updates the field of view of an active free shot without restarting its blend. */
	UFUNCTION(BlueprintCallable, Category = "Broadcast Camera")
	void SetFreeShotFov(float FovDegrees);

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
	float TargetDistance = 3600.0f;
	float CurrentDistance = 3600.0f;
	float TargetYaw = 0.0f;
	float CurrentYaw = 0.0f;
	float TargetPitch = LanReconCameraTuning::DefaultPitchDegrees;
	float CurrentPitch = LanReconCameraTuning::DefaultPitchDegrees;
	FVector FocusVelocity = FVector::ZeroVector;
	float DistanceVelocity = 0.0f;
	float YawVelocity = 0.0f;
	float PitchVelocity = 0.0f;
	FVector2D LeftStickInput = FVector2D::ZeroVector;
	FVector2D RightStickInput = FVector2D::ZeroVector;
	bool bRmbDown = false;
	bool bMmbDown = false;
	bool bShiftDown = false;
	bool bActive = true;
	bool bBroadcastFocused = false;
	bool bBroadcastReturning = false;
	bool bFreeShot = false;
	bool bFreeShotTransition = false;
	FVector BroadcastHomeFocusPoint = FVector::ZeroVector;
	float BroadcastHomeDistance = 3600.0f;
	float BroadcastHomeYaw = 0.0f;
	float BroadcastHomePitch = LanReconCameraTuning::DefaultPitchDegrees;
	float BroadcastBaseYaw = 0.0f;
	float BroadcastDriftElapsed = 0.0f;
	float BroadcastSwayElapsed = 0.0f;
	float BroadcastTransitionElapsed = 0.0f;
	FVector BroadcastTransitionStartFocus = FVector::ZeroVector;
	float BroadcastTransitionStartDistance = 3600.0f;
	float BroadcastTransitionStartYaw = 0.0f;
	float BroadcastTransitionStartPitch = LanReconCameraTuning::DefaultPitchDegrees;
	bool bBroadcastTransition = false;
	FVector FreeShotHomeFocusPoint = FVector::ZeroVector;
	float FreeShotHomeDistance = 3600.0f;
	float FreeShotHomeYaw = 0.0f;
	float FreeShotHomePitch = LanReconCameraTuning::DefaultPitchDegrees;
	float FreeShotHomeFov = 90.0f;
	FVector FreeShotStartLocation = FVector::ZeroVector;
	FRotator FreeShotStartRotation = FRotator::ZeroRotator;
	float FreeShotStartFov = 90.0f;
	FVector FreeShotTargetLocation = FVector::ZeroVector;
	FRotator FreeShotTargetRotation = FRotator::ZeroRotator;
	float FreeShotTargetFov = 90.0f;
	float FreeShotBlendSeconds = 0.0f;
	float FreeShotBlendElapsed = 0.0f;

	static void RegisterInputMappings();
	void BeginOrbit();
	void EndOrbit();
	void BeginPan();
	void EndPan();
	void BeginShift();
	void EndShift();
	void OrbitX(float Value);
	void OrbitY(float Value);
	void TouchPanX(float Value);
	void TouchPanY(float Value);
	void TouchOrbitX(float Value);
	void TouchOrbitY(float Value);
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
	virtual void SetupInputComponent() override;

private:
	void HandleTouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
	void HandleTouchReleased(ETouchIndex::Type FingerIndex, FVector Location);

	FVector2D TouchStart = FVector2D::ZeroVector;
	double TouchStartSeconds = 0.0;
	bool bTouchTracking = false;
};
