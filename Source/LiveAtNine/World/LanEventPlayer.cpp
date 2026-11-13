#include "World/LanEventPlayer.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/LanUiMotion.h"
#include "UObject/ConstructorHelpers.h"
#include "World/LanWorldMotion.h"

ALanEventPlayer::ALanEventPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ToyMat(TEXT("/Game/_Game/Core/Materials/M_Toy.M_Toy"));
	if (ToyMat.Succeeded())
	{
		ToneMaterial = ToyMat.Object;
	}

	DistrictCenters.Add(TEXT("Harbor"), FVector(-900.0f, 0.0f, 0.0f));
	DistrictCenters.Add(TEXT("Downtown"), FVector::ZeroVector);
	DistrictCenters.Add(TEXT("Suburb"), FVector(900.0f, 0.0f, 0.0f));
}

void ALanEventPlayer::PlayBeat(const FLanEventRow& Row, const ETone Tone, const int32 BeatIndex)
{
	StopAll();

	ActiveRow = Row;
	ActivePattern = Row.Pattern;
	ActiveBeatIndex = BeatIndex;
	ActiveElapsed = 0.0f;
	ActiveCount = FMath::Clamp(Row.Count, 0, 512);
	ActiveCenter = FVector::ZeroVector;
	if (const FVector* DistrictCenter = DistrictCenters.Find(Row.District))
	{
		ActiveCenter = *DistrictCenter;
	}

	const FName RequestedKey = Row.Mesh;
	UStaticMesh* Mesh = ResolveMesh(RequestedKey);
	const TSoftObjectPtr<UStaticMesh>* RequestedMesh = MeshByKey.Find(RequestedKey);
	const FName PoolKey = RequestedMesh && !RequestedMesh->IsNull() ? RequestedKey : NAME_None;
	ActivePool = EnsurePool(PoolKey, Mesh);
	if (!ActivePool)
	{
		return;
	}

	ActivePool->ClearInstances();
	ActivePool->SetVisibility(true);
	ApplyToneTint(ActivePool, Tone);
	for (int32 Index = 0; Index < ActiveCount; ++Index)
	{
		ActivePool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, LanMotion::ReduceMotion() ? FVector(PropScale) : FVector::ZeroVector));
	}

	if (ActiveRow.Duration <= 0.0f)
	{
		ActivePool->SetVisibility(false);
		ActivePool = nullptr;
		ActiveBeatIndex = INDEX_NONE;
		OnBeatFinished.Broadcast(BeatIndex);
		return;
	}

	bBeatActive = true;
	SetActorTickEnabled(true);
}

void ALanEventPlayer::StopAll()
{
	bBeatActive = false;
	SetActorTickEnabled(false);
	ActiveBeatIndex = INDEX_NONE;
	ActivePool = nullptr;

	for (TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : Pools)
	{
		if (Pair.Value)
		{
			Pair.Value->SetVisibility(false);
		}
	}
}

bool ALanEventPlayer::GetDistrictCenter(const FName District, FVector& Out) const
{
	if (const FVector* Center = DistrictCenters.Find(District))
	{
		Out = *Center;
		return true;
	}

	return false;
}

void ALanEventPlayer::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBeatActive || !ActivePool)
	{
		return;
	}

	ActiveElapsed += DeltaSeconds;
	const float Duration = FMath::Max(ActiveRow.Duration, KINDA_SMALL_NUMBER);
	if (ActiveElapsed >= Duration)
	{
		ActiveElapsed = Duration;
	}

	UpdatePattern();
	ApplyCameraShake();

	if (ActiveElapsed >= Duration)
	{
		const int32 FinishedBeat = ActiveBeatIndex;
		ActivePool->SetVisibility(false);
		ActivePool = nullptr;
		ActiveBeatIndex = INDEX_NONE;
		bBeatActive = false;
		SetActorTickEnabled(false);
		OnBeatFinished.Broadcast(FinishedBeat);
	}
}

UInstancedStaticMeshComponent* ALanEventPlayer::EnsurePool(const FName PoolKey, UStaticMesh* Mesh)
{
	if (!Mesh)
	{
		return nullptr;
	}

	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(PoolKey))
	{
		return Existing->Get();
	}

	const FName ComponentName = *FString::Printf(TEXT("EventPool_%s"), *PoolKey.ToString());
	UInstancedStaticMeshComponent* Pool = NewObject<UInstancedStaticMeshComponent>(this, ComponentName);
	Pool->SetupAttachment(SceneRoot);
	Pool->SetStaticMesh(Mesh);
	Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pool->SetMobility(EComponentMobility::Movable);
	Pool->RegisterComponent();
	Pool->SetVisibility(false);
	Pools.Add(PoolKey, Pool);
	return Pool;
}

UStaticMesh* ALanEventPlayer::ResolveMesh(const FName MeshKey) const
{
	if (const TSoftObjectPtr<UStaticMesh>* SoftMesh = MeshByKey.Find(MeshKey))
	{
		if (UStaticMesh* Mesh = SoftMesh->LoadSynchronous())
		{
			return Mesh;
		}
	}

	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

void ALanEventPlayer::ApplyToneTint(UInstancedStaticMeshComponent* Pool, const ETone Tone) const
{
	if (!Pool)
	{
		return;
	}

	UMaterialInterface* BaseMaterial = ToneMaterial ? ToneMaterial.Get() : Pool->GetMaterial(0);
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Pool);
		Material->SetVectorParameterValue(TEXT("Tint"), ToneColor(Tone));
		Pool->SetMaterial(0, Material);
	}
}

