#include "World/LanStudio.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SoftObjectPath.h"
#include "UI/LanUiMotion.h"
#include "World/LanReconPawn.h"

namespace
{
	const FLinearColor StudioInk = FLinearColor::FromSRGBColor(FColor(0x1B, 0x1F, 0x3B));
	const FLinearColor KeyLight = FLinearColor::FromSRGBColor(FColor(0xFF, 0xE3, 0xB0));
	const FLinearColor Coral = FLinearColor::FromSRGBColor(FColor(0xFF, 0x5A, 0x3C));
	const FLinearColor StudioCream = FLinearColor::FromSRGBColor(FColor(0xFF, 0xF6, 0xE5));
	const FLinearColor StudioGround = FLinearColor::FromSRGBColor(FColor(0xA8, 0xD5, 0xBA));
	const FLinearColor StudioPink = FLinearColor::FromSRGBColor(FColor(0xFF, 0x8F, 0xB8));
	const FLinearColor StudioGlow = FLinearColor::FromSRGBColor(FColor(0xFF, 0xF2, 0x7A));

	UStaticMesh* LoadBasicMesh(const TCHAR* Path)
	{
		return LoadObject<UStaticMesh>(nullptr, Path);
	}
}

namespace LanStudioMotion
{
	FLanStudioGesture GestureAt(const float TimeSeconds, const bool bTalking, const bool bReduceMotion)
	{
		FLanStudioGesture Gesture;
		if (bReduceMotion)
		{
			return Gesture;
		}

		const float Time = FMath::Max(TimeSeconds, 0.0f);
		if (!bTalking)
		{
			Gesture.SwayDegrees = FMath::Sin(Time * UE_TWO_PI * 0.8f) * 1.2f;
			return Gesture;
		}

		Gesture.NodDegrees = FMath::Sin(Time * UE_TWO_PI * 1.6f) * 5.0f;
		Gesture.LeanUU = -18.0f - 12.0f * (0.5f + 0.5f * FMath::Sin(Time * UE_TWO_PI * 0.7f));
		Gesture.SwayDegrees = FMath::Sin(Time * UE_TWO_PI * 0.9f) * 2.5f;
		const float Emphasis = FMath::Pow(FMath::Max(0.0f, FMath::Sin(Time * UE_TWO_PI / 2.4f)), 8.0f);
		Gesture.LeanUU -= Emphasis * 42.0f;
		Gesture.BounceUU = Emphasis * 24.0f;
		return Gesture;
	}
}

ALanStudio::ALanStudio()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void ALanStudio::BeginPlay()
{
	Super::BeginPlay();
	if (GetActorLocation().IsNearlyZero())
	{
		SetActorLocation(DefaultWorldLocation);
	}
	BuildSet();
	SetSetVisible(false);
	for (int32 Index = 0; Index < CharacterCount; ++Index)
	{
		SetCharacterVisible(Index, false);
	}
	SetActorTickEnabled(false);
}

UMaterialInterface* ALanStudio::MakeMaterial(const FLinearColor& Color, const bool bEmissive)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,
		bEmissive ? TEXT("/Game/_Game/VFX/M_HotspotGlow.M_HotspotGlow") : TEXT("/Game/_Game/Core/Materials/M_Toy.M_Toy"));
	if (!Base)
	{
		Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (!Base)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
	if (bEmissive)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Glow"), 2.5f);
	}
	else
	{
		Material->SetVectorParameterValue(TEXT("Tint"), Color);
	}
	return Material;
}

UStaticMeshComponent* ALanStudio::AddBox(const FName& Name, const FVector& Location, const FVector& Size,
	const FLinearColor& Color, const FRotator& Rotation, const bool bEmissive)
{
	UStaticMesh* Cube = LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Cube)
	{
		return nullptr;
	}

	UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(this, Name);
	AddInstanceComponent(Box);
	Box->SetupAttachment(SceneRoot);
	Box->SetStaticMesh(Cube);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(false);
	Box->SetCastShadow(false);
	Box->SetMobility(EComponentMobility::Movable);
	Box->SetRelativeLocation(Location);
	Box->SetRelativeRotation(Rotation);
	Box->SetRelativeScale3D(Size / 100.0f);
	if (UMaterialInterface* Material = MakeMaterial(Color, bEmissive))
	{
		Box->SetMaterial(0, Material);
	}
	Box->RegisterComponent();
	SetComponents.Add(Box);
	return Box;
}

