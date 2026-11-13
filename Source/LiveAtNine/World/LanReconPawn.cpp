#include "World/LanReconPawn.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "UI/LanUiMotion.h"
#include "World/LanWorldMotion.h"

namespace
{
	bool bReconMappingsRegistered = false;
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
}

void ALanReconPawn::BeginPlay()
{
	Super::BeginPlay();

	TargetFocusPoint = FocusPoint;
	CurrentFocusPoint = FocusPoint;
	TargetDistance = FMath::Clamp(Distance, 600.0f, 4000.0f);
	CurrentDistance = TargetDistance;
	FocusVelocity = FVector::ZeroVector;
	DistanceVelocity = 0.0f;
	YawVelocity = 0.0f;
	PitchVelocity = 0.0f;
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

void ALanReconPawn::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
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
	SetActorTickEnabled(bBroadcastFocused || bBroadcastReturning || (bActive && (bRmbDown || bMmbDown || bShiftDown || IsSmoothingActive())));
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
