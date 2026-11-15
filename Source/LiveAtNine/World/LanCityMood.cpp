#include "World/LanCityMood.h"

#include "Components/ActorComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/LanUiMotion.h"
#include "World/LanAmbientMotion.h"
#include "World/LanPedestrians.h"

namespace
{
	constexpr int32 MaxCats = 60;
	constexpr float BaseCatLength = 62.0f; // a roof cat at scale 1; CatScale grows it up to 2.5x
	// Tripo mood_blimp is 100 uu long; this makes it read as a blimp over the city.
	constexpr float BlimpBaseScale = 8.0f;
	constexpr float MoodInterpSpeed = 3.0f;
	constexpr float CatSettledTolerance = 0.01f;
	constexpr float WarmFogR = 0.90f;
	constexpr float WarmFogG = 0.62f;
	constexpr float WarmFogB = 0.36f;
	constexpr float FearFogR = 0.28f;
	constexpr float FearFogG = 0.16f;
	constexpr float FearFogB = 0.42f;

	float SmoothFear(const float Fear)
	{
		const float X = FMath::Clamp((Fear - 30.0f) / 70.0f, 0.0f, 1.0f);
		return X * X * (3.0f - 2.0f * X);
	}
}

ALanCityMood::ALanCityMood()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	Pedestrians = CreateDefaultSubobject<ULanPedestriansComponent>(TEXT("Pedestrians"));

	// No default trust signs: the old stand-in cubes sat in the middle of the street. SignAnchors stays an editor-only override.
}

void ALanCityMood::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestoreEnvironment();
	Super::EndPlay(EndPlayReason);
}

int32 ALanCityMood::CatsOnRoofs(const FLanStats& Stats)
{
#if !UE_BUILD_SHIPPING
	// QA switch (-LanCats=N): force N roof cats so the roof spots can be checked on screen.
	int32 Forced = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("LanCats="), Forced))
	{
		return FMath::Clamp(Forced, 0, MaxCats);
	}
#endif
	return FMath::Clamp(FMath::FloorToInt(FMath::Max(Stats.Catness, 0.0f) / 3.0f), 0, MaxCats);
}

float ALanCityMood::CatScale(const FLanStats& Stats)
{
	return 1.0f + 1.5f * FMath::Clamp(FMath::Max(Stats.Catness, 0.0f) / 60.0f, 0.0f, 1.0f);
}

bool ALanCityMood::ShowGiantCat(const FLanStats& Stats)
{
	return Stats.Catness >= 80.0f;
}

float ALanCityMood::FearTint(const FLanStats& Stats)
{
	return SmoothFear(Stats.Fear);
}

float ALanCityMood::FogDensity(const FLanStats& Stats)
{
	return FMath::Lerp(0.004f, 0.022f, FearTint(Stats));
}

FLinearColor ALanCityMood::FearFogColor(const FLanStats& Stats)
{
	const float Amount = FearTint(Stats);
	return FLinearColor(
		FMath::Lerp(WarmFogR, FearFogR, Amount),
		FMath::Lerp(WarmFogG, FearFogG, Amount),
		FMath::Lerp(WarmFogB, FearFogB, Amount),
		1.0f);
}

float ALanCityMood::FearVignette(const FLanStats& Stats)
{
	return FMath::Lerp(0.35f, 0.95f, FearTint(Stats));
}

float ALanCityMood::FearSaturation(const FLanStats& Stats)
{
	return FMath::Lerp(1.0f, 0.35f, FearTint(Stats));
}

float ALanCityMood::CatHopHeight(const float Elapsed, const float Phase, const float Duration, const float Amplitude)
{
	if (Elapsed < 0.0f || Elapsed >= Duration || Duration <= 0.0f)
	{
		return 0.0f;
	}

	const float Alpha = FMath::Clamp(Elapsed / Duration, 0.0f, 1.0f);
	const float Shape = 0.9f + 0.1f * FMath::Cos(Phase);
	return FMath::Max(Amplitude, 0.0f) * FMath::Sin(Alpha * PI) * Shape;
}

