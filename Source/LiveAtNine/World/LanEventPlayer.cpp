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

namespace
{
	const FName HurricaneId(TEXT("hurricane"));
	const FName FlyingId(TEXT("flying"));
	const FName RainId(TEXT("rain"));
	const FName FishRainId(TEXT("fishrain"));
	const FName FloodId(TEXT("flood"));
	const FName PigeonsId(TEXT("pigeons"));
	const FName CatParadeId(TEXT("catparade"));
	const FName TrafficId(TEXT("traffic"));
	const FName CrowdId(TEXT("crowd"));
	const FName BlackoutId(TEXT("blackout"));
	const FName SinkholeId(TEXT("sinkhole"));
	const FName UfoId(TEXT("ufo"));
	const FName GiantCatId(TEXT("giantcat"));

	float StableUnit(const int32 Index, const uint32 Salt)
	{
		uint32 Value = static_cast<uint32>(Index) * 1103515245u + Salt;
		Value ^= Value >> 13;
		Value *= 1274126177u;
		return static_cast<float>(Value & 0x00FFFFFFu) / 16777215.0f;
	}

	float WrapPositive(const float Value, const float Range)
	{
		return FMath::Fmod(FMath::Fmod(Value, Range) + Range, Range);
	}

	void BuildRainTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bFish, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float Width = FMath::Max(Radius * 2.2f, 1200.0f);
		const float Depth = FMath::Max(Radius * 1.6f, 900.0f);
		const float Height = FMath::Max(Radius * 1.1f, 700.0f);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float X = (StableUnit(Index, 0x1A2B3C4Du) - 0.5f) * Width;
			const float Y = (StableUnit(Index, 0x55667788u) - 0.5f) * Depth;
			const float Travel = MotionTime * FMath::Max(Speed, 0.25f) * (bFish ? 190.0f : 280.0f) + Index * (Height / FMath::Max(Count, 1));
			const float Z = 35.0f + WrapPositive(Height - Travel, Height);
			const float Wind = (Height - Z) * (bFish ? 0.10f : 0.16f);
			const FVector Location(X + Wind, Y + Wind * 0.25f, Z);
			const FVector Scale = bFish ? FVector(0.85f, 0.85f, 1.25f) : FVector(0.14f, 0.14f, 2.2f); // thin streaks (was 0.3 x 3.0: read as carrots up close)
			const FRotator Rotation = bReduceMotion ? FRotator::ZeroRotator : FRotator(-7.0f, StableUnit(Index, 0xBEEFu) * 360.0f, -4.0f);
			Out[Index] = FTransform(Rotation, Location, Scale);
		}
	}

	void BuildFloodTransforms(const int32 Count, const float Radius, const float Elapsed, const float Duration, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		if (Out.Num() == 0)
		{
			return;
		}
		const float Alpha = bReduceMotion ? 1.0f : FMath::Clamp(Elapsed / FMath::Max(Duration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);
		const float SlabRadius = FMath::Max(Radius, 300.0f);
		Out[0] = FTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, 8.0f + Alpha * 24.0f), FVector(SlabRadius * 0.008f, SlabRadius * 0.006f, 0.08f));
		for (int32 Index = 1; Index < Out.Num(); ++Index)
		{
			const float Angle = StableUnit(Index, 0xB00Bu) * UE_TWO_PI;
			const float Ring = SlabRadius * (0.15f + 0.7f * StableUnit(Index, 0xC0DEu));
			const float Ripple = 1.0f + (bReduceMotion ? 0.25f : 0.35f * FMath::Sin(Elapsed * 2.0f + Index));
			Out[Index] = FTransform(FRotator::ZeroRotator, FVector(FMath::Cos(Angle) * Ring, FMath::Sin(Angle) * Ring, 10.0f + Alpha * 24.0f), FVector(0.75f * Ripple, 0.75f * Ripple, 0.025f));
		}
	}

	void BuildPigeonTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		const float Travel = WrapPositive(MotionTime * FMath::Max(Speed, 0.1f) * 100.0f + Radius, FMath::Max(Radius * 2.0f, 1.0f)) - FMath::Max(Radius, 1.0f);
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float Angle = StableUnit(Index, 0xC0FFEEu) * UE_TWO_PI;
			const float Distance = Radius * (0.25f + 0.65f * StableUnit(Index, 0xA11CEu));
			const float Phase = StableUnit(Index, 0xFACEu) * UE_TWO_PI;
			const float Flap = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 8.0f + Phase) * 0.10f;
			const FVector Location(Travel + FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 260.0f + FMath::Sin(MotionTime * 1.8f + Phase) * 35.0f);
			Out[Index] = FTransform(FRotator(0.0f, FMath::RadiansToDegrees(Angle), 0.0f), Location, FVector(0.45f * (1.0f - Flap), 0.45f * (1.0f - Flap), 0.45f * (1.0f + Flap))); // small: a pigeon next to 760 uu buildings
		}
	}

	void BuildMarchTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float LineLength = FMath::Max(Radius * 2.0f, 900.0f);
		const float Spacing = LineLength / FMath::Max(Count, 1);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float X = WrapPositive(MotionTime * FMath::Max(Speed, 0.1f) * 110.0f + Index * Spacing + Radius, LineLength) - Radius;
			const float Lane = static_cast<float>((Index % 3) - 1) * 85.0f;
			const float Bob = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 4.0f + Index * 0.8f) * 7.0f;
			Out[Index] = FTransform(FRotator::ZeroRotator, FVector(X, Lane, Bob), FVector(1.0f, 1.0f, 1.0f + (bReduceMotion ? 0.0f : 0.03f * FMath::Sin(MotionTime * 4.0f + Index))));
		}
	}

	void BuildStompTransforms(const FName Id, const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		if (Id == SinkholeId)
		{
			const FVector Scale(FMath::Max(Radius * 0.010f, 1.5f), FMath::Max(Radius * 0.010f, 1.5f), 0.12f);
			for (int32 Index = 0; Index < Out.Num(); ++Index)
			{
				const float Angle = Out.Num() > 1 ? static_cast<float>(Index) / static_cast<float>(Out.Num()) * UE_TWO_PI : 0.0f;
				const float Ring = Index == 0 ? 0.0f : Radius * 0.007f;
				// The pit opens on top of the deck (z 14 > deck top 12) and grows to full size: sinking below the deck made it invisible.
				const float Growth = bReduceMotion ? 1.0f : FMath::Clamp(Elapsed * FMath::Max(Speed, 0.1f) * 0.8f, 0.05f, 1.0f);
				const FVector Ringed = Index == 0 ? Scale : FVector(Scale.X * 1.15f, Scale.Y * 1.15f, 0.05f);
				Out[Index] = FTransform(FRotator::ZeroRotator, FVector(FMath::Cos(Angle) * Ring, FMath::Sin(Angle) * Ring, Index == 0 ? 16.0f : 14.0f), FVector(Ringed.X * Growth, Ringed.Y * Growth, Ringed.Z));
			}
			return;
		}

		const bool bGiantCat = Id == GiantCatId;
		const float Footfall = bReduceMotion ? 0.0f : FMath::Abs(FMath::Sin(MotionTime * FMath::Max(Speed * (bGiantCat ? 0.55f : 1.0f), 0.3f)));
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float Step = bGiantCat ? Footfall : (bReduceMotion ? 0.0f : FMath::Abs(FMath::Sin(MotionTime * FMath::Max(Speed, 1.0f))));
			const float Size = bGiantCat ? 1.8f : 1.0f;
			Out[Index] = FTransform(FRotator(0.0f, bGiantCat && !bReduceMotion ? FMath::Sin(MotionTime * 0.3f) * 4.0f : 0.0f, 0.0f), FVector(0.0f, 0.0f, Step * Radius * (bGiantCat ? 0.08f : 0.15f)), FVector(Size + Step * 0.12f, Size - Step * 0.08f, Size + Step * 0.20f));
		}
	}

	void BuildBeamTransforms(const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Saucer, TArray<FTransform>& Beam)
	{
		Saucer.Reset();
		Saucer.SetNumUninitialized(1);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed * FMath::Max(Speed, 0.1f);
		const FVector SaucerLocation(FMath::Sin(MotionTime * 0.45f) * Radius * 0.18f, FMath::Cos(MotionTime * 0.31f) * Radius * 0.12f, Radius * 0.65f + FMath::Sin(MotionTime * 0.9f) * 18.0f);
		Saucer[0] = FTransform(FRotator(0.0f, bReduceMotion ? 0.0f : MotionTime * 12.0f, bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 0.7f) * 4.0f), SaucerLocation, FVector(1.8f, 1.8f, 0.35f));
		Beam.Reset();
		Beam.SetNumUninitialized(3);
		for (int32 Index = 0; Index < Beam.Num(); ++Index)
		{
			const float BeamAlpha = (Index + 1.0f) / 3.0f;
			Beam[Index] = FTransform(FRotator::ZeroRotator, SaucerLocation - FVector(0.0f, 0.0f, Radius * (0.18f + BeamAlpha * 0.36f)), FVector(0.22f + BeamAlpha * 0.06f, 0.22f + BeamAlpha * 0.06f, 0.7f));
		}
	}
}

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
	FrameTransforms.Reserve(512);
	AuxTransforms.Reserve(6);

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
	ActiveDarkCount = Row.Id == HurricaneId && ActiveCount > 0 ? FMath::Min(6, FMath::Max(1, ActiveCount / 12)) : 0;
	ActivePrimaryCount = ActiveCount - ActiveDarkCount;
	ActiveAuxPool = nullptr;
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
	if (Row.Id == HurricaneId || Row.Id == FlyingId)
	{
		// Storm clouds read grey whatever the tone: keep only a hint of the tone colour.
		if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(ActivePool->GetMaterial(0)))
		{
			Material->SetVectorParameterValue(TEXT("Tint"), FLinearColor::LerpUsingHSV(ToneColor(Tone), FLinearColor(0.30f, 0.32f, 0.40f, 1.0f), 0.85f));
		}
	}
	for (int32 Index = 0; Index < ActivePrimaryCount; ++Index)
	{
		ActivePool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, LanMotion::ReduceMotion() ? FVector(PropScale) : FVector::ZeroVector));
	}

	if (Row.Id == UfoId)
	{
		const FName BeamPoolKey(TEXT("__ufo_beam"));
		ActiveAuxPool = EnsurePool(BeamPoolKey, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		if (ActiveAuxPool)
		{
			ActiveAuxPool->ClearInstances();
			ApplyToneTint(ActiveAuxPool, Tone);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				ActiveAuxPool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, FVector::ZeroVector));
			}
			ActiveAuxPool->SetVisibility(true);
		}
	}
	else if (Row.Id == HurricaneId && ActiveDarkCount > 0)
	{
		const FName DarkPoolKey(TEXT("__hurricane_base"));
		ActiveAuxPool = EnsurePool(DarkPoolKey, Mesh);
		if (ActiveAuxPool)
		{
			ActiveAuxPool->ClearInstances();
			ApplyToneTint(ActiveAuxPool, Tone);
			if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(ActiveAuxPool->GetMaterial(0)))
			{
				Material->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.28f, 0.31f, 0.46f, 1.0f));
			}
			for (int32 Index = 0; Index < ActiveDarkCount; ++Index)
			{
				ActiveAuxPool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, FVector::ZeroVector));
			}
			ActiveAuxPool->SetVisibility(true);
		}
	}

	if (ActiveRow.Duration <= 0.0f)
	{
		ActivePool->SetVisibility(false);
		if (ActiveAuxPool)
		{
			ActiveAuxPool->SetVisibility(false);
		}
		ActivePool = nullptr;
		ActiveAuxPool = nullptr;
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
	ActiveAuxPool = nullptr;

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

	// Rows with District "Any" (rain, flying objects...) play at the origin (see ActiveCenter): focus the camera there too,
	// otherwise it stays on the previous beat's district and the effect is out of frame.
	Out = FVector::ZeroVector;
	return true;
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
		if (ActiveAuxPool)
		{
			ActiveAuxPool->SetVisibility(false);
		}
		ActivePool = nullptr;
		ActiveAuxPool = nullptr;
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

void ALanEventPlayer::ApplyTransforms(UInstancedStaticMeshComponent* Pool, const TArray<FTransform>& Transforms, const float EventScale, const bool bMarkRenderStateDirty) const
{
	if (!Pool)
	{
		return;
	}

	const int32 Count = FMath::Min(Pool->GetInstanceCount(), Transforms.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTransform Transform = Transforms[Index];
		Transform.SetTranslation(Transform.GetTranslation() + ActiveCenter);
		Transform.SetScale3D(Transform.GetScale3D() * (PropScale * EventScale));
		Pool->UpdateInstanceTransform(Index, Transform, false, false, true);
	}
	if (bMarkRenderStateDirty)
	{
		Pool->MarkRenderStateDirty();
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
	const bool bReduceMotion = LanMotion::ReduceMotion();
	const float Speed = bReduceMotion ? 0.0f : ActiveRow.Speed;
	const float Radius = FMath::Max(ActiveRow.Radius, 0.0f);
	const float MotionTime = bReduceMotion ? 0.0f : ActiveElapsed;
	const float EnvelopeTransition = (ActiveRow.Id == HurricaneId || ActiveRow.Id == FlyingId) ? ActiveRow.Duration * 0.15f : 0.25f;
	const float EventScale = bReduceMotion ? 1.0f : LanWorldMotion::EventScaleEnvelope(ActiveElapsed, ActiveRow.Duration, EnvelopeTransition);
	const float PatternAlpha = bReduceMotion ? 0.0f : Alpha;

	if (ActiveRow.Id == BlackoutId)
	{
		const float Flicker = FMath::Sin(MotionTime * FMath::Max(ActiveRow.Speed, 0.1f) * 7.1f + FMath::Sin(MotionTime * 2.3f) * 1.9f)
			+ 0.35f * FMath::Sin(MotionTime * 17.7f + 0.7f);
		ActivePool->SetVisibility(bReduceMotion || Flicker > 0.0f);
	}
	else
	{
		ActivePool->SetVisibility(true);
	}

	if (ActiveRow.Id == HurricaneId || ActiveRow.Id == FlyingId)
	{
		LanWorldMotion::BuildFunnelTransforms(ActiveCount, Radius, ActiveRow.Id == FlyingId ? 1100.0f : 1500.0f, MotionTime, Speed, ActiveRow.Id == FlyingId, bReduceMotion, FrameTransforms);
		if (ActiveRow.Id == HurricaneId && ActiveCount > 0)
		{
			const int32 DustCount = FMath::Min(6, FMath::Max(1, ActiveCount / 12));
			const FVector DustOrigin(
				FMath::Sin(MotionTime * 0.55f) * Radius * 0.18f,
				FMath::Cos(MotionTime * 0.43f) * Radius * 0.13f,
				8.0f);
			for (int32 Index = 0; Index < DustCount; ++Index)
			{
				const float Angle = static_cast<float>(Index) / static_cast<float>(DustCount) * UE_TWO_PI + MotionTime * 0.8f;
				FrameTransforms[Index] = FTransform(FRotator::ZeroRotator, DustOrigin + FVector(FMath::Cos(Angle) * Radius * 0.38f, FMath::Sin(Angle) * Radius * 0.38f, 0.0f), FVector(2.8f, 2.8f, 0.15f));
			}
		}
	}
	else if (ActiveRow.Id == RainId || ActiveRow.Id == FishRainId)
	{
		BuildRainTransforms(ActiveCount, Radius, Speed, MotionTime, ActiveRow.Id == FishRainId, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == FloodId)
	{
		BuildFloodTransforms(ActiveCount, Radius, MotionTime, ActiveRow.Duration, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == PigeonsId)
	{
		BuildPigeonTransforms(ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == CatParadeId || ActiveRow.Id == TrafficId || ActiveRow.Id == CrowdId)
	{
		BuildMarchTransforms(ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == SinkholeId || ActiveRow.Id == GiantCatId)
	{
		BuildStompTransforms(ActiveRow.Id, ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == UfoId)
	{
		BuildBeamTransforms(Radius, Speed, MotionTime, bReduceMotion, FrameTransforms, AuxTransforms);
	}
	else
	{
		FrameTransforms.Reset();
		FrameTransforms.SetNumUninitialized(ActiveCount);
		for (int32 Index = 0; Index < FrameTransforms.Num(); ++Index)
		{
			const float NormalizedIndex = ActiveCount > 0 ? static_cast<float>(Index) / static_cast<float>(ActiveCount) : 0.0f;
			const float Angle = NormalizedIndex * UE_TWO_PI + MotionTime * Speed;
			FVector Location(0.0f, 0.0f, 0.0f);
			FVector Scale = FVector::OneVector;
			switch (ActivePattern)
			{
			case EEventPattern::Fall:
				Location = FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 400.0f - Speed * MotionTime - Index * 20.0f);
				break;
			case EEventPattern::Swirl:
				Location = FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Radius * 0.5f + Index * 8.0f);
				break;
			case EEventPattern::Rise:
				Location = FVector((NormalizedIndex - 0.5f) * Radius * 2.0f, 0.0f, Speed * MotionTime);
				break;
			case EEventPattern::March:
				Location = FVector(-Radius + WrapPositive(Speed * MotionTime + Index * Radius * 0.25f, FMath::Max(Radius * 2.0f, 1.0f)), (NormalizedIndex - 0.5f) * Radius, 0.0f);
				break;
			case EEventPattern::Stomp:
				Location = FVector(0.0f, 0.0f, FMath::Abs(FMath::Sin(MotionTime * FMath::Max(Speed, 1.0f))) * Radius * 0.15f);
				Scale = FVector(1.0f + 0.1f * FMath::Sin(Alpha * UE_TWO_PI), 1.0f - 0.08f * FMath::Sin(Alpha * UE_TWO_PI), 1.0f);
				break;
			case EEventPattern::Beam:
				Location = FVector(FMath::Cos(Angle) * Radius * 0.25f, FMath::Sin(Angle) * Radius * 0.25f, Speed * MotionTime);
				break;
			case EEventPattern::Pop:
			default:
				Location = FVector(0.0f, 0.0f, FMath::Sin(PatternAlpha * PI) * Radius);
				Scale = FVector(1.0f + 0.15f * FMath::Sin(PatternAlpha * PI), 1.0f + 0.15f * FMath::Sin(PatternAlpha * PI), 1.0f + 0.25f * FMath::Sin(PatternAlpha * PI));
				break;
			}
			FrameTransforms[Index] = FTransform(FRotator::ZeroRotator, Location, bReduceMotion ? FVector::OneVector : Scale);
		}
	}

	if (ActiveDarkCount > 0 && ActiveRow.Id == HurricaneId)
	{
		AuxTransforms.SetNumUninitialized(ActiveDarkCount);
		for (int32 Index = 0; Index < ActiveDarkCount; ++Index)
		{
			AuxTransforms[Index] = FrameTransforms[Index];
		}
		for (int32 Index = ActiveDarkCount; Index < ActiveCount; ++Index)
		{
			FrameTransforms[Index - ActiveDarkCount] = FrameTransforms[Index];
		}
		FrameTransforms.SetNum(ActivePrimaryCount, EAllowShrinking::No);
	}

	ApplyTransforms(ActivePool, FrameTransforms, EventScale, false);
	if (ActiveAuxPool && (ActiveRow.Id == UfoId || ActiveRow.Id == HurricaneId))
	{
		ApplyTransforms(ActiveAuxPool, AuxTransforms, EventScale, true);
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
	float Wave = FMath::Sin(ActiveElapsed * 35.0f);
	if (ActiveRow.Id == GiantCatId)
	{
		const float Footfall = FMath::Abs(FMath::Sin(ActiveElapsed * FMath::Max(ActiveRow.Speed * 0.55f, 0.3f)));
		Wave *= FMath::Pow(Footfall, 8.0f);
	}
	const float Amount = ActiveRow.ShakeAmount * Envelope * Wave;
	PlayerController->PlayerCameraManager->ViewTarget.POV.Location += FVector(Amount, -Amount * 0.5f, Amount * 0.25f);
	PlayerController->PlayerCameraManager->ViewTarget.POV.Rotation += FRotator(Amount * 0.05f, Amount * 0.04f, 0.0f);
}