FLinearColor ALanEventPlayer::ToneColor(const ETone Tone)
{
	switch (Tone)
	{
	case ETone::Cute:
		return FLinearColor(1.0f, 0.559f, 0.718f);
	case ETone::Outrage:
		return FLinearColor(1.0f, 0.541f, 0.235f);
	case ETone::Humor:
		return FLinearColor(1.0f, 0.949f, 0.478f);
	case ETone::Fear:
	default:
		return FLinearColor(1.0f, 0.353f, 0.235f);
	}
}

void ALanEventPlayer::UpdatePattern()
{
	if (!ActivePool)
	{
		return;
	}

	const float Alpha = FMath::Clamp(ActiveElapsed / FMath::Max(ActiveRow.Duration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);
	const float Speed = ActiveRow.Speed;
	const float Radius = FMath::Max(ActiveRow.Radius, 0.0f);

	if (ActivePattern == EEventPattern::Flicker)
	{
		const float HalfPeriod = FMath::Max(0.05f, Speed > 0.0f ? 0.5f / Speed : 0.25f);
		ActivePool->SetVisibility(FMath::Fmod(ActiveElapsed, HalfPeriod * 2.0f) < HalfPeriod);
	}
	else
	{
		ActivePool->SetVisibility(true);
	}

	const bool bReduceMotion = LanMotion::ReduceMotion();
	const float EventScale = bReduceMotion ? 1.0f : LanWorldMotion::EventScaleEnvelope(ActiveElapsed, ActiveRow.Duration);
	for (int32 Index = 0; Index < ActiveCount; ++Index)
	{
		const float NormalizedIndex = ActiveCount > 0 ? static_cast<float>(Index) / static_cast<float>(ActiveCount) : 0.0f;
		const float Angle = NormalizedIndex * UE_TWO_PI + ActiveElapsed * Speed;
		FVector Location = ActiveCenter;
		FVector Scale = FVector::OneVector;

		switch (ActivePattern)
		{
		case EEventPattern::Fall:
			Location += FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 400.0f - Speed * ActiveElapsed - Index * 20.0f);
			break;
		case EEventPattern::Swirl:
		{
			const float CurrentRadius = Radius * (1.0f - 0.35f * Alpha);
			Location += FVector(FMath::Cos(Angle) * CurrentRadius, FMath::Sin(Angle) * CurrentRadius, Radius * 0.5f + Index * 8.0f);
			break;
		}
		case EEventPattern::Rise:
			Location += FVector((NormalizedIndex - 0.5f) * Radius * 2.0f, 0.0f, Speed * ActiveElapsed);
			break;
		case EEventPattern::March:
			Location += FVector(-Radius + FMath::Fmod(Speed * ActiveElapsed + Index * Radius * 0.25f, FMath::Max(Radius * 2.0f, 1.0f)), (NormalizedIndex - 0.5f) * Radius, 0.0f);
			break;
		case EEventPattern::Stomp:
			Location += FVector(0.0f, 0.0f, FMath::Abs(FMath::Sin(ActiveElapsed * FMath::Max(Speed, 1.0f))) * Radius * 0.15f);
			Scale = FVector(1.0f + 0.1f * FMath::Sin(Alpha * UE_TWO_PI), 1.0f - 0.08f * FMath::Sin(Alpha * UE_TWO_PI), 1.0f);
			break;
		case EEventPattern::Beam:
			Location += FVector(FMath::Cos(Angle) * Radius * 0.25f, FMath::Sin(Angle) * Radius * 0.25f, Speed * ActiveElapsed);
			break;
		case EEventPattern::Pop:
		default:
			Location += FVector(0.0f, 0.0f, FMath::Sin(Alpha * PI) * Radius);
			Scale = FVector(1.0f + 0.15f * FMath::Sin(Alpha * PI), 1.0f + 0.15f * FMath::Sin(Alpha * PI), 1.0f + 0.25f * FMath::Sin(Alpha * PI));
			break;
		}
		if (bReduceMotion)
		{
			Scale = FVector::OneVector;
		}

		ActivePool->UpdateInstanceTransform(Index, FTransform(FRotator::ZeroRotator, Location, Scale * (PropScale * EventScale)), false, false, true);
	}
	ActivePool->MarkRenderStateDirty();
}

void ALanEventPlayer::ApplyCameraShake() const
{
	if (LanMotion::ReduceMotion() || ActiveRow.ShakeAmount <= 0.0f || !GetWorld())
	{
		return;
	}

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	const float Duration = FMath::Max(ActiveRow.Duration, KINDA_SMALL_NUMBER);
	const float Envelope = 1.0f - FMath::Clamp(ActiveElapsed / Duration, 0.0f, 1.0f);
	const float Wave = FMath::Sin(ActiveElapsed * 35.0f);
	const float Amount = ActiveRow.ShakeAmount * Envelope * Wave;
	PlayerController->PlayerCameraManager->ViewTarget.POV.Location += FVector(Amount, -Amount * 0.5f, Amount * 0.25f);
	PlayerController->PlayerCameraManager->ViewTarget.POV.Rotation += FRotator(Amount * 0.05f, Amount * 0.04f, 0.0f);
}