void ALanStudio::AddLight(const FName& Name, const FVector& Location, const FLinearColor& Color, const float Intensity)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, Name);
	AddInstanceComponent(Light);
	Light->SetupAttachment(SceneRoot);
	Light->SetRelativeLocation(Location);
	Light->SetLightColor(Color);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(2200.0f);
	Light->SetCastShadows(false);
	Light->SetMobility(EComponentMobility::Movable);
	Light->RegisterComponent();
	SetLights.Add(Light);
}

void ALanStudio::AddCharacter(const int32 Index, const FName& MeshKey, const FVector& Location, const FRotator& Rotation,
	const FLinearColor& Tint)
{
	if (!CharacterRoots.IsValidIndex(Index))
	{
		return;
	}

	USceneComponent* CharacterRoot = NewObject<USceneComponent>(this, FName(*FString::Printf(TEXT("Character_%d"), Index)));
	AddInstanceComponent(CharacterRoot);
	CharacterRoot->SetupAttachment(SceneRoot);
	CharacterRoot->SetMobility(EComponentMobility::Movable);
	CharacterRoot->RegisterComponent();

	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("CharacterBody_%d"), Index)));
	AddInstanceComponent(Body);
	Body->SetupAttachment(CharacterRoot);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
	Body->SetCastShadow(false);
	Body->SetMobility(EComponentMobility::Movable);

	const FString Path = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/StaticMeshes/%s.%s"),
		*MeshKey.ToString(), *MeshKey.ToString(), *MeshKey.ToString());
	TSoftObjectPtr<UStaticMesh> SoftMesh{FSoftObjectPath(Path)};
	UStaticMesh* Mesh = SoftMesh.LoadSynchronous();
	const bool bLoaded = Mesh != nullptr;
	if (!Mesh)
	{
		// BasicShapes has a capsule on some engine versions; the cylinder fallback keeps the stand-in portable.
		Mesh = LoadBasicMesh(TEXT("/Engine/BasicShapes/Capsule.Capsule"));
		if (!Mesh)
		{
			Mesh = LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		}
	}
	Body->SetStaticMesh(Mesh);
	if (UMaterialInterface* Material = MakeMaterial(Tint, false))
	{
		const int32 MaterialCount = FMath::Max(Body->GetNumMaterials(), 1);
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
		{
			Body->SetMaterial(MaterialIndex, Material);
		}
	}
	Body->RegisterComponent();

	UStaticMeshComponent* Head = nullptr;
	CharacterRoot->SetWorldLocation(Location);
	CharacterRoot->SetWorldRotation(Rotation);
	if (bLoaded)
	{
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		const float Height = FMath::Max(Bounds.BoxExtent.Z * 2.0f, 1.0f);
		const float VisualScale = FMath::Clamp(260.0f / Height, 0.35f, 2.0f);
		Body->SetRelativeScale3D(FVector(VisualScale));
		CharacterRoot->SetWorldLocation(Location + FVector(0.0f, 0.0f, -(Bounds.Origin.Z - Bounds.BoxExtent.Z) * VisualScale));
	}
	else
	{
		Body->SetRelativeLocation(FVector(0.0f, 0.0f, 86.0f));
		Body->SetRelativeScale3D(FVector(0.72f, 0.72f, 1.35f));
		Head = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("CharacterHead_%d"), Index)));
		AddInstanceComponent(Head);
		Head->SetupAttachment(CharacterRoot);
		Head->SetStaticMesh(LoadBasicMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Head->SetRelativeLocation(FVector(0.0f, 0.0f, 178.0f));
		Head->SetRelativeScale3D(FVector(0.48f));
		Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Head->SetCanEverAffectNavigation(false);
		Head->SetCastShadow(false);
		Head->SetMobility(EComponentMobility::Movable);
		if (UMaterialInterface* Material = MakeMaterial(Tint, false))
		{
			Head->SetMaterial(0, Material);
		}
		Head->RegisterComponent();
	}

	CharacterRoots[Index] = CharacterRoot;
	CharacterBodies[Index] = Body;
	CharacterHeads[Index] = Head;
	CharacterBaseLocations[Index] = CharacterRoot->GetComponentLocation();
	CharacterBaseRotations[Index] = Rotation;
	CharacterGroundOffsets[Index] = CharacterBaseLocations[Index].Z - Location.Z;
}

