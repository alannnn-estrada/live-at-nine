#include "World/LanReconPawn.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "UI/LanUiMotion.h"
#include "World/LanHotspot.h"
#include "World/LanWorldMotion.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

namespace
{
	bool bReconMappingsRegistered = false;
}

namespace LanReconCameraInput
{
	float ApplyDeadZone(const float Value)
	{
		return FMath::Abs(Value) < StickDeadZone ? 0.0f : Value;
	}

	FVector2D StickToPanDelta(const FVector2D& Stick, const float Sensitivity, const float DeltaSeconds)
	{
		const float FrameScale = FMath::Max(DeltaSeconds, 0.0f) * StickReferenceHz;
		return FVector2D(ApplyDeadZone(static_cast<float>(Stick.X)), ApplyDeadZone(static_cast<float>(Stick.Y))) * Sensitivity * FrameScale;
	}

	FVector2D StickToOrbitDelta(const FVector2D& Stick, const float Sensitivity, const float DeltaSeconds)
	{
		const float FrameScale = FMath::Max(DeltaSeconds, 0.0f) * StickReferenceHz;
		return FVector2D(
			ApplyDeadZone(static_cast<float>(Stick.X)),
			-ApplyDeadZone(static_cast<float>(Stick.Y))) * Sensitivity * FrameScale;
	}
}

ALanReconPawn::ALanReconPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("ReconCamera"));
	Camera->SetupAttachment(SceneRoot);
	Camera->bUsePawnControlRotation = false;

	AutoPossessPlayer = EAutoReceiveInput::Disabled;
}

void ALanReconPawn::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	RegisterInputMappings();
}

void ALanReconPawn::RegisterInputMappings()
{
	if (bReconMappingsRegistered)
	{
		return;
	}

	bReconMappingsRegistered = true;
	UPlayerInput::AddEngineDefinedActionMapping(FInputActionKeyMapping(TEXT("ReconOrbit"), EKeys::RightMouseButton));
	UPlayerInput::AddEngineDefinedActionMapping(FInputActionKeyMapping(TEXT("ReconPan"), EKeys::MiddleMouseButton));
	UPlayerInput::AddEngineDefinedActionMapping(FInputActionKeyMapping(TEXT("ReconShift"), EKeys::LeftShift));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconMouseX"), EKeys::MouseX, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconMouseY"), EKeys::MouseY, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconZoom"), EKeys::MouseWheelAxis, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconTouchPanX"), EKeys::Gamepad_LeftX, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconTouchPanY"), EKeys::Gamepad_LeftY, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconTouchOrbitX"), EKeys::Gamepad_RightX, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconTouchOrbitY"), EKeys::Gamepad_RightY, 1.0f));
	UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("ReconZoom"), EKeys::Gesture_Pinch, 1.0f));
}

void ALanReconPawn::BeginPlay()
{
	Super::BeginPlay();

	// Mobile renderer (phones, or the desktop ES31 preview): no SkyAtmosphere, so give the sky light a plain gradient dome to capture.
	if (GetWorld() && GetWorld()->GetFeatureLevel() == ERHIFeatureLevel::ES3_1)
	{
		for (TActorIterator<ASkyAtmosphere> It(GetWorld()); It; ++It)
		{
			It->Destroy();
		}

		UStaticMesh* DomeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* DomeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_SkyGradient.M_SkyGradient"));
		if (DomeMesh && DomeMaterial)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AStaticMeshActor* Dome = GetWorld()->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
			{
				UStaticMeshComponent* DomeComponent = Dome->GetStaticMeshComponent();
				DomeComponent->SetMobility(EComponentMobility::Movable);
				DomeComponent->SetStaticMesh(DomeMesh);
				DomeComponent->SetMaterial(0, DomeMaterial);
				DomeComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				DomeComponent->SetCastShadow(false);
				Dome->SetActorScale3D(FVector(400.0f));
			}
		}

		// Real-time capture needs a SkyAtmosphere (it prints a red error every frame otherwise): capture the dome once instead.
		for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
		{
			if (USkyLightComponent* SkyLight = It->GetLightComponent())
			{
				SkyLight->SetRealTimeCapture(false);
				SkyLight->RecaptureSky();
			}
		}
	}

	TargetFocusPoint = FocusPoint;
	CurrentFocusPoint = FocusPoint;
	TargetDistance = FMath::Clamp(Distance, 600.0f, 4000.0f);
	CurrentDistance = TargetDistance;
	FocusVelocity = FVector::ZeroVector;
	DistanceVelocity = 0.0f;
	YawVelocity = 0.0f;
	PitchVelocity = 0.0f;
	LeftStickInput = FVector2D::ZeroVector;
	RightStickInput = FVector2D::ZeroVector;
	SetActorLocation(CurrentFocusPoint);
	Camera->SetRelativeLocation(FRotator(-CurrentPitch, CurrentYaw, 0.0f).Vector() * -CurrentDistance);
	Camera->SetRelativeRotation(FRotator(-CurrentPitch, CurrentYaw, 0.0f));
	SetActorTickEnabled(false);
}

