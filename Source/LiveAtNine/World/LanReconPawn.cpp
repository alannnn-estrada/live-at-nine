#include "World/LanReconPawn.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"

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
		SetActorTickEnabled(false);
		return;
	}

	UpdateTickEnabled();
}

void ALanReconPawn::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bActive)
	{
		return;
	}

	CurrentFocusPoint = FMath::VInterpTo(CurrentFocusPoint, TargetFocusPoint, DeltaSeconds, 10.0f);
	CurrentDistance = FMath::FInterpTo(CurrentDistance, TargetDistance, DeltaSeconds, 10.0f);
	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaSeconds, 12.0f);
	CurrentPitch = FMath::FInterpTo(CurrentPitch, TargetPitch, DeltaSeconds, 12.0f);

	const FRotator CameraRotation(-CurrentPitch, CurrentYaw, 0.0f); // UE pitch > 0 looks UP; the orbit camera must look down
	SetActorLocation(CurrentFocusPoint);
	Camera->SetRelativeLocation(CameraRotation.Vector() * -CurrentDistance);
	Camera->SetRelativeRotation(CameraRotation);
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
	if (!bActive)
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
	if (!bActive)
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
	if (!bActive)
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
	if (!bActive)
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
	if (!bActive)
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
	if (bActive && !FMath::IsNearlyZero(Value))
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
	SetActorTickEnabled(bActive && (bRmbDown || bMmbDown || bShiftDown || IsSmoothingActive()));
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