FVector ALanCityMood::CatHopScale(const float Elapsed, const float Phase, const float Duration)
{
	const float Lift = FMath::Clamp(CatHopHeight(Elapsed, Phase, Duration, 1.0f), 0.0f, 1.0f);
	return FVector(1.0f - 0.08f * Lift, 1.0f - 0.08f * Lift, 1.0f + 0.14f * Lift);
}

bool ALanCityMood::ShowBlimp(const FLanStats& Stats)
{
	return Stats.Buzz >= 70.0f;
}

bool ALanCityMood::BlimpDrifts(const FLanStats& Stats)
{
	return Stats.Buzz >= 40.0f;
}

bool ALanCityMood::TrustSigns(const FLanStats& Stats)
{
	return Stats.Trust >= 30.0f;
}

void ALanCityMood::Apply(const FLanStats& Stats)
{
	FLanStats ClampedStats = Stats;
	ClampedStats.Clamp();
	CacheEnvironment();

	TargetCatCount = CatsOnRoofs(ClampedStats);
	TargetCatScale = CatScale(ClampedStats);
	TargetFearTint = FearTint(ClampedStats);
	TargetFogDensity = FogDensity(ClampedStats);
	TargetFearColor = FearFogColor(ClampedStats);
	TargetFearVignette = FearVignette(ClampedStats);
	TargetFearSaturation = FearSaturation(ClampedStats);
	bTargetGiantCat = ShowGiantCat(ClampedStats);
	bTargetBlimp = ShowBlimp(ClampedStats);
	bTargetBlimpDrift = BlimpDrifts(ClampedStats);
	ScanAmbientMotionActors();

	if (!bHasApplied || TargetCatCount != AppliedCats || CatTransforms.Num() == 0)
	{
		UpdateCats(TargetCatCount);
		AppliedCats = TargetCatCount;
	}

	if (bTargetGiantCat)
	{
		if (UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("GiantCat")))
		{
			if (Pool->GetInstanceCount() == 0)
			{
				Pool->AddInstance(FTransform(FRotator::ZeroRotator, GiantCatLocation, FVector::ZeroVector));
			}
			Pool->SetVisibility(true);
		}
	}
	if (bTargetBlimp)
	{
		if (UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("Blimp")))
		{
			if (Pool->GetInstanceCount() == 0)
			{
				Pool->AddInstance(FTransform(FRotator::ZeroRotator, BlimpLocation, FVector::ZeroVector));
			}
			Pool->SetVisibility(true);
		}
	}

	if (!bHasApplied || bTargetGiantCat != bAppliedGiantCat)
	{
		bAppliedGiantCat = bTargetGiantCat;
	}
	if (!bHasApplied || bTargetBlimp != bAppliedBlimp)
	{
		bAppliedBlimp = bTargetBlimp;
	}

	const bool bShowSigns = TrustSigns(ClampedStats);
	const bool bHighTrust = ClampedStats.Trust > 60.0f;
	if (!bHasApplied || bShowSigns != bAppliedTrustSigns || bHighTrust != bAppliedTrustHigh)
	{
		UpdateSigns(bShowSigns, bHighTrust);
		bAppliedTrustSigns = bShowSigns;
		bAppliedTrustHigh = bHighTrust;
	}

	bHasApplied = true;
	SetActorTickEnabled(true);
}

void ALanCityMood::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateAnimatedPools(DeltaSeconds);

	CurrentFearTint = FMath::FInterpTo(CurrentFearTint, TargetFearTint, DeltaSeconds, MoodInterpSpeed);
	ApplyFearEnvironment(CurrentFearTint);

	bool bCatsSettled = true;
	for (int32 Index = 0; Index < CatScales.Num(); ++Index)
	{
		const float Target = Index < TargetCatCount ? TargetCatScale : 0.0f;
		if (!FMath::IsNearlyEqual(CatScales[Index], Target, CatSettledTolerance))
		{
			bCatsSettled = false;
			break;
		}
	}

	const bool bSettled = bCatsSettled
		&& FMath::IsNearlyEqual(CurrentFearTint, TargetFearTint, CatSettledTolerance)
		&& FMath::IsNearlyEqual(GiantCatVisibility, bTargetGiantCat ? 1.0f : 0.0f, CatSettledTolerance)
		&& FMath::IsNearlyEqual(BlimpVisibility, bTargetBlimp ? 1.0f : 0.0f, CatSettledTolerance)
		&& FMath::IsNearlyEqual(TrustSignVisibility, bAppliedTrustSigns ? 1.0f : 0.0f, CatSettledTolerance)
		&& !(bTargetBlimp && bTargetBlimpDrift)
		&& (TargetCatCount <= 0 || LanMotion::ReduceMotion()); // visible cats keep hopping
	if (bSettled)
	{
		SetActorTickEnabled(false);
	}
}