void ALanReconPawn::SetActive(const bool bInActive)
{
	bActive = bInActive;
	if (!bActive)
	{
		bRmbDown = false;
		bMmbDown = false;
		bShiftDown = false;
		LeftStickInput = FVector2D::ZeroVector;
		RightStickInput = FVector2D::ZeroVector;
	}

	UpdateTickEnabled();
}

void ALanReconPawn::BeginBroadcastFocus(const FVector& Point, const float InDistance, const float InYawOffsetDeg)
{
	const bool bReduceMotion = LanMotion::ReduceMotion();
	if (!bBroadcastFocused)
	{
		BroadcastHomeFocusPoint = CurrentFocusPoint;
		BroadcastHomeDistance = CurrentDistance;
		BroadcastHomeYaw = CurrentYaw;
		BroadcastHomePitch = CurrentPitch;
	}

	BroadcastTransitionStartFocus = CurrentFocusPoint;
	BroadcastTransitionStartDistance = CurrentDistance;
	BroadcastTransitionStartYaw = CurrentYaw;
	BroadcastTransitionStartPitch = CurrentPitch;
	BroadcastTransitionElapsed = 0.0f;
	bBroadcastTransition = !bReduceMotion;
	bBroadcastFocused = true;
	bBroadcastReturning = false;
	BroadcastBaseYaw = BroadcastHomeYaw + InYawOffsetDeg;
	BroadcastDriftElapsed = 0.0f;
	BroadcastSwayElapsed = 0.0f;
	TargetFocusPoint = Point;
	TargetDistance = FMath::Clamp(InDistance > 0.0f ? InDistance : BroadcastFocusDistance, 600.0f, 4000.0f);
	TargetYaw = BroadcastBaseYaw;
	TargetPitch = FMath::Clamp(BroadcastFocusPitch, 20.0f, 80.0f);
	if (bReduceMotion)
	{
		CurrentFocusPoint = TargetFocusPoint;
		CurrentDistance = TargetDistance;
		CurrentYaw = TargetYaw;
		CurrentPitch = TargetPitch;
		FocusVelocity = FVector::ZeroVector;
		DistanceVelocity = 0.0f;
		YawVelocity = 0.0f;
		PitchVelocity = 0.0f;
	}
	bRmbDown = false;
	bMmbDown = false;
	bShiftDown = false;
	LeftStickInput = FVector2D::ZeroVector;
	RightStickInput = FVector2D::ZeroVector;
	SetActorTickEnabled(true);
}

void ALanReconPawn::EndBroadcastFocus(const bool bWide)
{
	if (!bBroadcastFocused)
	{
		return;
	}

	bBroadcastFocused = false;
	bBroadcastReturning = true;
	bBroadcastTransition = false;
	TargetFocusPoint = BroadcastHomeFocusPoint;
	TargetDistance = bWide ? BroadcastHomeDistance : CurrentDistance;
	TargetYaw = BroadcastHomeYaw;
	TargetPitch = BroadcastHomePitch;
	if (LanMotion::ReduceMotion())
	{
		CurrentFocusPoint = TargetFocusPoint;
		CurrentDistance = TargetDistance;
		CurrentYaw = TargetYaw;
		CurrentPitch = TargetPitch;
		FocusVelocity = FVector::ZeroVector;
		DistanceVelocity = 0.0f;
		YawVelocity = 0.0f;
		PitchVelocity = 0.0f;
	}
	BroadcastHomeFocusPoint = FVector::ZeroVector;
	BroadcastHomeDistance = 0.0f;
	BroadcastHomeYaw = 0.0f;
	BroadcastHomePitch = 0.0f;
	UpdateTickEnabled();
}

bool ALanReconPawn::IsBroadcastFocused() const
{
	return bBroadcastFocused;
}

