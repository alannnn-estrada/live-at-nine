#include "World/LanStudio.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SoftObjectPath.h"
#include "UI/LanUiMotion.h"
#include "World/LanCitySprawl.h"
#include "World/LanPedestrians.h"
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

	const FName PasserbyMeshKeys[] =
	{
		TEXT("pw_woman_dress"), TEXT("pw_man_suit"), TEXT("pw_kid"), TEXT("pw_elder"),
		TEXT("pw_jogger"), TEXT("pw_woman_bags"), TEXT("pw_teen"), TEXT("pw_courier")
	};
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

UMaterialInterface* ALanStudio::MakeCharacterMaterial(const FName& MeshKey, const FLinearColor& Tint)
{
	const FString MeshName = MeshKey.ToString();
	const FString TexturePath = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/Textures/T_%s.T_%s"),
		*MeshName, *MeshName, *MeshName);
	TSoftObjectPtr<UMaterialInterface> SoftMaster{FSoftObjectPath(TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"))};
	TSoftObjectPtr<UTexture2D> SoftTexture{FSoftObjectPath(TexturePath)};
	UMaterialInterface* Master = SoftMaster.LoadSynchronous();
	UTexture2D* Texture = SoftTexture.LoadSynchronous();
	if (Master && Texture)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Master, this);
		Material->SetTextureParameterValue(TEXT("Tex"), Texture);
		return Material;
	}
	return MakeMaterial(Tint, false);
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
	Body->RegisterComponent();

	UStaticMeshComponent* Head = nullptr;
	CharacterRoot->SetWorldLocation(Location);
	CharacterRoot->SetWorldRotation(Rotation);

	CharacterRoots[Index] = CharacterRoot;
	CharacterBodies[Index] = Body;
	CharacterHeads[Index] = Head;
	ApplyCharacterModel(Index, MeshKey, Tint);
	CharacterBaseRotations[Index] = Rotation;
}