void ALanStudio::BuildSet()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;
	CharacterRoots.SetNum(CharacterCount);
	CharacterBodies.SetNum(CharacterCount);
	CharacterHeads.SetNum(CharacterCount);
	CharacterBaseLocations.SetNum(CharacterCount);
	CharacterBaseRotations.SetNum(CharacterCount);
	CharacterGroundOffsets.SetNumZeroed(CharacterCount);
	CharacterPhases.SetNum(CharacterCount);
	CharacterTalking.Init(false, CharacterCount);
	for (int32 Index = 0; Index < CharacterCount; ++Index)
	{
		CharacterPhases[Index] = static_cast<float>(Index) * 0.71f;
	}

	// The set is a compact palette-built TV stage, safely beyond the 45k city far-cull.
	AddBox(TEXT("StudioFloor"), FVector(0.0f, 0.0f, 0.0f), FVector(3200.0f, 2200.0f, 36.0f), StudioGround);
	AddBox(TEXT("BackdropLeft"), FVector(-1050.0f, 620.0f, 820.0f), FVector(700.0f, 80.0f, 1640.0f), StudioInk, FRotator(0.0f, -8.0f, 0.0f));
	AddBox(TEXT("BackdropCentre"), FVector(0.0f, 680.0f, 820.0f), FVector(1500.0f, 80.0f, 1640.0f), StudioInk);
	AddBox(TEXT("BackdropRight"), FVector(1050.0f, 620.0f, 820.0f), FVector(700.0f, 80.0f, 1640.0f), StudioInk, FRotator(0.0f, 8.0f, 0.0f));
	AddBox(TEXT("LivePanel"), FVector(0.0f, 625.0f, 640.0f), FVector(1100.0f, 35.0f, 200.0f), StudioGlow, FRotator::ZeroRotator, true);
	AddBox(TEXT("AnchorDeskBody"), FVector(-450.0f, -60.0f, 70.0f), FVector(900.0f, 300.0f, 104.0f), StudioCream);
	AddBox(TEXT("AnchorDeskStripe"), FVector(-450.0f, -215.0f, 80.0f), FVector(900.0f, 14.0f, 46.0f), Coral);
	AddBox(TEXT("ExpertDesk"), FVector(600.0f, 40.0f, 60.0f), FVector(400.0f, 240.0f, 84.0f), StudioCream);
	AddBox(TEXT("ExpertChair"), FVector(600.0f, 340.0f, 120.0f), FVector(360.0f, 50.0f, 220.0f), StudioPink);
	StreetMic = AddBox(TEXT("StreetMic"), FVector::ZeroVector, FVector(110.0f, 18.0f, 18.0f), Coral);
	SetComponents.Remove(StreetMic);
	if (StreetMic)
	{
		StreetMic->SetVisibility(false);
	}
	AddLight(TEXT("StudioKey"), FVector(-700.0f, -650.0f, 1200.0f), KeyLight, 1100.0f);
	AddLight(TEXT("StudioFill"), FVector(900.0f, -250.0f, 900.0f), KeyLight, 700.0f);
	AddLight(TEXT("StudioRim"), FVector(0.0f, 600.0f, 1500.0f), StudioGlow, 500.0f);

	AddCharacter(AnchorIndex, TEXT("anchor"), GetActorLocation() + FVector(-450.0f, 120.0f, LanStudioTuning::GroundZ), FRotator(0.0f, -90.0f, 0.0f), StudioCream);
	AddCharacter(ExpertIndex, TEXT("expert"), GetActorLocation() + FVector(600.0f, 180.0f, LanStudioTuning::GroundZ), FRotator(0.0f, -90.0f, 0.0f), StudioPink);
	AddCharacter(ReporterIndex, TEXT("reporter"), GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, Coral);
	AddCharacter(CameramanIndex, TEXT("cameraman"), GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioInk);
	AddCharacter(PasserbyStartIndex, TEXT("person_walk"), GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioGround);
	AddCharacter(PasserbyStartIndex + 1, TEXT("person_phone"), GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioPink);
	AddCharacter(PasserbyStartIndex + 2, TEXT("person_sit"), GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioGlow);
}