UInstancedStaticMeshComponent* ALanCityMood::EnsurePool(const FName PoolKey)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(PoolKey))
	{
		return Existing->Get();
	}

	UStaticMesh* Mesh = ResolveMesh(PoolKey);
	if (!Mesh)
	{
		return nullptr;
	}

	const FName ComponentName = *FString::Printf(TEXT("MoodPool_%s"), *PoolKey.ToString());
	UInstancedStaticMeshComponent* Pool = NewObject<UInstancedStaticMeshComponent>(this, ComponentName);
	Pool->SetupAttachment(SceneRoot);
	Pool->SetStaticMesh(Mesh);
	Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pool->SetMobility(EComponentMobility::Movable);
	Pool->RegisterComponent();
	Pool->SetVisibility(false);

	const TCHAR* TripoName = TripoModelFor(PoolKey);
	UMaterialInterface* Master = TripoName ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex")) : nullptr;
	UTexture* Skin = (Master && TripoName) ? LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/Textures/T_%s.T_%s"), TripoName, TripoName, TripoName)) : nullptr;
	if (Master && Skin)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Master, Pool);
		Material->SetTextureParameterValue(TEXT("Tex"), Skin);
		Pool->SetMaterial(0, Material);
	}
	else if (UMaterialInterface* BaseMaterial = Pool->GetMaterial(0))
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Pool);
		Pool->SetMaterial(0, Material);
	}

	Pools.Add(PoolKey, Pool);
	return Pool;
}

// Mood props that used to fall back to a plain cube now use Tripo models (skinned with M_MeshyTex: the imported glTF material renders dark on ISM).
const TCHAR* ALanCityMood::TripoModelFor(const FName MeshKey)
{
	if (MeshKey == TEXT("Cat") || MeshKey == TEXT("GiantCat"))
	{
		return TEXT("cat_walk");
	}
	if (MeshKey == TEXT("Blimp"))
	{
		return TEXT("mood_blimp");
	}
	return nullptr;
}

UStaticMesh* ALanCityMood::ResolveMesh(const FName MeshKey) const
{
	if (const TSoftObjectPtr<UStaticMesh>* SoftMesh = MeshByKey.Find(MeshKey))
	{
		if (UStaticMesh* Mesh = SoftMesh->LoadSynchronous())
		{
			return Mesh;
		}
	}

	if (const TCHAR* Tripo = TripoModelFor(MeshKey))
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/StaticMeshes/%s.%s"), Tripo, Tripo, Tripo)))
		{
			return Mesh;
		}
	}

	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

void ALanCityMood::BuildCatTransforms()
{
	if (CatTransforms.Num() == MaxCats)
	{
		return;
	}

	CatTransforms.Reset(MaxCats);
	CatScales.Init(0.0f, MaxCats);
	CatHopCooldowns.SetNum(MaxCats);
	CatHopElapsed.Init(-1.0f, MaxCats);
	CatHopDurations.SetNum(MaxCats);
	CatHopPhases.SetNum(MaxCats);
	FRandomStream MotionRandom(0xC471);

	const FVector IslandCenters[3] =
	{
		FVector(-2400.0f, 0.0f, 12.0f),
		FVector(0.0f, 0.0f, 12.0f),
		FVector(2400.0f, 0.0f, 12.0f)
	};
	TArray<FVector> RoofCats;
	if (CatAnchors.Num() == 0)
	{
		BuildRoofCatAnchors(RoofCats);
	}
	for (int32 Index = 0; Index < MaxCats; ++Index)
	{
		FVector Location;
		if (CatAnchors.IsValidIndex(Index))
		{
			Location = CatAnchors[Index];
		}
		else if (RoofCats.IsValidIndex(Index))
		{
			Location = RoofCats[Index];
		}
		else
		{
			const int32 Island = Index % 3;
			const int32 Ring = Index / 3;
			const float Angle = FMath::DegreesToRadians(36.0f * (Ring % 10) + 12.0f * Island);
			const float Radius = 700.0f + 380.0f * (Ring / 10) + static_cast<float>((Ring * 17 + Index * 11) % 120);
			Location = IslandCenters[Island] + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0f);
		}

		const FVector ToDowntown = FVector(-Location.X, -Location.Y, 0.0f);
		CatTransforms.Add(FTransform(ToDowntown.Rotation(), Location));
		CatHopCooldowns[Index] = MotionRandom.FRandRange(1.5f, 4.0f);
		CatHopDurations[Index] = MotionRandom.FRandRange(0.28f, 0.42f);
		CatHopPhases[Index] = MotionRandom.FRandRange(0.0f, UE_TWO_PI);
	}
}

