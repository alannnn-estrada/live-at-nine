#include "World/LanCityMood.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

ALanCityMood::ALanCityMood()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	RoofAnchors.Add(FVector(-900.0f, 0.0f, 180.0f));
	RoofAnchors.Add(FVector(-450.0f, 120.0f, 220.0f));
	RoofAnchors.Add(FVector(0.0f, -80.0f, 200.0f));
	RoofAnchors.Add(FVector(450.0f, 100.0f, 220.0f));
	RoofAnchors.Add(FVector(900.0f, -40.0f, 180.0f));
	SignAnchors.Add(FVector(-300.0f, 0.0f, 120.0f));
	SignAnchors.Add(FVector(300.0f, 0.0f, 120.0f));
}

int32 ALanCityMood::CatsOnRoofs(const FLanStats& Stats)
{
	return FMath::Max(0, FMath::FloorToInt(FMath::Max(Stats.Catness, 0.0f) / 10.0f));
}

bool ALanCityMood::ShowGiantCat(const FLanStats& Stats)
{
	return Stats.Catness >= 80.0f;
}

float ALanCityMood::FearTint(const FLanStats& Stats)
{
	return FMath::Clamp((Stats.Fear - 60.0f) / 40.0f, 0.0f, 1.0f);
}

bool ALanCityMood::ShowBlimp(const FLanStats& Stats)
{
	return Stats.Buzz >= 70.0f;
}

bool ALanCityMood::TrustSigns(const FLanStats& Stats)
{
	return Stats.Trust > 30.0f;
}

void ALanCityMood::Apply(const FLanStats& Stats)
{
	const int32 CatCount = CatsOnRoofs(Stats);
	const bool bGiantCat = ShowGiantCat(Stats);
	const bool bBlimp = ShowBlimp(Stats);
	const bool bHighTrust = TrustSigns(Stats);

	if (!bHasApplied || CatCount != AppliedCats)
	{
		UpdateCats(CatCount);
		AppliedCats = CatCount;
	}
	if (!bHasApplied || bGiantCat != bAppliedGiantCat)
	{
		SetPoolEnabled(TEXT("GiantCat"), bGiantCat);
		bAppliedGiantCat = bGiantCat;
	}
	if (!bHasApplied || bBlimp != bAppliedBlimp)
	{
		SetPoolEnabled(TEXT("Blimp"), bBlimp);
		bAppliedBlimp = bBlimp;
	}
	if (!bHasApplied || bHighTrust != bAppliedTrustSigns)
	{
		UpdateSigns(bHighTrust);
		bAppliedTrustSigns = bHighTrust;
	}

	const float NewFearTint = FearTint(Stats);
	if (!bHasApplied || !FMath::IsNearlyEqual(CurrentFearTint, NewFearTint))
	{
		CurrentFearTint = NewFearTint;
		UpdateFearLayer(CurrentFearTint);
	}

	bHasApplied = true;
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

	if (UMaterialInterface* BaseMaterial = Pool->GetMaterial(0))
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Pool);
		Pool->SetMaterial(0, Material);
	}

	Pools.Add(PoolKey, Pool);
	return Pool;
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

	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

void ALanCityMood::UpdateCats(const int32 Count)
{
	if (Count <= 0 || RoofAnchors.Num() == 0)
	{
		SetPoolEnabled(TEXT("Cat"), false);
		return;
	}

	UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("Cat"));
	if (!Pool)
	{
		return;
	}

	Pool->ClearInstances();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector& Anchor = RoofAnchors[Index % RoofAnchors.Num()];
		Pool->AddInstance(FTransform(FRotator::ZeroRotator, Anchor));
	}
	Pool->SetVisibility(true);
}

void ALanCityMood::UpdateSigns(const bool bHighTrust)
{
	if (SignAnchors.Num() == 0)
	{
		SetPoolEnabled(TEXT("TrustSign"), false);
		return;
	}

	UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("TrustSign"));
	if (!Pool)
	{
		return;
	}

	Pool->ClearInstances();
	for (const FVector& Anchor : SignAnchors)
	{
		Pool->AddInstance(FTransform(FRotator::ZeroRotator, Anchor));
	}
	Pool->SetVisibility(true);
	SetPoolScalar(TEXT("TrustSign"), TEXT("TrustHigh"), bHighTrust ? 1.0f : 0.0f);
}

void ALanCityMood::UpdateFearLayer(const float Amount)
{
	if (!MeshByKey.Contains(TEXT("FearLayer")))
	{
		return;
	}

	if (Amount <= 0.0f)
	{
		SetPoolEnabled(TEXT("FearLayer"), false);
		return;
	}

	UInstancedStaticMeshComponent* Pool = EnsurePool(TEXT("FearLayer"));
	if (!Pool)
	{
		return;
	}

	if (Pool->GetInstanceCount() == 0)
	{
		Pool->AddInstance(FTransform(FRotator::ZeroRotator, FearLayerLocation));
	}
	Pool->SetVisibility(true);
	SetPoolScalar(TEXT("FearLayer"), TEXT("FearAmount"), Amount);
}

void ALanCityMood::SetPoolEnabled(const FName PoolKey, const bool bEnabled)
{
	if (!bEnabled)
	{
		if (const TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(PoolKey))
		{
			if (*Existing)
			{
				(*Existing)->SetVisibility(false);
			}
		}
		return;
	}

	if (UInstancedStaticMeshComponent* Pool = EnsurePool(PoolKey))
	{
		if (Pool->GetInstanceCount() == 0)
		{
		Pool->AddInstance(FTransform(FRotator::ZeroRotator, PoolKey == FName(TEXT("GiantCat")) ? GiantCatLocation : BlimpLocation));
		}
		Pool->SetVisibility(true);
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
