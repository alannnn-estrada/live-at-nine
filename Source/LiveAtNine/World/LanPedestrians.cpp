#include "World/LanPedestrians.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/LanUiMotion.h"

namespace
{
	constexpr float PedestrianScale = 1.9f; // the Tripo people are 100 uu tall; the city props are scaled x2-4, so people read at ~190 uu
	FTransform PedXf(const FRotator& Rotation, const FVector& Location) { return FTransform(Rotation, Location, FVector(PedestrianScale)); }
	const FName WalkKey(TEXT("person_walk"));
	const FName PhoneKey(TEXT("person_phone"));
	const FName SitKey(TEXT("person_sit"));
	constexpr int32 MaxPeople = 60;
	constexpr float PedestrianDeckZ = 16.0f;

	TArray<FVector> MakeRoute(const TArray<FVector>& Points)
	{
		TArray<FVector> Route = Points;
		return Route;
	}
}

ULanPedestriansComponent::ULanPedestriansComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void ULanPedestriansComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildPeople();
}

UStaticMesh* ULanPedestriansComponent::ResolveMesh(const FName MeshKey) const
{
	const FString Key = MeshKey.ToString();
	const FString TripoPath = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/StaticMeshes/%s.%s"), *Key, *Key, *Key);
	if (UStaticMesh* TripoMesh = LoadObject<UStaticMesh>(nullptr, *TripoPath))
	{
		return TripoMesh;
	}
	if (const TSoftObjectPtr<UStaticMesh>* SoftMesh = MeshByKey.Find(MeshKey))
	{
		if (UStaticMesh* Mesh = SoftMesh->LoadSynchronous())
		{
			return Mesh;
		}
	}
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

UInstancedStaticMeshComponent* ULanPedestriansComponent::EnsurePool(const FName PoolKey)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(PoolKey))
	{
		return Existing->Get();
	}

	UStaticMesh* Mesh = ResolveMesh(PoolKey);
	if (!Mesh || !GetOwner() || !GetOwner()->GetRootComponent())
	{
		return nullptr;
	}

	const FName ComponentName = *FString::Printf(TEXT("PedestrianPool_%s"), *PoolKey.ToString());
	UInstancedStaticMeshComponent* Pool = NewObject<UInstancedStaticMeshComponent>(GetOwner(), ComponentName);
	Pool->SetStaticMesh(Mesh);
	Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pool->SetMobility(EComponentMobility::Movable);
	Pool->RegisterComponent();
	Pool->AttachToComponent(GetOwner()->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	ApplyPaletteTint(Pool, PoolKey);
	Pool->SetVisibility(true);
	Pools.Add(PoolKey, Pool);
	return Pool;
}

void ULanPedestriansComponent::ApplyPaletteTint(UInstancedStaticMeshComponent* Pool, const FName PoolKey) const
{
	if (!Pool || !Pool->GetStaticMesh())
	{
		return;
	}

	// The imported glTF material has no "used with instanced meshes" flag (renders dark): re-skin with M_MeshyTex and the mesh's own colour texture.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"));
	UMaterialInterface* Source = Pool->GetStaticMesh()->GetMaterial(0);
	if (!Base || !Source)
	{
		return;
	}
	TArray<UTexture*> Textures;
	Source->GetUsedTextures(Textures, EMaterialQualityLevel::Num, true, ERHIFeatureLevel::Num, true);
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, Pool);
	if (Textures.Num() > 0)
	{
		Material->SetTextureParameterValue(TEXT("Tex"), Textures[0]);
	}
	Pool->SetMaterial(0, Material);
}
void ULanPedestriansComponent::AddWalker(const FName PoolKey, const TArray<FVector>& Route, const float Speed, const float Phase, const bool bReverse)
{
	if (People.Num() >= MaxPeople || Route.Num() < 2)
	{
		return;
	}
	UInstancedStaticMeshComponent* Pool = EnsurePool(PoolKey);
	if (!Pool)
	{
		return;
	}

	FPedestrian Person;
	Person.PoolKey = PoolKey;
	Person.PoolIndex = Pool->AddInstance(PedXf(FRotator::ZeroRotator, Route[bReverse ? Route.Num() - 1 : 0]));
	Person.Route = Route;
	Person.Direction = bReverse ? -1 : 1;
	Person.Segment = bReverse ? Route.Num() - 1 : 0;
	Person.Speed = FMath::Clamp(Speed, 60.0f, 120.0f);
	Person.Phase = Phase;
	const FBoxSphereBounds MeshBounds = Pool->GetStaticMesh()->GetBounds();
	Person.GroundLift = FMath::Max(MeshBounds.BoxExtent.Z - MeshBounds.Origin.Z, 0.0f) * PedestrianScale;
	Person.bWalking = true;
	Person.Yaw = (Route[(Person.Segment + (bReverse ? -1 : 1) + Route.Num()) % Route.Num()] - Route[Person.Segment]).Rotation().Yaw;
	Pool->UpdateInstanceTransform(Person.PoolIndex,
		PedXf(FRotator(0.0f, Person.Yaw, 0.0f), Route[Person.Segment] + FVector(0.0f, 0.0f, Person.GroundLift)), false, false, true);
	People.Add(MoveTemp(Person));
}