void ALanReconPawn::BeginFreeShot(const FVector& Location, const FRotator& Rotation, const float FovDegrees, const float BlendSeconds)
{
	if (!Camera)
	{
		return;
	}

	if (!bFreeShot)
	{
		FreeShotHomeFocusPoint = CurrentFocusPoint;
		FreeShotHomeDistance = CurrentDistance;
		FreeShotHomeYaw = CurrentYaw;
		FreeShotHomePitch = CurrentPitch;
		FreeShotHomeFov = Camera->FieldOfView;
	}

	bFreeShot = true;
	bBroadcastFocused = false;
	bBroadcastReturning = false;
	bBroadcastTransition = false;
	FreeShotStartLocation = Camera->GetComponentLocation();
	FreeShotStartRotation = Camera->GetComponentRotation();
	FreeShotStartFov = Camera->FieldOfView;
	FreeShotTargetLocation = Location;
	FreeShotTargetRotation = Rotation;
	FreeShotTargetFov = FMath::Clamp(FovDegrees, 20.0f, 120.0f);
	FreeShotBlendSeconds = FMath::Max(BlendSeconds, 0.0f);
	FreeShotBlendElapsed = 0.0f;
	bFreeShotTransition = FreeShotBlendSeconds > 0.0f && !LanMotion::ReduceMotion();
	if (!bFreeShotTransition)
	{
		FreeShotStartLocation = FreeShotTargetLocation;
		FreeShotStartRotation = FreeShotTargetRotation;
		FreeShotStartFov = FreeShotTargetFov;
	}
	SetActorTickEnabled(true);
}

void ALanReconPawn::EndFreeShot()
{
	if (!bFreeShot)
	{
		return;
	}

	bFreeShot = false;
	bFreeShotTransition = false;
	bBroadcastFocused = false;
	bBroadcastReturning = false;
	CurrentFocusPoint = FreeShotHomeFocusPoint;
	TargetFocusPoint = FreeShotHomeFocusPoint;
	CurrentDistance = FreeShotHomeDistance;
	TargetDistance = FreeShotHomeDistance;
	CurrentYaw = FreeShotHomeYaw;
	TargetYaw = FreeShotHomeYaw;
	CurrentPitch = FreeShotHomePitch;
	TargetPitch = FreeShotHomePitch;
	FocusVelocity = FVector::ZeroVector;
	DistanceVelocity = 0.0f;
	YawVelocity = 0.0f;
	PitchVelocity = 0.0f;
	SetActorLocation(CurrentFocusPoint);
	SetActorRotation(FRotator::ZeroRotator);
	const FRotator CameraRotation(-CurrentPitch, CurrentYaw, 0.0f);
	Camera->SetRelativeLocation(CameraRotation.Vector() * -CurrentDistance);
	Camera->SetRelativeRotation(CameraRotation);
	Camera->SetFieldOfView(FreeShotHomeFov);
	UpdateTickEnabled();
}

void ALanReconPawn::SetFreeShotFov(const float FovDegrees)
{
	if (bFreeShot)
	{
		FreeShotTargetFov = FMath::Clamp(FovDegrees, 20.0f, 120.0f);
	}
}