// Cats live on the roofs of the diorama buildings (actors tagged DioramaGen). The old fallback ring sat at deck level, so the
// cats stood inside the street and the buildings.
void ALanCityMood::BuildRoofCatAnchors(TArray<FVector>& OutAnchors) const
{
	OutAnchors.Reset();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Flat or gabled roofs only (actor names are StaticMeshActor_N, so match the Meshy mesh): no trees, lamps, spires or the container stack.
	// Each mesh lists spots measured offline on its real roof (mesh local space, on the mesh surface), so a cat never floats at the
	// bounding box top above an antenna or spire. Generated from the UE OBJ export of each city mesh (see docs/TASKS.md).
	struct FRoofSpots { const TCHAR* Mesh; TArray<FVector> Spots; };
	static const TArray<FRoofSpots> SpotTable =
	{
		{ TEXT("city_apartment"), { FVector(14.9f, 4.2f, 78.9f), FVector(-33.8f, -14.1f, 79.0f), FVector(44.1f, -23.3f, 82.2f), FVector(-4.6f, -50.8f, 77.2f) } },
		{ TEXT("city_office1"), { FVector(-13.9f, 7.1f, 80.5f) } },
		{ TEXT("city_office2"), { FVector(-9.1f, -2.6f, 81.4f) } },
		{ TEXT("city_hq"), { FVector(-6.9f, 32.7f, 45.4f) } },
		{ TEXT("city_warehouse"), { FVector(-6.8f, 3.7f, 40.4f), FVector(61.1f, -4.6f, 38.0f), FVector(-47.6f, -4.6f, 38.2f) } },
		{ TEXT("city_shop"), { FVector(-18.8f, -47.5f, 37.1f), FVector(-58.3f, 6.7f, 41.2f), FVector(7.5f, 6.7f, 37.2f) } },
		{ TEXT("city_cafe"), { FVector(-3.5f, -5.9f, 72.0f), FVector(30.6f, -17.8f, 84.6f) } },
		{ TEXT("city_school"), { FVector(6.5f, -45.2f, 53.7f), FVector(74.3f, -35.2f, 48.2f), FVector(-47.7f, -35.2f, 48.0f) } },
		{ TEXT("city_house"), { FVector(47.5f, -18.6f, 59.4f), FVector(-6.8f, 6.3f, 47.6f) } }
	};

	struct FRoof { FVector Center; TArray<FVector> Spots; };
	TArray<FRoof> Roofs;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor) || Actor == this || !Actor->ActorHasTag(TEXT("DioramaGen")))
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*> Meshes(Actor);
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh || !Mesh->GetStaticMesh())
			{
				continue;
			}
			const FString MeshName = Mesh->GetStaticMesh()->GetName();
			const FRoofSpots* Entry = SpotTable.FindByPredicate([&MeshName](const FRoofSpots& Row) { return MeshName.Equals(Row.Mesh, ESearchCase::IgnoreCase); });
			const FBoxSphereBounds& B = Mesh->Bounds;
			const float Top = B.Origin.Z + B.BoxExtent.Z;
			if (Entry && Top > 250.0f && B.BoxExtent.X > 120.0f && B.BoxExtent.Y > 120.0f && B.BoxExtent.X < 900.0f && B.BoxExtent.Y < 900.0f)
			{
				FRoof Roof;
				Roof.Center = B.Origin;
				for (const FVector& Local : Entry->Spots)
				{
					Roof.Spots.Add(Mesh->GetComponentTransform().TransformPosition(Local));
				}
				Roofs.Add(MoveTemp(Roof));
			}
		}
	}
	if (Roofs.Num() == 0)
	{
		return;
	}

	// Stable order, nearest the street first, so the first cats spread over different buildings.
	Roofs.Sort([](const FRoof& A, const FRoof& B) { return A.Center.SizeSquared2D() < B.Center.SizeSquared2D(); });
	// Round 0 puts one cat on every building, later rounds take each building's next spot, so neighbours stay apart.
	for (int32 Round = 0; OutAnchors.Num() < MaxCats && Round < 8; ++Round)
	{
		for (const FRoof& Roof : Roofs)
		{
			if (OutAnchors.Num() < MaxCats && Roof.Spots.IsValidIndex(Round))
			{
				OutAnchors.Add(Roof.Spots[Round]);
			}
		}
	}
	// Cats beyond the measured spots fall back to the island ring in BuildCatTransforms (never two cats on one spot).
}