void ULanPedestriansComponent::AddIdlePerson(const FName PoolKey, const FVector& Location, const float Yaw, const float Phase)
{
	if (People.Num() >= MaxPeople)
	{
		return;
	}
	UInstancedStaticMeshComponent* Pool = EnsurePool(PoolKey);
	if (!Pool)
	{
		return;
	}

	FPedestrian Person;
	Person.PoolKey = PoolKey;
	Person.PoolIndex = Pool->AddInstance(PedXf(FRotator(0.0f, Yaw, 0.0f), Location));
	Person.IdleLocation = Location;
	Person.Yaw = Yaw;
	Person.Phase = Phase;
	const FBoxSphereBounds MeshBounds = Pool->GetStaticMesh()->GetBounds();
	Person.GroundLift = FMath::Max(MeshBounds.BoxExtent.Z - MeshBounds.Origin.Z, 0.0f) * PedestrianScale;
	Pool->UpdateInstanceTransform(Person.PoolIndex,
		PedXf(FRotator(0.0f, Yaw, 0.0f), Location + FVector(0.0f, 0.0f, Person.GroundLift)), false, false, true);
	People.Add(MoveTemp(Person));
}

void ULanPedestriansComponent::BuildPeople()
{
	if (bBuilt || !GetWorld())
	{
		return;
	}
	bBuilt = true;

	const TArray<FVector> AvenueRoute = MakeRoute({
		FVector(-4200.0f, -190.0f, PedestrianDeckZ), FVector(4200.0f, -190.0f, PedestrianDeckZ),
		FVector(4200.0f, 190.0f, PedestrianDeckZ), FVector(-4200.0f, 190.0f, PedestrianDeckZ) });
	const TArray<FVector> WestCrossRoute = MakeRoute({
		FVector(-1690.0f, -1450.0f, PedestrianDeckZ), FVector(-1690.0f, 1450.0f, PedestrianDeckZ),
		FVector(-1310.0f, 1450.0f, PedestrianDeckZ), FVector(-1310.0f, -1450.0f, PedestrianDeckZ) });
	const TArray<FVector> EastCrossRoute = MakeRoute({
		FVector(1310.0f, -1450.0f, PedestrianDeckZ), FVector(1310.0f, 1450.0f, PedestrianDeckZ),
		FVector(1690.0f, 1450.0f, PedestrianDeckZ), FVector(1690.0f, -1450.0f, PedestrianDeckZ) });

	const int32 SafeWalkerCount = FMath::Clamp(WalkerCount, 0, 56);
	for (int32 Index = 0; Index < SafeWalkerCount; ++Index)
	{
		const TArray<FVector>& Route = Index % 3 == 0 ? AvenueRoute : (Index % 3 == 1 ? WestCrossRoute : EastCrossRoute);
		AddWalker(Index % 4 == 0 ? PhoneKey : WalkKey, Route, 60.0f + 60.0f * ((Index * 37) % 100) / 99.0f,
			Index * 0.73f, (Index & 1) != 0);
	}

	for (TActorIterator<AActor> It(GetWorld()); It && People.Num() < MaxPeople; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == GetOwner() || !Actor->GetName().Contains(TEXT("Bench"), ESearchCase::IgnoreCase))
		{
			continue;
		}
		const FBox Bounds = Actor->GetComponentsBoundingBox(true);
		AddIdlePerson(SitKey, Actor->GetActorLocation() + FVector(0.0f, 42.0f, Bounds.Max.Z - Actor->GetActorLocation().Z),
			Actor->GetActorRotation().Yaw + 180.0f, People.Num() * 0.41f);
	}

	for (TActorIterator<AActor> It(GetWorld()); It && People.Num() < MaxPeople; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == GetOwner() || !Actor->GetName().Contains(TEXT("Fountain"), ESearchCase::IgnoreCase))
		{
			continue;
		}
		const FVector Centre = Actor->GetActorLocation();
		for (int32 Index = 0; Index < FMath::Clamp(PlazaCount, 0, 8) && People.Num() < MaxPeople; ++Index)
		{
			const float Angle = static_cast<float>(Index) / FMath::Max(PlazaCount, 1) * UE_TWO_PI;
			AddIdlePerson(WalkKey, Centre + FVector(FMath::Cos(Angle) * 150.0f, FMath::Sin(Angle) * 150.0f, PedestrianDeckZ),
				FMath::RadiansToDegrees(Angle) + 180.0f, People.Num() * 0.61f);
		}
	}

	SetComponentTickEnabled(People.Num() > 0);
}