void ALanReconPawn::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bFreeShot)
	{
		FVector ShotLocation = FreeShotTargetLocation;
		FRotator ShotRotation = FreeShotTargetRotation;
		float ShotFov = FreeShotTargetFov;
		if (bFreeShotTransition)
		{
			FreeShotBlendElapsed += DeltaSeconds;
			const float Alpha = LanWorldMotion::EaseInOutCubic(FreeShotBlendElapsed / FMath::Max(FreeShotBlendSeconds, KINDA_SMALL_NUMBER));
			ShotLocation = FMath::Lerp(FreeShotStartLocation, FreeShotTargetLocation, Alpha);
			ShotRotation = FMath::Lerp(FreeShotStartRotation, FreeShotTargetRotation, Alpha);
			ShotFov = FMath::Lerp(FreeShotStartFov, FreeShotTargetFov, Alpha);
			if (Alpha >= 1.0f)
			{
				bFreeShotTransition = false;
			}
		}
		SetActorLocation(ShotLocation);
		SetActorRotation(FRotator::ZeroRotator);
		Camera->SetRelativeLocation(FVector::ZeroVector);
		Camera->SetRelativeRotation(ShotRotation);
		Camera->SetFieldOfView(ShotFov);
		return;
	}
	if (!bActive && !bBroadcastFocused && !bBroadcastReturning)
	{
		return;
	}

	const bool bReduceMotion = LanMotion::ReduceMotion();
	if (bBroadcastFocused)
	{
		if (!bReduceMotion)
		{
			BroadcastDriftElapsed += DeltaSeconds;
			BroadcastSwayElapsed += DeltaSeconds;
			if (!bBroadcastTransition)
			{
				TargetYaw = BroadcastBaseYaw + BroadcastDriftDegreesPerSecond * BroadcastDriftElapsed;
			}
		}
		else
		{
			TargetYaw = BroadcastBaseYaw;
		}
	}

	if (bActive && !bBroadcastFocused)
	{
		const FVector2D PanDelta = LanReconCameraInput::StickToPanDelta(LeftStickInput, PanSensitivity, DeltaSeconds);
		if (!PanDelta.IsNearlyZero())
		{
			const FVector Right = FRotationMatrix(FRotator(0.0f, TargetYaw, 0.0f)).GetUnitAxis(EAxis::Y);
			TargetFocusPoint -= Right * PanDelta.X;
			TargetFocusPoint.Z += PanDelta.Y;
			ClampFocus();
		}

		const FVector2D OrbitDelta = LanReconCameraInput::StickToOrbitDelta(RightStickInput, OrbitSensitivity, DeltaSeconds);
		if (!OrbitDelta.IsNearlyZero())
		{
			TargetYaw += OrbitDelta.X;
			if (LeftStickInput.IsNearlyZero())
			{
				TargetPitch = FMath::Clamp(TargetPitch + OrbitDelta.Y, 20.0f, 80.0f);
			}
		}
		if (!LeftStickInput.IsNearlyZero() && !RightStickInput.IsNearlyZero() && !FMath::IsNearlyZero(RightStickInput.Y))
		{
			// The virtual joystick has no buttons: with both sticks held, right-stick vertical is the touch zoom fallback.
			TargetDistance = FMath::Clamp(TargetDistance - RightStickInput.Y * ZoomStep * DeltaSeconds * LanReconCameraInput::StickReferenceHz, 600.0f, 4000.0f);
		}
	}

	if (bReduceMotion)
	{
		CurrentFocusPoint = TargetFocusPoint;
		CurrentDistance = TargetDistance;
		CurrentYaw = TargetYaw;
		CurrentPitch = TargetPitch;
		FocusVelocity = FVector::ZeroVector;
		DistanceVelocity = 0.0f;
		YawVelocity = 0.0f;
		PitchVelocity = 0.0f;
		bBroadcastTransition = false;
	}
	else if (bBroadcastTransition)
	{
		BroadcastTransitionElapsed += DeltaSeconds;
		const float Alpha = LanWorldMotion::EaseInOutCubic(BroadcastTransitionElapsed / FMath::Max(BroadcastFocusTransitionSeconds, KINDA_SMALL_NUMBER));
		CurrentFocusPoint = FMath::Lerp(BroadcastTransitionStartFocus, TargetFocusPoint, Alpha);
		CurrentDistance = FMath::Lerp(BroadcastTransitionStartDistance, TargetDistance, Alpha);
		CurrentYaw = FMath::Lerp(BroadcastTransitionStartYaw, TargetYaw, Alpha);
		CurrentPitch = FMath::Lerp(BroadcastTransitionStartPitch, TargetPitch, Alpha);
		if (Alpha >= 1.0f)
		{
			bBroadcastTransition = false;
			FocusVelocity = FVector::ZeroVector;
			DistanceVelocity = 0.0f;
			YawVelocity = 0.0f;
			PitchVelocity = 0.0f;
		}
	}
	else
	{
		const float SpringFrequency = bBroadcastFocused || bBroadcastReturning ? BroadcastFocusInterpSpeed : 10.0f;
		CurrentFocusPoint = LanWorldMotion::CriticallyDampedStep(CurrentFocusPoint, TargetFocusPoint, FocusVelocity, DeltaSeconds, SpringFrequency);
		CurrentDistance = LanWorldMotion::CriticallyDampedStep(CurrentDistance, TargetDistance, DistanceVelocity, DeltaSeconds, SpringFrequency);
		CurrentYaw = LanWorldMotion::CriticallyDampedStep(CurrentYaw, TargetYaw, YawVelocity, DeltaSeconds, SpringFrequency);
		CurrentPitch = LanWorldMotion::CriticallyDampedStep(CurrentPitch, TargetPitch, PitchVelocity, DeltaSeconds, SpringFrequency);
	}

	FRotator CameraRotation(-CurrentPitch, CurrentYaw, 0.0f); // UE pitch > 0 looks UP; the orbit camera must look down
	if (bBroadcastFocused && !bReduceMotion)
	{
		const float SwayWave = BroadcastSwayElapsed * UE_TWO_PI * BroadcastSwayHz;
		CameraRotation.Pitch += FMath::Sin(SwayWave) * BroadcastSwayDegrees;
		CameraRotation.Yaw += FMath::Cos(SwayWave * 0.87f) * BroadcastSwayDegrees;
	}
	SetActorLocation(CurrentFocusPoint);
	Camera->SetRelativeLocation(CameraRotation.Vector() * -CurrentDistance);
	Camera->SetRelativeRotation(CameraRotation);
	if (bBroadcastReturning && !IsSmoothingActive())
	{
		bBroadcastReturning = false;
	}
	UpdateTickEnabled();
}

void ALanReconPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAction(TEXT("ReconOrbit"), IE_Pressed, this, &ALanReconPawn::BeginOrbit);
	PlayerInputComponent->BindAction(TEXT("ReconOrbit"), IE_Released, this, &ALanReconPawn::EndOrbit);
	PlayerInputComponent->BindAction(TEXT("ReconPan"), IE_Pressed, this, &ALanReconPawn::BeginPan);
	PlayerInputComponent->BindAction(TEXT("ReconPan"), IE_Released, this, &ALanReconPawn::EndPan);
	PlayerInputComponent->BindAction(TEXT("ReconShift"), IE_Pressed, this, &ALanReconPawn::BeginShift);
	PlayerInputComponent->BindAction(TEXT("ReconShift"), IE_Released, this, &ALanReconPawn::EndShift);
	PlayerInputComponent->BindAxis(TEXT("ReconMouseX"), this, &ALanReconPawn::OrbitX);
	PlayerInputComponent->BindAxis(TEXT("ReconMouseY"), this, &ALanReconPawn::OrbitY);
	PlayerInputComponent->BindAxis(TEXT("ReconTouchPanX"), this, &ALanReconPawn::TouchPanX);
	PlayerInputComponent->BindAxis(TEXT("ReconTouchPanY"), this, &ALanReconPawn::TouchPanY);
	PlayerInputComponent->BindAxis(TEXT("ReconTouchOrbitX"), this, &ALanReconPawn::TouchOrbitX);
	PlayerInputComponent->BindAxis(TEXT("ReconTouchOrbitY"), this, &ALanReconPawn::TouchOrbitY);
	PlayerInputComponent->BindAxis(TEXT("ReconZoom"), this, &ALanReconPawn::Zoom);
}

void ALanReconPawn::BeginOrbit()
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	bRmbDown = true;
	SetActorTickEnabled(true);
}

void ALanReconPawn::EndOrbit()
{
	bRmbDown = false;
	UpdateTickEnabled();
}

void ALanReconPawn::BeginPan()
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	bMmbDown = true;
	SetActorTickEnabled(true);
}

void ALanReconPawn::EndPan()
{
	bMmbDown = false;
	UpdateTickEnabled();
}

void ALanReconPawn::BeginShift()
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	bShiftDown = true;
	SetActorTickEnabled(true);
}

void ALanReconPawn::EndShift()
{
	bShiftDown = false;
	UpdateTickEnabled();
}

void ALanReconPawn::OrbitX(const float Value)
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	if (bRmbDown && !bShiftDown && !bMmbDown)
	{
		TargetYaw += Value * OrbitSensitivity;
		SetActorTickEnabled(true);
	}
	else if (bMmbDown || (bRmbDown && bShiftDown))
	{
		const FVector Right = FRotationMatrix(FRotator(0.0f, TargetYaw, 0.0f)).GetUnitAxis(EAxis::Y);
		TargetFocusPoint -= Right * Value * PanSensitivity;
		ClampFocus();
		SetActorTickEnabled(true);
	}
}

void ALanReconPawn::OrbitY(const float Value)
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	if (bRmbDown && !bShiftDown && !bMmbDown)
	{
		TargetPitch = FMath::Clamp(TargetPitch - Value * OrbitSensitivity, 20.0f, 80.0f);
		SetActorTickEnabled(true);
	}
	else if (bMmbDown || (bRmbDown && bShiftDown))
	{
		TargetFocusPoint.Z += Value * PanSensitivity;
		ClampFocus();
		SetActorTickEnabled(true);
	}
}