void ALanStudio::SetSetVisible(const bool bVisible)
{
	for (USceneComponent* Component : SetComponents)
	{
		if (Component)
		{
			Component->SetVisibility(bVisible, true);
		}
	}
	for (UPointLightComponent* Light : SetLights)
	{
		if (Light)
		{
			Light->SetVisibility(bVisible);
		}
	}
}

void ALanStudio::SetCharacterVisible(const int32 Index, const bool bVisible)
{
	if (CharacterRoots.IsValidIndex(Index) && CharacterRoots[Index])
	{
		CharacterRoots[Index]->SetVisibility(bVisible, true);
	}
}

void ALanStudio::SetCharacterWorldPose(const int32 Index, const FVector& Location, const FRotator& Rotation)
{
	if (!CharacterRoots.IsValidIndex(Index) || !CharacterRoots[Index])
	{
		return;
	}
	const float GroundOffset = CharacterGroundOffsets.IsValidIndex(Index) ? CharacterGroundOffsets[Index] : 0.0f;
	const FVector GroundedLocation = Location + FVector(0.0f, 0.0f, GroundOffset);
	CharacterBaseLocations[Index] = GroundedLocation;
	CharacterBaseRotations[Index] = Rotation;
	CharacterRoots[Index]->SetWorldLocationAndRotation(GroundedLocation, Rotation);
}

ALanReconPawn* ALanStudio::FindReconPawn() const
{
	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	return Controller ? Cast<ALanReconPawn>(Controller->GetPawn()) : nullptr;
}

void ALanStudio::StartShot(const float StartFov, const float EndFov, const float PushSeconds)
{
	ShotElapsed = 0.0f;
	ShotPushDuration = FMath::Max(PushSeconds, 0.0f);
	ShotStartFov = StartFov;
	ShotEndFov = EndFov;
	bShotReduceMotion = LanMotion::ReduceMotion();
	SetActorTickEnabled(true);
}

void ALanStudio::CutToStudio(const bool bExpertOnCamera)
{
	BuildSet();
	SetSetVisible(true);
	for (int32 Index = 0; Index < CharacterCount; ++Index)
	{
		SetCharacterVisible(Index, false);
	}
	if (StreetMic)
	{
		StreetMic->SetVisibility(false);
	}
	const int32 SubjectIndex = bExpertOnCamera ? ExpertIndex : AnchorIndex;
	SetCharacterVisible(SubjectIndex, true);
	bStageVisible = true;

	// Frame head and shoulders from the real mesh bounds (the Tripo models differ in height).
	float HeadTopZ = CharacterBaseLocations[SubjectIndex].Z + 200.0f;
	if (CharacterBodies.IsValidIndex(SubjectIndex) && CharacterBodies[SubjectIndex])
	{
		const FBoxSphereBounds Bounds = CharacterBodies[SubjectIndex]->Bounds;
		HeadTopZ = Bounds.Origin.Z + Bounds.BoxExtent.Z;
		UE_LOG(LogTemp, Log, TEXT("Studio shot: subject=%d base=%s bounds=%s extent=%s"), SubjectIndex,
			*CharacterBaseLocations[SubjectIndex].ToString(), *Bounds.Origin.ToString(), *Bounds.BoxExtent.ToString());
	}
	const FVector Target(CharacterBaseLocations[SubjectIndex].X, CharacterBaseLocations[SubjectIndex].Y, HeadTopZ - 45.0f);
	const FVector CameraLocation = Target + (bExpertOnCamera ? FVector(60.0f, -440.0f, 10.0f) : FVector(120.0f, -520.0f, 10.0f));
	const FRotator CameraRotation = (Target - CameraLocation).Rotation();
	const float StartFov = bExpertOnCamera ? 48.0f : 55.0f;
	const float EndFov = bExpertOnCamera ? 44.0f : 48.0f;
	if (ALanReconPawn* Pawn = FindReconPawn())
	{
		Pawn->BeginFreeShot(CameraLocation, CameraRotation, StartFov, LanMotion::ReduceMotion() ? 0.0f : 0.2f);
	}
	StartShot(StartFov, EndFov, bExpertOnCamera ? 3.0f : 4.0f);
}