void ALanStudio::ApplyCharacterModel(const int32 Index, const FName& MeshKey, const FLinearColor& Tint)
{
	if (!CharacterBodies.IsValidIndex(Index) || !CharacterBodies[Index])
	{
		return;
	}

	const FString MeshPath = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/StaticMeshes/%s.%s"),
		*MeshKey.ToString(), *MeshKey.ToString(), *MeshKey.ToString());
	TSoftObjectPtr<UStaticMesh> SoftMesh{FSoftObjectPath(MeshPath)};
	UStaticMesh* Mesh = SoftMesh.LoadSynchronous();
	FName ResolvedKey = MeshKey;
	if (!Mesh && MeshKey != FName(TEXT("person_walk")))
	{
		ResolvedKey = FName(TEXT("person_walk"));
		TSoftObjectPtr<UStaticMesh> FallbackMesh{FSoftObjectPath(TEXT("/Game/_Game/ThirdParty/Tripo/person_walk/StaticMeshes/person_walk.person_walk"))};
		Mesh = FallbackMesh.LoadSynchronous();
	}
	const bool bLoaded = Mesh != nullptr;
	if (!Mesh)
	{
		// BasicShapes keeps the stand-in portable when both the requested and walk meshes are absent.
		Mesh = LoadBasicMesh(TEXT("/Engine/BasicShapes/Capsule.Capsule"));
		if (!Mesh)
		{
			Mesh = LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		}
	}

	UStaticMeshComponent* Body = CharacterBodies[Index];
	Body->SetStaticMesh(Mesh);
	if (UMaterialInterface* Material = bLoaded ? MakeCharacterMaterial(ResolvedKey, Tint) : MakeMaterial(Tint, false))
	{
		const int32 MaterialCount = FMath::Max(Body->GetNumMaterials(), 1);
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
		{
			Body->SetMaterial(MaterialIndex, Material);
		}
	}

	if (bLoaded)
	{
		Body->SetRelativeLocation(FVector::ZeroVector);
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		const float Height = FMath::Max(Bounds.BoxExtent.Z * 2.0f, 1.0f);
		const float VisualScale = FMath::Clamp(260.0f / Height, 0.35f, 2.0f);
		Body->SetRelativeScale3D(FVector(VisualScale));
		if (CharacterHeads.IsValidIndex(Index) && CharacterHeads[Index])
		{
			CharacterHeads[Index]->SetVisibility(false);
		}
		const float PreviousGroundOffset = CharacterGroundOffsets[Index];
		CharacterGroundOffsets[Index] = -(Bounds.Origin.Z - Bounds.BoxExtent.Z) * VisualScale;
		CharacterRoots[Index]->AddWorldOffset(FVector(0.0f, 0.0f, CharacterGroundOffsets[Index] - PreviousGroundOffset));
	}
	else
	{
		Body->SetRelativeLocation(FVector(0.0f, 0.0f, 86.0f));
		Body->SetRelativeScale3D(FVector(0.72f, 0.72f, 1.35f));
		const float PreviousGroundOffset = CharacterGroundOffsets[Index];
		CharacterGroundOffsets[Index] = 0.0f;
		CharacterRoots[Index]->AddWorldOffset(FVector(0.0f, 0.0f, -PreviousGroundOffset));
		if (!CharacterHeads[Index])
		{
			UStaticMeshComponent* Head = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("CharacterHead_%d"), Index)));
			AddInstanceComponent(Head);
			Head->SetupAttachment(CharacterRoots[Index]);
			Head->SetStaticMesh(LoadBasicMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
			Head->SetRelativeLocation(FVector(0.0f, 0.0f, 178.0f));
			Head->SetRelativeScale3D(FVector(0.48f));
			Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Head->SetCanEverAffectNavigation(false);
			Head->SetCastShadow(false);
			Head->SetMobility(EComponentMobility::Movable);
			Head->RegisterComponent();
			CharacterHeads[Index] = Head;
		}
		CharacterHeads[Index]->SetVisibility(true);
		if (UMaterialInterface* Material = MakeMaterial(Tint, false))
		{
			CharacterHeads[Index]->SetMaterial(0, Material);
		}
	}
	CharacterBaseLocations[Index] = CharacterRoots[Index]->GetComponentLocation();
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
	AddCharacter(PasserbyStartIndex, PasserbyMeshKeys[0], GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioGround);
	AddCharacter(PasserbyStartIndex + 1, PasserbyMeshKeys[1], GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioPink);
	AddCharacter(PasserbyStartIndex + 2, PasserbyMeshKeys[2], GetActorLocation() + FVector(0.0f, 0.0f, LanStudioTuning::GroundZ), FRotator::ZeroRotator, StudioGlow);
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
	// People stand upright: only the yaw is used (a high camera would otherwise tilt them onto their back).
	const FRotator Upright(0.0f, Rotation.Yaw, 0.0f);
	CharacterBaseRotations[Index] = Upright;
	CharacterRoots[Index]->SetWorldLocationAndRotation(GroundedLocation, Upright);
}

FName ALanStudio::PasserbyMeshFor(const int32 PasserbyIndex) const
{
	constexpr int32 MeshCount = UE_ARRAY_COUNT(PasserbyMeshKeys);
	const int32 Offset = FMath::Max(StreetInterviewNumber, 0) * 3;
	return PasserbyMeshKeys[(Offset + FMath::Clamp(PasserbyIndex, 0, 2)) % MeshCount];
}