void ALanCityMood::UpdateCats(const int32 Count)
{
	BuildCatTransforms();
	UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("Cat"));
	if (!Pool)
	{
		return;
	}

	while (Pool->GetInstanceCount() < CatTransforms.Num())
	{
		const int32 Index = Pool->GetInstanceCount();
		Pool->AddInstance(CatTransforms[Index]);
	}

	if (Count > 0)
	{
		Pool->SetVisibility(true);
	}
}

void ALanCityMood::UpdateSigns(const bool bShowSigns, const bool bHighTrust)
{
	if (SignAnchors.Num() == 0)
	{
		return;
	}

	UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("TrustSign"));
	if (!Pool)
	{
		return;
	}

	if (Pool->GetInstanceCount() == 0)
	{
		for (const FVector& Anchor : SignAnchors)
		{
			Pool->AddInstance(FTransform(FRotator::ZeroRotator, Anchor, FVector::OneVector));
		}
	}
	Pool->SetVisibility(bShowSigns || TrustSignVisibility > CatSettledTolerance);
	SetPoolScalar(TEXT("TrustSign"), TEXT("TrustHigh"), bHighTrust ? 1.0f : 0.0f);
	SetPoolScalar(TEXT("TrustSign"), TEXT("TrustVisible"), bShowSigns ? 1.0f : 0.0f);
}

void ALanCityMood::CacheEnvironment()
{
	if (bEnvironmentSearched || !GetWorld())
	{
		return;
	}
	bEnvironmentSearched = true;

	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		FogActor = *It;
		break;
	}
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		PostProcessVolume = *It;
		break;
	}

	if (AExponentialHeightFog* Fog = FogActor.Get())
	{
		if (UExponentialHeightFogComponent* Component = Fog->GetComponent())
		{
			OriginalFogDensity = Component->FogDensity;
			OriginalFogColor = Component->FogInscatteringLuminance;
			bHasOriginalFog = true;
		}
	}
	if (APostProcessVolume* Volume = PostProcessVolume.Get())
	{
		OriginalVignette = Volume->Settings.VignetteIntensity;
		OriginalSaturation = Volume->Settings.ColorSaturation;
		bOriginalVignetteOverride = Volume->Settings.bOverride_VignetteIntensity;
		bOriginalSaturationOverride = Volume->Settings.bOverride_ColorSaturation;
		bHasOriginalPostProcess = true;
	}
}