void ULanPedestriansComponent::UpdateWalker(FPedestrian& Person, const float DeltaTime)
{
	TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(Person.PoolKey);
	UInstancedStaticMeshComponent* Pool = Existing ? Existing->Get() : nullptr;
	if (!Pool || Person.PoolIndex == INDEX_NONE || Person.Route.Num() < 2)
	{
		return;
	}

	const int32 Direction = Person.Direction;
	float Remaining = FMath::Abs(Person.Speed) * DeltaTime;
	int32 Guard = 0;
	while (Remaining > 0.0f && Guard++ < Person.Route.Num() + 1)
	{
		const int32 NextSegment = (Person.Segment + Direction + Person.Route.Num()) % Person.Route.Num();
		const FVector Start = Person.Route[Person.Segment];
		const FVector End = Person.Route[NextSegment];
		const float SegmentLength = FMath::Max(FVector::Dist(Start, End), 1.0f);
		const float Available = (1.0f - Person.SegmentAlpha) * SegmentLength;
		if (Remaining < Available)
		{
			Person.SegmentAlpha += Remaining / SegmentLength;
			Remaining = 0.0f;
		}
		else
		{
			Remaining -= Available;
			Person.Segment = NextSegment;
			Person.SegmentAlpha = 0.0f;
		}
	}

	const int32 NextSegment = (Person.Segment + Direction + Person.Route.Num()) % Person.Route.Num();
	const FVector Start = Person.Route[Person.Segment];
	const FVector End = Person.Route[NextSegment];
	const FVector Location = FMath::Lerp(Start, End, Person.SegmentAlpha);
	Person.Yaw = (End - Start).Rotation().Yaw;
	const float Bob = LanMotion::ReduceMotion() ? 0.0f : FMath::Sin(Elapsed * UE_TWO_PI * 2.0f + Person.Phase) * 6.0f;
	const float Sway = LanMotion::ReduceMotion() ? 0.0f : FMath::Sin(Elapsed * UE_TWO_PI * 0.75f + Person.Phase) * 4.0f;
	Pool->UpdateInstanceTransform(Person.PoolIndex,
		PedXf(FRotator(0.0f, Person.Yaw + Sway, 0.0f), Location + FVector(0.0f, 0.0f, Person.GroundLift + Bob)), false, false, true);
}

void ULanPedestriansComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (LanMotion::ReduceMotion())
	{
		return;
	}

	Elapsed += DeltaTime;
	for (FPedestrian& Person : People)
	{
		if (Person.bWalking)
		{
			UpdateWalker(Person, DeltaTime);
		}
		else if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(Person.PoolKey))
		{
			UInstancedStaticMeshComponent* Pool = Existing->Get();
			if (!Pool)
			{
				continue;
			}
			const float Sway = FMath::Sin(Elapsed * UE_TWO_PI * 0.35f + Person.Phase) * 3.0f;
			Pool->UpdateInstanceTransform(Person.PoolIndex,
				PedXf(FRotator(0.0f, Person.Yaw + Sway, 0.0f), Person.IdleLocation + FVector(0.0f, 0.0f, Person.GroundLift)), false, false, true);
		}
	}
	for (TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : Pools)
	{
		if (Pair.Value)
		{
			Pair.Value->MarkRenderStateDirty();
		}
	}
}