void ALanStudio::CutToStreet(const FVector& EventFocus, const int32 PasserbyIndex)
{
	BuildSet();
	SetSetVisible(false);
	for (int32 Index = 0; Index < CharacterCount; ++Index)
	{
		SetCharacterVisible(Index, false);
	}
	if (StreetMic)
	{
		StreetMic->SetVisibility(false);
	}

	ActivePasserbyIndex = FMath::Clamp(PasserbyIndex, 0, 2);
	const float GroundZ = FMath::Max(EventFocus.Z, LanStudioTuning::GroundZ);
	const FVector ReporterLocation(EventFocus.X, 230.0f, GroundZ);
	const FVector PasserbyLocation(EventFocus.X, -230.0f, GroundZ);
	const FVector CameramanLocation(EventFocus.X - 500.0f, 230.0f, GroundZ);
	const FVector Target = PasserbyIndex >= 0 ? (ReporterLocation + PasserbyLocation) * 0.5f + FVector(0.0f, 0.0f, 140.0f)
		: ReporterLocation + FVector(0.0f, 0.0f, 150.0f);
	const FVector CameraLocation = Target + FVector(750.0f, -1050.0f, 370.0f);
	SetCharacterWorldPose(ReporterIndex, ReporterLocation,
		PasserbyIndex >= 0 ? (PasserbyLocation - ReporterLocation).Rotation() : (CameraLocation - ReporterLocation).Rotation());
	SetCharacterWorldPose(CameramanIndex, CameramanLocation, (ReporterLocation - CameramanLocation).Rotation());
	SetCharacterVisible(ReporterIndex, true);
	SetCharacterVisible(CameramanIndex, true);
	if (PasserbyIndex >= 0)
	{
		const int32 Index = PasserbyStartIndex + ActivePasserbyIndex;
		SetCharacterWorldPose(Index, PasserbyLocation, (ReporterLocation - PasserbyLocation).Rotation());
		SetCharacterVisible(Index, true);
		if (StreetMic)
		{
			const FVector TowardPasserby = (PasserbyLocation - ReporterLocation).GetSafeNormal();
			StreetMic->SetWorldLocationAndRotation(ReporterLocation + TowardPasserby * 120.0f + FVector(0.0f, 0.0f, 170.0f), TowardPasserby.Rotation());
			StreetMic->SetVisibility(true);
		}
	}
	bStageVisible = true;
	const FRotator CameraRotation = (Target - CameraLocation).Rotation();
	const float StartFov = PasserbyIndex >= 0 ? 48.0f : 52.0f;
	const float EndFov = PasserbyIndex >= 0 ? 44.0f : 49.0f;
	if (ALanReconPawn* Pawn = FindReconPawn())
	{
		Pawn->BeginFreeShot(CameraLocation, CameraRotation, StartFov, LanMotion::ReduceMotion() ? 0.0f : 0.2f);
	}
	StartShot(StartFov, EndFov, PasserbyIndex >= 0 ? 2.5f : 2.0f);
}