void ALanCityMood::ApplyFearEnvironment(const float Blend)
{
	if (!bHasOriginalFog && !bHasOriginalPostProcess)
	{
		return;
	}

	if (Blend <= CatSettledTolerance)
	{
		RestoreEnvironment();
		return;
	}

	if (AExponentialHeightFog* Fog = FogActor.Get())
	{
		if (UExponentialHeightFogComponent* Component = Fog->GetComponent())
		{
			Component->SetFogDensity(FMath::Lerp(OriginalFogDensity, TargetFogDensity, Blend));
			Component->SetFogInscatteringColor(FLinearColor(
				FMath::Lerp(OriginalFogColor.R, TargetFearColor.R, Blend),
				FMath::Lerp(OriginalFogColor.G, TargetFearColor.G, Blend),
				FMath::Lerp(OriginalFogColor.B, TargetFearColor.B, Blend),
				OriginalFogColor.A));
		}
	}
	if (APostProcessVolume* Volume = PostProcessVolume.Get())
	{
		Volume->Settings.bOverride_VignetteIntensity = true;
		Volume->Settings.VignetteIntensity = FMath::Lerp(OriginalVignette, TargetFearVignette, Blend);
		Volume->Settings.bOverride_ColorSaturation = true;
		Volume->Settings.ColorSaturation = FVector4(
			FMath::Lerp(OriginalSaturation.X, TargetFearSaturation, Blend),
			FMath::Lerp(OriginalSaturation.Y, TargetFearSaturation, Blend),
			FMath::Lerp(OriginalSaturation.Z, TargetFearSaturation, Blend),
			OriginalSaturation.W);
	}
}

void ALanCityMood::RestoreEnvironment()
{
	if (bHasOriginalFog)
	{
		if (AExponentialHeightFog* Fog = FogActor.Get())
		{
			if (UExponentialHeightFogComponent* Component = Fog->GetComponent())
			{
				Component->SetFogDensity(OriginalFogDensity);
				Component->SetFogInscatteringColor(OriginalFogColor);
			}
		}
	}
	if (bHasOriginalPostProcess)
	{
		if (APostProcessVolume* Volume = PostProcessVolume.Get())
		{
			Volume->Settings.VignetteIntensity = OriginalVignette;
			Volume->Settings.bOverride_VignetteIntensity = bOriginalVignetteOverride;
			Volume->Settings.ColorSaturation = OriginalSaturation;
			Volume->Settings.bOverride_ColorSaturation = bOriginalSaturationOverride;
		}
	}
}