void ALanReconPawn::TouchPanX(const float Value)
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	LeftStickInput.X = LanReconCameraInput::ApplyDeadZone(Value);
	UpdateTickEnabled();
}

void ALanReconPawn::TouchPanY(const float Value)
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	LeftStickInput.Y = LanReconCameraInput::ApplyDeadZone(Value);
	UpdateTickEnabled();
}

void ALanReconPawn::TouchOrbitX(const float Value)
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	RightStickInput.X = LanReconCameraInput::ApplyDeadZone(Value);
	UpdateTickEnabled();
}

void ALanReconPawn::TouchOrbitY(const float Value)
{
	if (!bActive || bBroadcastFocused)
	{
		return;
	}

	RightStickInput.Y = LanReconCameraInput::ApplyDeadZone(Value);
	UpdateTickEnabled();
}

void ALanReconPawn::Zoom(const float Value)
{
	if (bActive && !bBroadcastFocused && !FMath::IsNearlyZero(Value))
	{
		TargetDistance = FMath::Clamp(TargetDistance - Value * ZoomStep, 600.0f, 4000.0f);
		SetActorTickEnabled(true);
	}
}

void ALanReconPawn::ClampFocus()
{
	const FVector Offset = TargetFocusPoint - FocusPoint;
	if (Offset.SizeSquared() > FMath::Square(PanRadius))
	{
		TargetFocusPoint = FocusPoint + Offset.GetSafeNormal() * PanRadius;
	}
}

bool ALanReconPawn::IsSmoothingActive() const
{
	return !CurrentFocusPoint.Equals(TargetFocusPoint, 0.1f)
		|| !FMath::IsNearlyEqual(CurrentDistance, TargetDistance, 0.1f)
		|| !FMath::IsNearlyEqual(CurrentYaw, TargetYaw, 0.01f)
		|| !FMath::IsNearlyEqual(CurrentPitch, TargetPitch, 0.01f);
}

void ALanReconPawn::UpdateTickEnabled()
{
	SetActorTickEnabled(bFreeShot || bBroadcastFocused || bBroadcastReturning || (bActive && (bRmbDown || bMmbDown || bShiftDown || !LeftStickInput.IsNearlyZero() || !RightStickInput.IsNearlyZero() || IsSmoothingActive())));
}

void ALanReconPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
}

void ALanReconPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent)
	{
		InputComponent->BindTouch(IE_Pressed, this, &ALanReconPlayerController::HandleTouchPressed);
		InputComponent->BindTouch(IE_Released, this, &ALanReconPlayerController::HandleTouchReleased);
	}
}

void ALanReconPlayerController::HandleTouchPressed(const ETouchIndex::Type FingerIndex, const FVector Location)
{
	if (FingerIndex == ETouchIndex::Touch1)
	{
		TouchStart = FVector2D(Location.X, Location.Y);
		TouchStartSeconds = FPlatformTime::Seconds();
		bTouchTracking = true;
	}
}

// Phone taps: the actor click events are unreliable behind the virtual sticks and the targets are tiny, so a short tap
// picks the nearest un-filmed hotspot on screen instead.
void ALanReconPlayerController::HandleTouchReleased(const ETouchIndex::Type FingerIndex, const FVector Location)
{
	if (FingerIndex != ETouchIndex::Touch1 || !bTouchTracking)
	{
		return;
	}
	bTouchTracking = false;

	const FVector2D End(Location.X, Location.Y);
	int32 ViewportX = 0;
	int32 ViewportY = 0;
	GetViewportSize(ViewportX, ViewportY);
	const float Reach = FMath::Max(70.0f, ViewportY * 0.09f);
	if (FVector2D::Distance(TouchStart, End) > Reach * 0.5f || FPlatformTime::Seconds() - TouchStartSeconds > 0.8)
	{
		return; // a drag or a long press
	}

	ALanHotspot* Best = nullptr;
	float BestDistance = Reach;
	for (TActorIterator<ALanHotspot> It(GetWorld()); It; ++It)
	{
		ALanHotspot* Hotspot = *It;
		FVector2D Screen;
		if (!IsValid(Hotspot) || Hotspot->IsHidden() || Hotspot->bFilmed
			|| !ProjectWorldLocationToScreen(Hotspot->GetActorLocation(), Screen, false))
		{
			continue;
		}
		const float Distance = FVector2D::Distance(Screen, End);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Hotspot;
		}
	}
	if (Best)
	{
		Best->Activate();
	}
}