void ALanStudio::CutToCity()
{
	if (ALanReconPawn* Pawn = FindReconPawn())
	{
		Pawn->EndFreeShot();
	}
	SetSpeaker(ELanStageSpeaker::None, false);
	bStageVisible = false;
	SetSetVisible(false);
	if (StreetMic)
	{
		StreetMic->SetVisibility(false);
	}
	for (int32 Index = 0; Index < CharacterCount; ++Index)
	{
		SetCharacterVisible(Index, false);
	}
	SetActorTickEnabled(false);
}

void ALanStudio::SetSpeaker(const ELanStageSpeaker Speaker, const bool bTalking)
{
	CurrentSpeaker = Speaker;
	bSpeakerTalking = bTalking && Speaker != ELanStageSpeaker::None;
	for (int32 Index = 0; Index < CharacterTalking.Num(); ++Index)
	{
		CharacterTalking[Index] = false;
	}
	if (!bSpeakerTalking)
	{
		return;
	}

	int32 Index = INDEX_NONE;
	switch (Speaker)
	{
	case ELanStageSpeaker::Anchor: Index = AnchorIndex; break;
	case ELanStageSpeaker::Expert: Index = ExpertIndex; break;
	case ELanStageSpeaker::Reporter: Index = ReporterIndex; break;
	case ELanStageSpeaker::Passerby: Index = PasserbyStartIndex + ActivePasserbyIndex; break;
	default: break;
	}
	if (CharacterTalking.IsValidIndex(Index))
	{
		CharacterTalking[Index] = true;
	}
	if (bStageVisible)
	{
		SetActorTickEnabled(true);
	}
}

void ALanStudio::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bStageVisible)
	{
		return;
	}

	MotionTime += FMath::Max(DeltaSeconds, 0.0f);
	const bool bReduceMotion = bShotReduceMotion || LanMotion::ReduceMotion();
	int32 SpeakerIndex = INDEX_NONE;
	if (bSpeakerTalking)
	{
		switch (CurrentSpeaker)
		{
		case ELanStageSpeaker::Anchor: SpeakerIndex = AnchorIndex; break;
		case ELanStageSpeaker::Expert: SpeakerIndex = ExpertIndex; break;
		case ELanStageSpeaker::Reporter: SpeakerIndex = ReporterIndex; break;
		case ELanStageSpeaker::Passerby: SpeakerIndex = PasserbyStartIndex + ActivePasserbyIndex; break;
		default: break;
		}
	}

	for (int32 Index = 0; Index < CharacterCount; ++Index)
	{
		if (!CharacterRoots.IsValidIndex(Index) || !CharacterRoots[Index])
		{
			continue;
		}
		const LanStudioMotion::FLanStudioGesture Gesture = LanStudioMotion::GestureAt(MotionTime + CharacterPhases[Index], CharacterTalking[Index], bReduceMotion);
		float LookYaw = 0.0f;
		if (SpeakerIndex != INDEX_NONE && Index != SpeakerIndex)
		{
			LookYaw = FMath::Clamp((CharacterBaseLocations[SpeakerIndex].X - CharacterBaseLocations[Index].X) * 0.01f, -5.0f, 5.0f);
		}
		const FVector Location = CharacterBaseLocations[Index] + FVector(0.0f, Gesture.LeanUU, Gesture.BounceUU);
		const FRotator Rotation = CharacterBaseRotations[Index] + FRotator(Gesture.NodDegrees, LookYaw, Gesture.SwayDegrees);
		CharacterRoots[Index]->SetWorldLocationAndRotation(Location, Rotation);
	}

	if (ShotPushDuration > 0.0f)
	{
		ShotElapsed += FMath::Max(DeltaSeconds, 0.0f);
		const float Alpha = FMath::Clamp(ShotElapsed / ShotPushDuration, 0.0f, 1.0f);
		if (ALanReconPawn* Pawn = FindReconPawn())
		{
			Pawn->SetFreeShotFov(bShotReduceMotion ? ShotStartFov : FMath::Lerp(ShotStartFov, ShotEndFov, Alpha));
		}
		if (Alpha >= 1.0f)
		{
			ShotPushDuration = 0.0f;
		}
	}
}