void ALanCityMood::UpdateAnimatedPools(const float DeltaSeconds)
{
	const bool bReduceMotion = LanMotion::ReduceMotion();
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(TEXT("Cat")))
	{
		UInstancedStaticMeshComponent* Pool = Existing->Get();
		bool bAnyCatVisible = false;
		// The Tripo cat is not centred on its feet and has no fixed size: lift it onto the surface and give it a known length.
		float CatNormalize = 1.0f;
		float CatPivotLift = 0.0f;
		if (const UStaticMesh* CatMesh = Pool->GetStaticMesh())
		{
			const FBoxSphereBounds MeshBounds = CatMesh->GetBounds();
			const float CatLength = FMath::Max(MeshBounds.BoxExtent.X, MeshBounds.BoxExtent.Y) * 2.0f;
			CatNormalize = CatLength > 1.0f ? BaseCatLength / CatLength : 1.0f;
			CatPivotLift = MeshBounds.BoxExtent.Z - MeshBounds.Origin.Z;
		}
		for (int32 Index = 0; Index < CatScales.Num(); ++Index)
		{
			const float Target = Index < TargetCatCount ? TargetCatScale : 0.0f;
			CatScales[Index] = FMath::FInterpTo(CatScales[Index], Target, DeltaSeconds, MoodInterpSpeed);
			if (CatScales[Index] > CatSettledTolerance)
			{
				bAnyCatVisible = true;
			}
			if (bReduceMotion)
			{
				CatHopElapsed[Index] = -1.0f;
			}
			else if (Index < TargetCatCount)
			{
				if (CatHopElapsed[Index] >= 0.0f)
				{
					CatHopElapsed[Index] += DeltaSeconds;
					if (CatHopElapsed[Index] >= CatHopDurations[Index])
					{
						CatHopElapsed[Index] = -1.0f;
						CatHopCooldowns[Index] = FMath::FRandRange(1.5f, 4.0f);
					}
				}
				else
				{
					CatHopCooldowns[Index] -= DeltaSeconds;
					if (CatHopCooldowns[Index] <= 0.0f)
					{
						CatHopElapsed[Index] = 0.0f;
						CatHopDurations[Index] = FMath::FRandRange(0.28f, 0.42f);
						CatHopPhases[Index] = FMath::FRandRange(0.0f, UE_TWO_PI);
					}
				}
			}
			else
			{
				CatHopElapsed[Index] = -1.0f;
			}
			FTransform Transform = CatTransforms[Index];
			const FVector CatSize = FVector(CatScales[Index] * CatNormalize) * (bReduceMotion ? FVector::OneVector : CatHopScale(CatHopElapsed[Index], CatHopPhases[Index], CatHopDurations[Index]));
			Transform.AddToTranslation(FVector(0.0f, 0.0f, (bReduceMotion ? 0.0f : CatHopHeight(CatHopElapsed[Index], CatHopPhases[Index], CatHopDurations[Index])) + CatPivotLift * CatSize.Z));
			Transform.SetScale3D(CatSize);
			Pool->UpdateInstanceTransform(Index, Transform, false, false, true);
		}
		Pool->MarkRenderStateDirty();
		Pool->SetVisibility(bAnyCatVisible);
	}

	BlimpDriftTime += DeltaSeconds;
	GiantCatVisibility = FMath::FInterpTo(GiantCatVisibility, bTargetGiantCat ? 1.0f : 0.0f, DeltaSeconds, MoodInterpSpeed);
	BlimpVisibility = FMath::FInterpTo(BlimpVisibility, bTargetBlimp ? 1.0f : 0.0f, DeltaSeconds, MoodInterpSpeed);
	TrustSignVisibility = FMath::FInterpTo(TrustSignVisibility, bAppliedTrustSigns ? 1.0f : 0.0f, DeltaSeconds, MoodInterpSpeed);

	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(TEXT("GiantCat")))
	{
		if (UInstancedStaticMeshComponent* Pool = Existing->Get())
		{
			if (Pool->GetInstanceCount() > 0)
			{
				Pool->UpdateInstanceTransform(0, FTransform(FRotator::ZeroRotator, GiantCatLocation, GiantCatScale * GiantCatVisibility), false, true, true);
			}
			Pool->SetVisibility(GiantCatVisibility > CatSettledTolerance);
		}
	}
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(TEXT("Blimp")))
	{
		if (UInstancedStaticMeshComponent* Pool = Existing->Get())
		{
			if (Pool->GetInstanceCount() > 0)
			{
				FVector Location = BlimpLocation;
				if (bTargetBlimpDrift && BlimpVisibility > CatSettledTolerance)
				{
					Location += FVector(FMath::Sin(BlimpDriftTime * 0.20f) * 700.0f, FMath::Cos(BlimpDriftTime * 0.17f) * 400.0f, FMath::Sin(BlimpDriftTime * 0.35f) * 80.0f);
				}
				Pool->UpdateInstanceTransform(0, FTransform(FRotator::ZeroRotator, Location, FVector(BlimpVisibility * BlimpBaseScale)), false, true, true);
			}
			Pool->SetVisibility(BlimpVisibility > CatSettledTolerance);
		}
	}
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(TEXT("TrustSign")))
	{
		if (UInstancedStaticMeshComponent* Pool = Existing->Get())
		{
			SetPoolScalar(TEXT("TrustSign"), TEXT("TrustVisible"), TrustSignVisibility);
			Pool->SetVisibility(TrustSignVisibility > CatSettledTolerance);
		}
	}
}

void ALanCityMood::SetPoolScalar(const FName PoolKey, const FName Parameter, const float Value)
{
	if (const TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(PoolKey))
	{
		if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>((*Existing)->GetMaterial(0)))
		{
			Material->SetScalarParameterValue(Parameter, Value);
		}
	}
}

void ALanCityMood::ScanAmbientMotionActors()
{
	if (bAmbientScanned)
	{
		return;
	}
	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == this
			|| (!Actor->ActorHasTag(TEXT("Sway")) && !Actor->ActorHasTag(TEXT("Bob")) && !Actor->ActorHasTag(TEXT("Spin")))
			|| !Actor->FindComponentByClass<UStaticMeshComponent>())
		{
			continue;
		}

		ULanAmbientMotion* Motion = Actor->FindComponentByClass<ULanAmbientMotion>();
		if (!Motion)
		{
			Motion = NewObject<ULanAmbientMotion>(Actor, TEXT("LanAmbientMotion"));
			Motion->RegisterComponent();
		}
		Motion->InitializeMotion();
		AmbientMotions.AddUnique(Motion);
	}
	bAmbientScanned = true;
}