bool ALanStudio::IsStreetSpotFree(const FVector& Location, const float ClearanceUU) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LanStreetSpot), false);
	QueryParams.AddIgnoredActor(this);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	TArray<FOverlapResult> Overlaps;
	if (World->OverlapMultiByObjectType(Overlaps, Location + FVector(0.0f, 0.0f, ClearanceUU + 20.0f), FQuat::Identity,
		ObjectParams, FCollisionShape::MakeSphere(ClearanceUU), QueryParams))
	{
		return false;
	}

	const float MaxDistance = ClearanceUU + 260.0f;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		const bool bCityActor = IsValid(Actor) && Actor->GetName().Contains(TEXT("sprawl"), ESearchCase::IgnoreCase);
		if (!IsValid(Actor) || Actor == this || (!bCityActor && FVector::DistSquared2D(Actor->GetActorLocation(), Location) > FMath::Square(MaxDistance)))
		{
			continue;
		}

		TInlineComponentArray<UStaticMeshComponent*, 8> Meshes(Actor);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh)
			{
				continue;
			}
			const FString Name = Mesh->GetName() + TEXT(" ") + Actor->GetName();
			if (!Name.Contains(TEXT("lamp"), ESearchCase::IgnoreCase)
				&& !Name.Contains(TEXT("tree"), ESearchCase::IgnoreCase)
				&& !Name.Contains(TEXT("bench"), ESearchCase::IgnoreCase)
				&& !Name.Contains(TEXT("van"), ESearchCase::IgnoreCase)
				&& !Name.Contains(TEXT("building"), ESearchCase::IgnoreCase)
				&& !Name.Contains(TEXT("sprawl"), ESearchCase::IgnoreCase))
			{
				continue;
			}
			const FBoxSphereBounds& Bounds = Mesh->Bounds;
			if (FVector::DistSquared(Location, Bounds.Origin) <= FMath::Square(ClearanceUU + Bounds.SphereRadius))
			{
				return false;
			}
		}
	}
	return true;
}

FVector ALanStudio::FindFreeReporterLocation(const FVector& EventFocus, FVector& OutInterviewDirection) const
{
	const TArray<FVector2D> Candidates = LanCitySprawl::BuildSidewalkCandidates(FVector2D(EventFocus.X, EventFocus.Y), 6);
	const float GroundZ = FMath::Max(EventFocus.Z, LanStudioTuning::GroundZ);
	// Pass 0 keeps the crew at least MinFocusDistance from the event focus so a crowd or other event props stay behind the interviewee
	// instead of on top of the crew; pass 1 accepts any free spot.
	constexpr float MinFocusDistance = 700.0f;
	for (int32 Pass = 0; Pass < 2; ++Pass)
	for (const FVector2D& Candidate : Candidates)
	{
		if (Pass == 0 && FVector2D::Distance(Candidate, FVector2D(EventFocus.X, EventFocus.Y)) < MinFocusDistance)
		{
			continue;
		}
		const FVector Reporter(Candidate.X, Candidate.Y, GroundZ);
		const float NearestNS = 1500.0f + static_cast<float>(FMath::RoundToInt((Candidate.X - 1500.0f) / LanCitySprawl::CellX)) * LanCitySprawl::CellX;
		const float NearestEW = static_cast<float>(FMath::RoundToInt(Candidate.Y / LanCitySprawl::CellY)) * LanCitySprawl::CellY;
		const bool bAlongNS = FMath::Abs(Candidate.X - NearestNS) < FMath::Abs(Candidate.Y - NearestEW);
		FVector Direction = bAlongNS ? FVector(0.0f, FMath::Sign(EventFocus.Y - Candidate.Y), 0.0f)
			: FVector(FMath::Sign(EventFocus.X - Candidate.X), 0.0f, 0.0f);
		if (Direction.IsNearlyZero())
		{
			Direction = bAlongNS ? FVector::ForwardVector : FVector::RightVector;
		}
		const FVector Left = FVector(-Direction.Y, Direction.X, 0.0f);
		const FVector Interviewee = Reporter + Direction * 120.0f;
		const FVector Cameraman = Reporter - Direction * 160.0f + Left * 90.0f;
		if (IsStreetSpotFree(Reporter) && IsStreetSpotFree(Interviewee) && IsStreetSpotFree(Cameraman))
		{
			OutInterviewDirection = Direction;
			return Reporter;
		}
	}

	OutInterviewDirection = FVector::ForwardVector;
	return FVector(EventFocus.X, EventFocus.Y, GroundZ);
}

float ALanStudio::HighestNearbyRoofZ(const FVector& Focus) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return Focus.Z;
	}

	float HighestZ = Focus.Z;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		const bool bCityActor = IsValid(Actor) && Actor->GetName().Contains(TEXT("sprawl"), ESearchCase::IgnoreCase);
		if (!IsValid(Actor) || Actor == this || (!bCityActor && FVector::DistSquared2D(Actor->GetActorLocation(), Focus) > FMath::Square(3500.0f)))
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*, 8> Meshes(Actor);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			if (Mesh)
			{
				HighestZ = FMath::Max(HighestZ, Mesh->Bounds.Origin.Z + Mesh->Bounds.BoxExtent.Z);
			}
		}
	}
	return HighestZ;
}

FVector ALanStudio::ResolveCameraLocation(const FVector& Target, const FVector& DesiredLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return DesiredLocation;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LanBroadcastCamera), true);
	QueryParams.AddIgnoredActor(this);
	FVector Candidate = DesiredLocation;
	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Target, Candidate, ECC_Visibility, QueryParams))
		{
			return Candidate;
		}
		const FVector Direction = (Candidate - Target).GetSafeNormal();
		Candidate = Hit.Location - Direction * 28.0f;
	}
	// A pull-in that collapses next to the subject frames a jacket, not a scene: keep the desired view instead.
	return FVector::Dist(Candidate, Target) < 450.0f ? DesiredLocation : Candidate;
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
	if (ULanPedestriansComponent* Walkers = ULanPedestriansComponent::Find(GetWorld()))
	{
		Walkers->ClearBlockers();
	}
	BuildSet();
	bStreetInterview = false;
	bPasserbyWalking = false;
	bPasserbyWalkingOut = false;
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
	// The set is closed and far from the city: no roof or wall can be in the way, so the camera is placed directly.
	const FVector CameraLocation = Target + (bExpertOnCamera ? FVector(90.0f, -680.0f, 10.0f) : FVector(120.0f, -560.0f, 10.0f));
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
	bPasserbyWalking = false;
	bPasserbyWalkingOut = false;
	bStreetInterview = PasserbyIndex >= 0;
	bReporterNodding = false;
	FVector ReporterDirection = FVector::ForwardVector;
	const FVector ReporterLocation = FindFreeReporterLocation(EventFocus, ReporterDirection);
	StreetInterviewDirection = ReporterDirection;
	const FVector Left = FVector(-ReporterDirection.Y, ReporterDirection.X, 0.0f);
	const FVector PasserbyLocation = ReporterLocation + ReporterDirection * 120.0f;
	const FVector CameramanLocation = ReporterLocation - ReporterDirection * 160.0f + Left * 90.0f;
	// Keep the ambient pedestrians out of the crew, the interviewee and the interviewee's walk-in path.
	if (ULanPedestriansComponent* Walkers = ULanPedestriansComponent::Find(GetWorld()))
	{
		const FVector WalkIn = PasserbyLocation - ReporterDirection * 520.0f + Left * 120.0f;
		Walkers->SetBlockers({ FVector2D(ReporterLocation), FVector2D(PasserbyLocation), FVector2D(CameramanLocation),
			FVector2D((WalkIn + PasserbyLocation) * 0.5f), FVector2D(WalkIn) }, 170.0f);
	}
	const FVector Target = PasserbyIndex >= 0 ? (ReporterLocation + PasserbyLocation) * 0.5f + FVector(0.0f, 0.0f, 140.0f)
		: ReporterLocation + FVector(0.0f, 0.0f, 150.0f);
	// A TV crew shoots along the open street: try positions behind the group along the street axis (far to near, low to high)
	// and take the first one with a clear line of sight to the group.
	FVector CameraLocation = Target - ReporterDirection * 650.0f + Left * 140.0f + FVector(0.0f, 0.0f, 700.0f);
	{
		UWorld* TraceWorld = GetWorld();
		FCollisionQueryParams ViewParams(SCENE_QUERY_STAT(LanBroadcastCamera), true);
		ViewParams.AddIgnoredActor(this);
		static const float Distances[] = { 900.0f, 700.0f, 520.0f };
		static const float Heights[] = { 260.0f, 400.0f, 600.0f, 900.0f };
		bool bFound = false;
		for (const float Distance : Distances)
		{
			for (const float Height : Heights)
			{
				const FVector Candidate = Target - ReporterDirection * Distance + Left * 140.0f + FVector(0.0f, 0.0f, Height);
				FHitResult Hit;
				if (!TraceWorld || !TraceWorld->LineTraceSingleByChannel(Hit, Target, Candidate, ECC_Visibility, ViewParams))
				{
					CameraLocation = Candidate;
					bFound = true;
					break;
				}
			}
			if (bFound)
			{
				break;
			}
		}
	}
	SetCharacterWorldPose(ReporterIndex, ReporterLocation,
		PasserbyIndex >= 0 ? ReporterDirection.Rotation() : (CameraLocation - ReporterLocation).Rotation());
	const FVector CameramanTarget = PasserbyIndex >= 0 ? PasserbyLocation : ReporterLocation;
	SetCharacterWorldPose(CameramanIndex, CameramanLocation, (CameramanTarget - CameramanLocation).Rotation());
	SetCharacterVisible(ReporterIndex, true);
	SetCharacterVisible(CameramanIndex, true);
	if (PasserbyIndex >= 0)
	{
		if (PasserbyIndex == 0)
		{
			++StreetInterviewNumber;
		}
		const int32 Index = PasserbyStartIndex + ActivePasserbyIndex;
		const FLinearColor PasserbyTint = ActivePasserbyIndex == 0 ? StudioGround : ActivePasserbyIndex == 1 ? StudioPink : StudioGlow;
		ApplyCharacterModel(Index, PasserbyMeshFor(ActivePasserbyIndex), PasserbyTint);
		PasserbyWalkStart = PasserbyLocation - ReporterDirection * 520.0f + Left * 120.0f;
		PasserbyWalkTarget = PasserbyLocation;
		PasserbyWalkElapsed = 0.0f;
		bPasserbyWalking = true;
		SetCharacterWorldPose(Index, PasserbyWalkStart, ReporterDirection.Rotation());
		SetCharacterVisible(Index, true);
		// The reporter model already holds a microphone: the old coral box stand-in stays hidden.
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
	if (ULanPedestriansComponent* Walkers = ULanPedestriansComponent::Find(GetWorld()))
	{
		Walkers->ClearBlockers();
	}
	if (ALanReconPawn* Pawn = FindReconPawn())
	{
		Pawn->EndFreeShot();
	}
	SetSpeaker(ELanStageSpeaker::None, false);
	bStreetInterview = false;
	bPasserbyWalking = false;
	bPasserbyWalkingOut = false;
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
	if (Speaker == ELanStageSpeaker::Passerby && !bTalking)
	{
		bReporterNodding = true;
		ReporterNodElapsed = 0.0f;
		if (bStreetInterview && CharacterRoots.IsValidIndex(PasserbyStartIndex + ActivePasserbyIndex)
			&& CharacterRoots[PasserbyStartIndex + ActivePasserbyIndex])
		{
			const int32 Index = PasserbyStartIndex + ActivePasserbyIndex;
			const FVector Left = FVector(-StreetInterviewDirection.Y, StreetInterviewDirection.X, 0.0f);
			PasserbyWalkStart = CharacterRoots[Index]->GetComponentLocation() - FVector(0.0f, 0.0f, CharacterGroundOffsets[Index]);
			PasserbyWalkTarget = PasserbyWalkTarget + StreetInterviewDirection * 520.0f + Left * 120.0f;
			PasserbyWalkElapsed = 0.0f;
			bPasserbyWalking = true;
			bPasserbyWalkingOut = true;
		}
	}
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
	if (bPasserbyWalking && CharacterRoots.IsValidIndex(PasserbyStartIndex + ActivePasserbyIndex))
	{
		PasserbyWalkElapsed += FMath::Max(DeltaSeconds, 0.0f);
		const float Alpha = FMath::Clamp(PasserbyWalkElapsed / FMath::Max(PasserbyWalkDuration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);
		const float Bob = bReduceMotion ? 0.0f : FMath::Abs(FMath::Sin(PasserbyWalkElapsed * UE_TWO_PI * 2.2f)) * 8.0f;
		const float Roll = bReduceMotion ? 0.0f : FMath::Sin(PasserbyWalkElapsed * UE_TWO_PI * 2.2f) * 3.0f;
		const int32 WalkingIndex = PasserbyStartIndex + ActivePasserbyIndex;
		const FVector WalkLocation = FMath::Lerp(PasserbyWalkStart, PasserbyWalkTarget, Alpha)
			+ FVector(0.0f, 0.0f, Bob + CharacterGroundOffsets[WalkingIndex]);
		CharacterRoots[WalkingIndex]->SetWorldLocationAndRotation(WalkLocation, FRotator(0.0f, StreetInterviewDirection.Rotation().Yaw, Roll));
		if (Alpha >= 1.0f)
		{
			bPasserbyWalking = false;
			CharacterBaseLocations[WalkingIndex] = PasserbyWalkTarget + FVector(0.0f, 0.0f, CharacterGroundOffsets[WalkingIndex]);
			CharacterBaseRotations[WalkingIndex] = FRotator(0.0f, (-StreetInterviewDirection).Rotation().Yaw, 0.0f);
			CharacterRoots[WalkingIndex]->SetWorldLocationAndRotation(CharacterBaseLocations[WalkingIndex], CharacterBaseRotations[WalkingIndex]);
			if (bPasserbyWalkingOut)
			{
				SetCharacterVisible(WalkingIndex, false);
				bPasserbyWalkingOut = false;
			}
		}
	}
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
		if (bPasserbyWalking && Index == PasserbyStartIndex + ActivePasserbyIndex)
		{
			continue;
		}
		const LanStudioMotion::FLanStudioGesture Gesture = LanStudioMotion::GestureAt(MotionTime + CharacterPhases[Index], CharacterTalking[Index], bReduceMotion);
		float LookYaw = 0.0f;
		if (SpeakerIndex != INDEX_NONE && Index != SpeakerIndex)
		{
			LookYaw = FMath::Clamp((CharacterBaseLocations[SpeakerIndex].X - CharacterBaseLocations[Index].X) * 0.01f, -5.0f, 5.0f);
		}
		FVector Location = CharacterBaseLocations[Index] + FVector(0.0f, Gesture.LeanUU, Gesture.BounceUU);
		if (Index == ReporterIndex && bStreetInterview && !bReduceMotion)
		{
			Location += StreetInterviewDirection * 12.0f;
		}
		float NodDegrees = Gesture.NodDegrees;
		if (Index == ReporterIndex && bReporterNodding)
		{
			const float NodAlpha = FMath::Clamp(ReporterNodElapsed / 0.55f, 0.0f, 1.0f);
			NodDegrees += bReduceMotion ? 0.0f : FMath::Sin(NodAlpha * PI) * 8.0f;
		}
		const FRotator Rotation = CharacterBaseRotations[Index] + FRotator(NodDegrees, LookYaw, Gesture.SwayDegrees);
		CharacterRoots[Index]->SetWorldLocationAndRotation(Location, Rotation);
	}

	if (bReporterNodding)
	{
		ReporterNodElapsed += FMath::Max(DeltaSeconds, 0.0f);
		if (bReduceMotion || ReporterNodElapsed >= 0.55f)
		{
			bReporterNodding = false;
		}
	}
	if (StreetMic && StreetMic->IsVisible() && bStreetInterview)
	{
		const FVector ReporterLocation = CharacterBaseLocations[ReporterIndex];
		StreetMic->SetWorldLocationAndRotation(ReporterLocation + StreetInterviewDirection * 120.0f + FVector(0.0f, 0.0f, 170.0f), StreetInterviewDirection.Rotation());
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
