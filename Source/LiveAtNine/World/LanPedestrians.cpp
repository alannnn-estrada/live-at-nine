#include "World/LanPedestrians.h"

#include "Animation/AnimSequence.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Math/BoxSphereBounds.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/SoftObjectPath.h"
#include "UI/LanUiMotion.h"
#include "World/LanHotspot.h"

namespace
{
	constexpr int32 MaxPeople = 80;
#if PLATFORM_ANDROID
	constexpr int32 MaxSkeletalWalkers = 20;
#else
	constexpr int32 MaxSkeletalWalkers = 24;
#endif
	constexpr float PedestrianDeckZ = 16.0f;
	constexpr float WalkerClearance = 14.0f; // was 32: a smaller body means fewer detours on the sidewalk
	constexpr float AdultHeight = 190.0f;
	constexpr float WalkerReferenceSpeed = 120.0f;
	constexpr float SkeletalFacingYawOffset = 90.0f;
	constexpr float WalkerVisibilityDistance = 6000.0f;
	const FName WalkKey(TEXT("person_walk"));
	const FName PhoneKey(TEXT("person_phone"));
	const FName SitKey(TEXT("person_sit"));

	const FName WalkerModels[] =
	{
		FName(TEXT("person_walk")), FName(TEXT("person_phone")), FName(TEXT("pw_woman_dress")),
		FName(TEXT("pw_man_suit")), FName(TEXT("pw_kid")), FName(TEXT("pw_elder")),
		FName(TEXT("pw_jogger")), FName(TEXT("pw_woman_bags")), FName(TEXT("pw_teen")),
		FName(TEXT("pw_courier"))
	};

	float ModelHeight(const FName Key)
	{
		if (Key == FName(TEXT("pw_kid"))) return AdultHeight * 0.70f;
		if (Key == FName(TEXT("pw_elder"))) return AdultHeight * 0.92f;
		return AdultHeight;
	}

	float ModelSpeed(const FName Key)
	{
		if (Key == FName(TEXT("pw_jogger"))) return 165.0f;
		if (Key == FName(TEXT("pw_courier"))) return 145.0f;
		if (Key == FName(TEXT("pw_elder"))) return 48.0f;
		if (Key == FName(TEXT("pw_kid"))) return 82.0f;
		if (Key == PhoneKey) return 55.0f;
		return 86.0f;
	}

	float ModelWalkHz(const FName Key)
	{
		if (Key == FName(TEXT("pw_jogger"))) return 2.8f;
		if (Key == FName(TEXT("pw_kid"))) return 2.5f;
		if (Key == FName(TEXT("pw_elder"))) return 1.7f;
		return 2.2f;
	}

	float ModelBounce(const FName Key)
	{
		if (Key == FName(TEXT("pw_jogger"))) return 8.0f;
		if (Key == FName(TEXT("pw_kid"))) return 9.0f;
		if (Key == FName(TEXT("pw_elder"))) return 3.0f;
		return 5.0f;
	}

	FVector RouteOffset(const FVector& Point, const float LaneOffset)
	{
		if (LaneOffset <= 0.0f)
		{
			return Point;
		}

		FVector Offset = Point;
		if (FMath::Abs(Point.Y) < 600.0f)
		{
			Offset.Y += (Point.Y < 0.0f ? -1.0f : 1.0f) * LaneOffset;
		}
		else if (FMath::Abs(Point.Y) > 1000.0f)
		{
			Offset.Y -= FMath::Sign(Point.Y) * LaneOffset * 0.55f;
			const float StreetX = Point.X < 0.0f ? -1500.0f : 1500.0f;
			Offset.X += (Point.X < StreetX ? -1.0f : 1.0f) * LaneOffset;
		}
		return Offset;
	}

	FName SkeletalKeyForWalker(const FName PoolKey)
	{
		if (PoolKey == FName(TEXT("pw_woman_dress"))) return FName(TEXT("rg_woman_dress"));
		if (PoolKey == FName(TEXT("pw_kid")) || PoolKey == FName(TEXT("pw_teen"))) return FName(TEXT("rg_kid"));
		if (PoolKey == FName(TEXT("pw_elder"))) return FName(TEXT("rg_elder"));
		if (PoolKey == FName(TEXT("pw_jogger"))) return FName(TEXT("rg_jogger"));
		if (PoolKey == FName(TEXT("pw_woman_bags"))) return FName(TEXT("rg_woman_bags"));
		if (PoolKey == FName(TEXT("pw_courier"))) return FName(TEXT("rg_courier"));
		return FName(TEXT("rg_man"));
	}

	USkeletalMesh* ResolveWalkerMesh(const FName MeshKey)
	{
		const FString Key = MeshKey.ToString();
		const FString Path = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s_walk/SkeletalMeshes/%s_walk.%s_walk"), *Key, *Key, *Key);
		TSoftObjectPtr<USkeletalMesh> SoftMesh{ FSoftObjectPath(Path) };
		return SoftMesh.LoadSynchronous();
	}

	UAnimSequence* ResolveWalkerAnimation(const FName MeshKey)
	{
		const FString Key = MeshKey.ToString();
		const FString Path = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s_walk/SkeletalMeshes/%s_walk_Anim.%s_walk_Anim"), *Key, *Key, *Key);
		TSoftObjectPtr<UAnimSequence> SoftAnimation{ FSoftObjectPath(Path) };
		return SoftAnimation.LoadSynchronous();
	}

	void ApplyWalkerMaterial(USkeletalMeshComponent* Walker, const FName MeshKey)
	{
		if (!Walker || !Walker->GetSkeletalMeshAsset())
		{
			return;
		}

		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"));
		if (!Base)
		{
			return;
		}

		const FString Key = MeshKey.ToString();
		const FString TexturePath = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s_walk/Textures/T_%s_walk.T_%s_walk"), *Key, *Key, *Key);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, Walker);
		if (UTexture* Texture = LoadObject<UTexture>(nullptr, *TexturePath))
		{
			Material->SetTextureParameterValue(TEXT("Tex"), Texture);
		}
		Walker->SetMaterial(0, Material);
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
	BuildObstacles();
	BuildPeople();
}

UStaticMesh* ULanPedestriansComponent::ResolveMesh(const FName MeshKey) const
{
	if (const TSoftObjectPtr<UStaticMesh>* Override = MeshByKey.Find(MeshKey))
	{
		return Override->LoadSynchronous();
	}

	const FString Key = MeshKey.ToString();
	const FString Path = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/StaticMeshes/%s.%s"), *Key, *Key, *Key);
	TSoftObjectPtr<UStaticMesh> SoftMesh{ FSoftObjectPath(Path) };
	return SoftMesh.LoadSynchronous();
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
	ApplyMeshyMaterial(Pool, PoolKey);
	Pools.Add(PoolKey, Pool);
	return Pool;
}

void ULanPedestriansComponent::ApplyMeshyMaterial(UInstancedStaticMeshComponent* Pool, const FName PoolKey) const
{
	if (!Pool || !Pool->GetStaticMesh())
	{
		return;
	}

	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"));
	if (!Base)
	{
		return;
	}

	UTexture* Texture = nullptr;
	const FString Key = PoolKey.ToString();
	const FString TexturePath = FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/Textures/T_%s.T_%s"), *Key, *Key, *Key);
	Texture = LoadObject<UTexture>(nullptr, *TexturePath);
	if (!Texture)
	{
		if (UMaterialInterface* Source = Pool->GetStaticMesh()->GetMaterial(0))
		{
			TArray<UTexture*> Textures;
			Source->GetUsedTextures(Textures, EMaterialQualityLevel::Num, true, ERHIFeatureLevel::Num, true);
			Texture = Textures.Num() > 0 ? Textures[0] : nullptr;
		}
	}

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, Pool);
	if (Texture)
	{
		Material->SetTextureParameterValue(TEXT("Tex"), Texture);
	}
	Pool->SetMaterial(0, Material);
}

void ULanPedestriansComponent::BuildObstacles()
{
	Obstacles.Reset();
	SolidObstacles.Reset();
	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		// The cream hotspot discs are only markers: people walk through them. Everything else is solid.
		if (!Actor || Actor == GetOwner() || Actor->IsA<ALanHotspot>())
		{
			continue;
		}

		TInlineComponentArray<UStaticMeshComponent*> MeshComponents;
		Actor->GetComponents(MeshComponents);
		for (UStaticMeshComponent* Component : MeshComponents)
		{
			if (!Component || !Component->GetStaticMesh())
			{
				continue;
			}
			const FBoxSphereBounds Bounds = Component->Bounds;
			if (Bounds.BoxExtent.X > 1000.0f || Bounds.BoxExtent.Y > 1000.0f
				|| FMath::Abs(Bounds.Origin.X) > 4330.0f || FMath::Abs(Bounds.Origin.Y) > 1650.0f)
			{
				continue;
			}
			// Road paint, crosswalk stripes, curbs and paving plates are flat: people and cars walk over them. Without this
			// every dash of the centre line was an obstacle, so walkers swerved around paint and traffic found no free lane.
			if (Bounds.Origin.Z + Bounds.BoxExtent.Z < 45.0f)
			{
				continue;
			}
			// One bounding circle of the larger half-extent swallowed the whole sidewalk in front of a long building and made people loop
			// round blocks (the "walking in circles" report). Fill the footprint with a row of circles of the SHORT half-extent instead.
			// Clearance for the walker itself is added by the callers.
			const float HalfX = static_cast<float>(Bounds.BoxExtent.X);
			const float HalfY = static_cast<float>(Bounds.BoxExtent.Y);
			// Trees: the bounds are the canopy (radius ~160 uu), but people walk under it. Only the trunk is an obstacle; the canopy made walkers
			// swing 100 uu round every tree ("zig-zag").
			const bool bTree = Component->GetStaticMesh()->GetName().Contains(TEXT("tree"));
			const float Short = bTree ? 0.0f : FMath::Min(HalfX, HalfY);
			const float Long = bTree ? 0.0f : FMath::Max(HalfX, HalfY);
			const float Radius = bTree ? 26.0f : Short * 0.9f + 8.0f;
			const int32 Circles = FMath::Clamp(FMath::CeilToInt((Long - Short) / FMath::Max(Radius, 1.0f)) + 1, 1, 8);
			const bool bAlongX = HalfX >= HalfY;
			const bool bSolid = !bTree && Long >= 100.0f; // a building-sized footprint; trees (trunk only), lamps and bins are smaller
#if !UE_BUILD_SHIPPING
			if (bSolid && FMath::Abs(Bounds.Origin.Y) < 450.0f && FParse::Param(FCommandLine::Get(), TEXT("LanWalkObstacles")))
			{
				UE_LOG(LogTemp, Warning, TEXT("WalkSolid actor=%s mesh=%s at=(%.0f,%.0f,%.0f) half=(%.0f,%.0f,%.0f)"), *Actor->GetName(),
					*Component->GetStaticMesh()->GetName(), Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z, Bounds.BoxExtent.X, Bounds.BoxExtent.Y, Bounds.BoxExtent.Z);
			}
#endif
			for (int32 Index = 0; Index < Circles; ++Index)
			{
				const float Along = Circles > 1 ? FMath::Lerp(-(Long - Short), Long - Short, static_cast<float>(Index) / (Circles - 1)) : 0.0f;
				const LanWorldMotion::FLanObstacleCircle Circle{ FVector2D(Bounds.Origin.X + (bAlongX ? Along : 0.0f), Bounds.Origin.Y + (bAlongX ? 0.0f : Along)), Radius };
				Obstacles.Add(Circle);
				if (bSolid)
				{
					SolidObstacles.Add(Circle);
				}
			}
		}
	}
	StaticObstacleCount = Obstacles.Num();
	StaticSolidCount = SolidObstacles.Num();
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("LanWalkObstacles")))
	{
		UE_LOG(LogTemp, Warning, TEXT("WalkObstacles total=%d (listing |y|<420)"), Obstacles.Num());
		for (const LanWorldMotion::FLanObstacleCircle& Circle : Obstacles)
		{
			if (FMath::Abs(Circle.Center.Y) < 420.0f)
			{
				UE_LOG(LogTemp, Warning, TEXT("WalkObstacle x=%.0f y=%.0f r=%.0f"), Circle.Center.X, Circle.Center.Y, Circle.Radius);
			}
		}
	}
#endif
}

bool ULanPedestriansComponent::IsPropLocationClear(const FVector& Location, const float Radius) const
{
	return LanWorldMotion::IsObstaclePositionClear(FVector2D(Location.X, Location.Y), Radius, Obstacles);
}

void ULanPedestriansComponent::SetBlockers(const TArray<FVector2D>& Centers, const float Radius)
{
	Obstacles.SetNum(StaticObstacleCount);
	SolidObstacles.SetNum(StaticSolidCount);
	if (!FMath::IsFinite(Radius) || Radius <= 0.0f)
	{
		return;
	}

	for (const FVector2D& Center : Centers)
	{
		if (FMath::IsFinite(Center.X) && FMath::IsFinite(Center.Y))
		{
			Obstacles.Add({ Center, Radius });
			SolidObstacles.Add({ Center, Radius });
		}
	}

	for (FPedestrian& Person : People)
	{
		const FVector2D SafeLocation = LanWorldMotion::PushOutOfObstacles(
			FVector2D(Person.CurrentLocation.X, Person.CurrentLocation.Y), WalkerClearance, SolidObstacles);
		Person.CurrentLocation.X = SafeLocation.X;
		Person.CurrentLocation.Y = SafeLocation.Y;
		if (!Person.bWalking)
		{
			Person.IdleLocation.X = SafeLocation.X;
			Person.IdleLocation.Y = SafeLocation.Y;
		}
		ReanchorToRoute(Person);
	}
}

void ULanPedestriansComponent::ClearBlockers()
{
	Obstacles.SetNum(StaticObstacleCount);
	SolidObstacles.SetNum(StaticSolidCount);
}

ULanPedestriansComponent* ULanPedestriansComponent::Find(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AActor> It(const_cast<UWorld*>(World)); It; ++It)
	{
		if (AActor* Actor = *It)
		{
			if (ULanPedestriansComponent* Component = Actor->FindComponentByClass<ULanPedestriansComponent>())
			{
				return Component;
			}
		}
	}
	return nullptr;
}

bool ULanPedestriansComponent::ConfigureWalker(USkeletalMeshComponent* Walker, const FName MeshKey, const float StartOffset)
{
	if (!Walker)
	{
		return false;
	}

	USkeletalMesh* Mesh = ResolveWalkerMesh(MeshKey);
	UAnimSequence* Animation = ResolveWalkerAnimation(MeshKey);
	if (!Mesh || !Animation)
	{
		return false;
	}

	Walker->SetSkeletalMesh(Mesh);
	Walker->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Walker->SetAnimation(Animation);
	Walker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Walker->SetGenerateOverlapEvents(false);
	Walker->SetCastShadow(false);
	// Small on-screen walkers let the update-rate optimisation hold a pose for many frames, so the legs looked frozen on the phone
	// and choppy on the PC editor too ("walk stuck"). Only 20-24 walkers exist, so every one updates every frame on all platforms.
	Walker->bEnableUpdateRateOptimizations = false;
	Walker->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	ApplyWalkerMaterial(Walker, MeshKey);
	Walker->Play(true);
	const float AnimationLength = Animation->GetPlayLength();
	Walker->SetPosition(AnimationLength > 0.0f ? FMath::Fmod(FMath::Abs(StartOffset), AnimationLength) : 0.0f, false);
	return true;
}

USkeletalMeshComponent* ULanPedestriansComponent::CreateSkeletalWalker(const FName MeshKey, FPedestrian& Person)
{
	if (!GetOwner() || !GetOwner()->GetRootComponent())
	{
		return nullptr;
	}

	const FName ComponentName = *FString::Printf(TEXT("SkeletalPedestrian_%d"), People.Num());
	USkeletalMeshComponent* Walker = NewObject<USkeletalMeshComponent>(GetOwner(), ComponentName);
	// Register first: the single-node animation instance only exists after registration, so Play/SetPosition on an
	// unregistered component do nothing and the walker stays frozen in its bind pose (arms out, no leg motion).
	Walker->RegisterComponent();
	Walker->AttachToComponent(GetOwner()->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	if (!ConfigureWalker(Walker, MeshKey, Person.Phase))
	{
		Walker->DestroyComponent();
		return nullptr;
	}

	Walker->SetWorldLocation(Person.CurrentLocation);
	Walker->SetWorldRotation(FRotator(0.0f, Person.Yaw + SkeletalFacingYawOffset, 0.0f));
	Walker->SetWorldScale3D(FVector(Person.Scale));
	Walker->SetPlayRate(LanWorldMotion::WalkerPlayRate(Person.Speed, WalkerReferenceSpeed));

	Person.SkeletalComponentIndex = WalkerComponents.Add(Walker);
	Person.bSkeletal = true;
	Person.GroundLift = 0.0f;
	return Walker;
}

void ULanPedestriansComponent::AddWalker(const FName PoolKey, const TArray<FVector>& BaseRoute, const float Speed,
	const float Phase, const bool bReverse, const float LaneOffset)
{
	if (People.Num() >= MaxPeople || BaseRoute.Num() < 2)
	{
		return;
	}

	// Rectangular loops: slide each side sideways to the nearest lane that has no obstacle on it. Their segments alternate between the
	// two axes, so a side's lateral shift only changes the length of its neighbours. A route that runs through a tree or a lamp made
	// the push-out swing walkers sideways round it ("they go in circles"); a clean lane means they simply walk straight.
	TArray<FVector> LaneRoute = BaseRoute;
	if (BaseRoute.Num() == 4)
	{
		static const float LaneShifts[] = { 0.0f, 18.0f, -18.0f, 36.0f, -36.0f, 54.0f, -54.0f, 72.0f, -72.0f, 96.0f, -96.0f, 120.0f, -120.0f };
		TArray<FVector> Shifted;
		Shifted.Init(FVector::ZeroVector, 4);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FVector OffsetStart = RouteOffset(BaseRoute[Side], LaneOffset);
			const FVector OffsetEnd = RouteOffset(BaseRoute[(Side + 1) % 4], LaneOffset);
			const bool bHorizontal = FMath::Abs(OffsetEnd.X - OffsetStart.X) > FMath::Abs(OffsetEnd.Y - OffsetStart.Y);
			float Chosen = 0.0f;
			for (const float Shift : LaneShifts)
			{
				bool bClear = true;
				const float Length = FVector::Dist2D(OffsetStart, OffsetEnd);
				for (float At = 0.0f; At <= Length && bClear; At += 25.0f)
				{
					const FVector Point = FMath::Lerp(OffsetStart, OffsetEnd, Length > 1.0f ? At / Length : 0.0f);
					const FVector2D Probe(Point.X + (bHorizontal ? 0.0f : Shift), Point.Y + (bHorizontal ? Shift : 0.0f));
					bClear = LanWorldMotion::IsObstaclePositionClear(Probe, WalkerClearance + 6.0f, Obstacles);
				}
				if (bClear)
				{
					Chosen = Shift;
					break;
				}
			}
			// The shift moves both ends of this side along the axis perpendicular to it.
			for (int32 End = 0; End < 2; ++End)
			{
				const int32 PointIndex = (Side + End) % 4;
				if (bHorizontal) { Shifted[PointIndex].Y += Chosen; }
				else { Shifted[PointIndex].X += Chosen; }
			}
		}
		// Each point is the end of one horizontal and one vertical side, so it got a Y shift from one and an X shift from the other.
		for (int32 Index = 0; Index < 4; ++Index)
		{
			LaneRoute[Index] = BaseRoute[Index] + Shifted[Index];
		}
	}
	TArray<FVector> Route;
	Route.Reserve(BaseRoute.Num());
	for (const FVector& Point : LaneRoute)
	{
		const FVector OffsetPoint = RouteOffset(Point, LaneOffset);
		const FVector2D SafePoint = LanWorldMotion::AvoidObstacles(FVector2D(OffsetPoint.X, OffsetPoint.Y), WalkerClearance, Obstacles);
		if (!LanWorldMotion::IsObstaclePositionClear(SafePoint, WalkerClearance, Obstacles))
		{
			return;
		}
		Route.Add(FVector(SafePoint.X, SafePoint.Y, OffsetPoint.Z));
	}

	FPedestrian Person;
	Person.PoolKey = PoolKey;
	Person.Route = MoveTemp(Route);
	Person.Direction = bReverse ? -1 : 1;
	Person.Segment = bReverse ? Person.Route.Num() - 1 : 0;
	Person.Speed = Speed;
	Person.Phase = Phase;
	Person.WalkHz = ModelWalkHz(PoolKey);
	Person.Bounce = ModelBounce(PoolKey);
	Person.bPhone = PoolKey == PhoneKey;
	Person.Scale = 0.9f + 0.2f * FMath::Frac(FMath::Abs(Phase) * 0.37f);
	// Spread walkers that share a route along it: they all began at its first point and walked in lockstep, stacked on one spot
	// (the probe showed 3 walkers with identical positions on the same crosswalk).
	{
		float Total = 0.0f;
		for (int32 Index = 0; Index < Person.Route.Num(); ++Index)
		{
			Total += FVector::Dist2D(Person.Route[Index], Person.Route[(Index + 1) % Person.Route.Num()]);
		}
		float Advance = FMath::Frac(FMath::Abs(Phase) * 0.381966f + 0.17f) * Total;
		for (int32 Guard = 0; Advance > 0.0f && Guard < Person.Route.Num() * 2 + 2; ++Guard)
		{
			const int32 Following = (Person.Segment + Person.Direction + Person.Route.Num()) % Person.Route.Num();
			const float Length = FMath::Max(FVector::Dist2D(Person.Route[Person.Segment], Person.Route[Following]), 1.0f);
			const float Left = (1.0f - Person.SegmentAlpha) * Length;
			if (Advance < Left)
			{
				Person.SegmentAlpha += Advance / Length;
				break;
			}
			Advance -= Left;
			Person.Segment = Following;
			Person.SegmentAlpha = 0.0f;
		}
	}
	const int32 StartNext = (Person.Segment + Person.Direction + Person.Route.Num()) % Person.Route.Num();
	Person.CurrentLocation = FMath::Lerp(Person.Route[Person.Segment], Person.Route[StartNext], Person.SegmentAlpha);
	const int32 NextSegment = (Person.Segment + Person.Direction + Person.Route.Num()) % Person.Route.Num();
	Person.Yaw = (Person.Route[NextSegment] - Person.CurrentLocation).Rotation().Yaw;
	CreateSkeletalWalker(SkeletalKeyForWalker(PoolKey), Person);
	if (!Person.bSkeletal)
	{
		UInstancedStaticMeshComponent* Pool = EnsurePool(PoolKey);
		if (!Pool)
		{
			return;
		}
		const FBoxSphereBounds Bounds = Pool->GetStaticMesh()->GetBounds();
		const float MeshHeight = FMath::Max(Bounds.BoxExtent.Z * 2.0f, 1.0f);
		Person.Scale = ModelHeight(PoolKey) / MeshHeight;
		Person.GroundLift = (Bounds.BoxExtent.Z - Bounds.Origin.Z) * Person.Scale;
		Person.PoolIndex = Pool->AddInstance(FTransform(FRotator(0.0f, Person.Yaw, 0.0f), Person.CurrentLocation + FVector(0.0f, 0.0f, Person.GroundLift), FVector(Person.Scale)));
	}
	Person.bWalking = Person.bSkeletal || Person.PoolIndex != INDEX_NONE;
	if (Person.bWalking)
	{
		People.Add(MoveTemp(Person));
	}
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
	Person.PoolIndex = Pool->AddInstance(FTransform::Identity);
	Person.IdleLocation = Location;
	Person.CurrentLocation = Location;
	Person.Yaw = Yaw;
	Person.Phase = Phase;
	const FBoxSphereBounds Bounds = Pool->GetStaticMesh()->GetBounds();
	Person.Scale = ModelHeight(PoolKey) / FMath::Max(Bounds.BoxExtent.Z * 2.0f, 1.0f);
	Person.GroundLift = (Bounds.BoxExtent.Z - Bounds.Origin.Z) * Person.Scale;
	if (Person.PoolIndex != INDEX_NONE)
	{
		Pool->UpdateInstanceTransform(Person.PoolIndex,
			FTransform(FRotator(0.0f, Yaw, 0.0f), Location + FVector(0.0f, 0.0f, Person.GroundLift), FVector(Person.Scale)), false, false, true);
		People.Add(MoveTemp(Person));
	}
}

void ULanPedestriansComponent::BuildPeople()
{
	if (bBuilt || !GetWorld())
	{
		return;
	}
	bBuilt = true;

	const TArray<FVector> AvenueRoute =
	{
		FVector(-4200.0f, -190.0f, PedestrianDeckZ), FVector(4200.0f, -190.0f, PedestrianDeckZ),
		FVector(4200.0f, 190.0f, PedestrianDeckZ), FVector(-4200.0f, 190.0f, PedestrianDeckZ)
	};
	const TArray<FVector> WestCrossRoute =
	{
		FVector(-1690.0f, -1450.0f, PedestrianDeckZ), FVector(-1690.0f, 1450.0f, PedestrianDeckZ),
		FVector(-1310.0f, 1450.0f, PedestrianDeckZ), FVector(-1310.0f, -1450.0f, PedestrianDeckZ)
	};
	const TArray<FVector> EastCrossRoute =
	{
		FVector(1310.0f, -1450.0f, PedestrianDeckZ), FVector(1310.0f, 1450.0f, PedestrianDeckZ),
		FVector(1690.0f, 1450.0f, PedestrianDeckZ), FVector(1690.0f, -1450.0f, PedestrianDeckZ)
	};
	// Tools/build_diorama.py paints these two avenue crossings at cx + 300.
	const TArray<FVector> WestCrosswalkRoute =
	{
		FVector(-1200.0f, -180.0f, PedestrianDeckZ), FVector(-1200.0f, 180.0f, PedestrianDeckZ)
	};
	const TArray<FVector> EastCrosswalkRoute =
	{
		FVector(1800.0f, -180.0f, PedestrianDeckZ), FVector(1800.0f, 180.0f, PedestrianDeckZ)
	};

	const int32 SafeWalkerCount = FMath::Clamp(WalkerCount, 0, FMath::Min(MaxPeople, MaxSkeletalWalkers));
	for (int32 Index = 0; Index < SafeWalkerCount; ++Index)
	{
		const bool bCrosswalk = Index % 5 == 0;
		const TArray<FVector>& Route = bCrosswalk ? (Index & 1 ? EastCrosswalkRoute : WestCrosswalkRoute)
			: (Index % 3 == 0 ? AvenueRoute : (Index % 3 == 1 ? WestCrossRoute : EastCrossRoute));
		const FName Model = WalkerModels[Index % UE_ARRAY_COUNT(WalkerModels)];
		const int32 Pair = Index / 2;
		const float PairOffset = 24.0f + static_cast<float>((Pair * 37) % 80);
		AddWalker(Model, Route, ModelSpeed(Model), Pair * 0.73f + (Index & 1) * 0.16f, (Index & 1) != 0, bCrosswalk ? 0.0f : PairOffset);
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
		const TArray<FVector> ParkRoute =
			{ Centre + FVector(-220.0f, -140.0f, PedestrianDeckZ), Centre + FVector(220.0f, -140.0f, PedestrianDeckZ),
			  Centre + FVector(220.0f, 140.0f, PedestrianDeckZ), Centre + FVector(-220.0f, 140.0f, PedestrianDeckZ) };
		AddWalker(FName(TEXT("pw_jogger")), ParkRoute, ModelSpeed(FName(TEXT("pw_jogger"))), People.Num() * 0.23f, false, 0.0f);
		for (int32 Index = 0; Index < FMath::Clamp(PlazaCount, 0, 8) && People.Num() < MaxPeople; ++Index)
		{
			const float Angle = static_cast<float>(Index) / FMath::Max(PlazaCount, 1) * UE_TWO_PI;
			AddIdlePerson(WalkKey, Centre + FVector(FMath::Cos(Angle) * 150.0f, FMath::Sin(Angle) * 150.0f, PedestrianDeckZ),
				FMath::RadiansToDegrees(Angle) + 180.0f, People.Num() * 0.61f);
		}
	}

	SetComponentTickEnabled(People.Num() > 0);
}

void ULanPedestriansComponent::ReanchorToRoute(FPedestrian& Person)
{
	if (Person.Route.Num() < 2)
	{
		return;
	}
	float BestDistance = TNumericLimits<float>::Max();
	int32 BestSegment = Person.Segment;
	float BestAlpha = Person.SegmentAlpha;
	for (int32 Segment = 0; Segment < Person.Route.Num(); ++Segment)
	{
		const int32 Next = (Segment + 1) % Person.Route.Num();
		const FVector Start = Person.Route[Segment];
		const FVector Delta = Person.Route[Next] - Start;
		const FVector2D Delta2D(Delta.X, Delta.Y);
		const float LengthSquared = Delta2D.SizeSquared();
		const FVector2D Relative(Person.CurrentLocation.X - Start.X, Person.CurrentLocation.Y - Start.Y);
		const float Alpha = FMath::Clamp(LengthSquared > 1.0f ? FVector2D::DotProduct(Delta2D, Relative) / LengthSquared : 0.0f, 0.0f, 1.0f);
		const FVector Projected = FMath::Lerp(Start, Person.Route[Next], Alpha);
		const float Distance = FVector2D(Projected.X - Person.CurrentLocation.X, Projected.Y - Person.CurrentLocation.Y).SizeSquared();
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			BestSegment = Segment;
			BestAlpha = Alpha;
		}
	}
	Person.Segment = BestSegment;
	Person.SegmentAlpha = BestAlpha;
	if (Person.Direction < 0)
	{
		// The search above measured the point on [Segment -> Segment + 1]; a walker going backwards stands on [Segment -> Segment - 1].
		// Same point, mirrored segment: without this every backwards walker teleported along the route whenever an event began or ended.
		Person.Segment = (BestSegment + 1) % Person.Route.Num();
		Person.SegmentAlpha = 1.0f - BestAlpha;
	}
}

void ULanPedestriansComponent::SetEventFocus(const FVector& Focus, const FName EventId, const bool bActive)
{
	bEventActive = bActive;
	EventFocus = Focus;
	for (int32 Index = 0; Index < People.Num(); ++Index)
	{
		FPedestrian& Person = People[Index];
		if (!bActive)
		{
			Person.bObserving = false;
			Person.bGathering = false;
			Person.bFleeing = false;
			Person.Reaction = LanWorldMotion::ELanPedestrianReaction::None;
			ReanchorToRoute(Person);
			continue;
		}

		const float Distance = FVector2D(Person.CurrentLocation.X - Focus.X, Person.CurrentLocation.Y - Focus.Y).Size();
		Person.Reaction = LanWorldMotion::ChoosePedestrianReaction(EventId, Distance);
		Person.bFleeing = Person.Reaction == LanWorldMotion::ELanPedestrianReaction::Flee;
		Person.bObserving = Person.Reaction == LanWorldMotion::ELanPedestrianReaction::Observe;
		Person.bGathering = Person.bObserving && (Index % 5 == 0);
		if (Person.bFleeing && Person.Route.Num() > 1)
		{
			const int32 Next = (Person.Segment + Person.Direction + Person.Route.Num()) % Person.Route.Num();
			const FVector Tangent = (Person.Route[Next] - Person.CurrentLocation).GetSafeNormal2D();
			const FVector Away = (Person.CurrentLocation - Focus).GetSafeNormal2D();
			if (FVector::DotProduct(Tangent, Away) < 0.0f)
			{
				// Turn around in place: the same point seen from the neighbouring segment (flipping only the sign teleported them).
				Person.Segment = Next;
				Person.SegmentAlpha = 1.0f - Person.SegmentAlpha;
				Person.Direction *= -1;
			}
		}
	}
	SetComponentTickEnabled(People.Num() > 0);
}

void ULanPedestriansComponent::UpdateWalker(FPedestrian& Person, const float DeltaTime)
{
	TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(Person.PoolKey);
	UInstancedStaticMeshComponent* Pool = Existing ? Existing->Get() : nullptr;
	USkeletalMeshComponent* Walker = WalkerComponents.IsValidIndex(Person.SkeletalComponentIndex)
		? WalkerComponents[Person.SkeletalComponentIndex].Get() : nullptr;
	if ((!Pool && !Walker) || (!Walker && Person.PoolIndex == INDEX_NONE) || Person.Route.Num() < 2)
	{
		return;
	}

	if (Person.bObserving || (Person.bPhone && !Person.bFleeing))
	{
		if (Person.bObserving && Person.bGathering)
		{
			// A loose ring (240 uu) and only for people already near: nobody cuts across the block to get there.
			const float GatherDistance = FVector2D(Person.CurrentLocation.X - EventFocus.X, Person.CurrentLocation.Y - EventFocus.Y).Size();
			const FVector Target = EventFocus + (Person.CurrentLocation - EventFocus).GetSafeNormal2D() * 240.0f;
			if (GatherDistance < 900.0f)
			{
				Person.CurrentLocation = FMath::VInterpConstantTo(Person.CurrentLocation, FVector(Target.X, Target.Y, Person.CurrentLocation.Z), DeltaTime, 60.0f);
			}
			// PushOut is continuous; AvoidObstacles searches in 70 uu rings, so using it per frame made people jump.
			const FVector2D SafeGatherPoint = LanWorldMotion::PushOutOfObstacles(
				FVector2D(Person.CurrentLocation.X, Person.CurrentLocation.Y), WalkerClearance, SolidObstacles);
			Person.CurrentLocation.X = SafeGatherPoint.X;
			Person.CurrentLocation.Y = SafeGatherPoint.Y;
		}
		if (Person.bObserving)
		{
			Person.Yaw = FMath::RadiansToDegrees(FMath::Atan2(EventFocus.Y - Person.CurrentLocation.Y, EventFocus.X - Person.CurrentLocation.X));
		}
		const float Hop = Person.bObserving && !LanMotion::ReduceMotion()
			? FMath::Max(0.0f, FMath::Sin(Elapsed * UE_TWO_PI * 1.6f + Person.Phase)) * 3.0f : 0.0f;
		if (Walker)
		{
			Walker->SetPlayRate(0.0f);
			Walker->SetPosition(0.0f, false);
			Walker->SetWorldLocation(Person.CurrentLocation + FVector(0.0f, 0.0f, Hop));
			Walker->SetWorldRotation(FRotator(0.0f, Person.Yaw + SkeletalFacingYawOffset, 0.0f));
			Walker->SetWorldScale3D(FVector(Person.Scale));
			Walker->SetHiddenInGame(bHasActiveCamera
				&& FVector::DistSquared(Person.CurrentLocation, ActiveCameraLocation) > FMath::Square(WalkerVisibilityDistance));
		}
		else
		{
			Pool->UpdateInstanceTransform(Person.PoolIndex,
				FTransform(FRotator(0.0f, Person.Yaw, 0.0f), Person.CurrentLocation + FVector(0.0f, 0.0f, Person.GroundLift + Hop), FVector(Person.Scale)), false, false, true);
		}
		return;
	}

	const int32 Direction = Person.Direction;
	float Remaining = FMath::Abs(Person.Speed) * (Person.bFleeing ? 2.5f : (Person.Reaction == LanWorldMotion::ELanPedestrianReaction::Rain ? 1.25f : 1.0f)) * DeltaTime;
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
	const FVector PreviousLocation = Person.CurrentLocation;
	Person.CurrentLocation = FMath::Lerp(Start, End, Person.SegmentAlpha);
	// Look ahead: the detour an obstacle 70 uu down the route needs is eased in, so people curve round trees and lamps instead of
	// zig-zagging when the push-out grabs them at the last moment (the probe showed ~30 deg of heading change per 100 uu on straight routes).
	{
		const FVector2D RouteNow(Person.CurrentLocation.X, Person.CurrentLocation.Y);
		const FVector2D RouteDir = FVector2D((End - Start).GetSafeNormal2D());
		// Three samples down the route; the strongest push wins, so the side-step starts early and eases in (a single late sample
		// made a quick swerve per tree).
		FVector2D Push = FVector2D::ZeroVector;
		for (const float AheadDistance : { 70.0f, 140.0f, 220.0f })
		{
			const FVector2D AheadPoint = RouteNow + RouteDir * AheadDistance;
			const FVector2D SamplePush = LanWorldMotion::PushOutOfObstacles(AheadPoint, WalkerClearance, SolidObstacles) - AheadPoint;
			if (SamplePush.SizeSquared() > Push.SizeSquared())
			{
				Push = SamplePush;
			}
		}
		// Side-step only (never slow down or back up): the part of the push that points along the route is turned into a sideways step
		// towards the side the obstacle is already pushing to (or a fixed side per walker when it is dead ahead).
		const FVector2D RoutePerp(-RouteDir.Y, RouteDir.X);
		const float Lateral = FVector2D::DotProduct(Push, RoutePerp);
		const float Along = FMath::Abs(FVector2D::DotProduct(Push, RouteDir));
		const float Side = FMath::Abs(Lateral) > 1.0f ? FMath::Sign(Lateral) : ((GetTypeHash(Person.PoolKey) & 1u) ? 1.0f : -1.0f);
		const FVector2D WantedDetour = RoutePerp * (Side * FMath::Max(FMath::Abs(Lateral), Along * 0.8f));
		Person.Detour = FMath::Vector2DInterpTo(Person.Detour, WantedDetour, DeltaTime, 1.1f);
#if !UE_BUILD_SHIPPING
		static const bool bNoSteer = FParse::Param(FCommandLine::Get(), TEXT("LanWalkNoSteer"));
		if (bNoSteer) { Person.Detour = FVector2D::ZeroVector; }
#endif
		Person.CurrentLocation.X += Person.Detour.X;
		Person.CurrentLocation.Y += Person.Detour.Y;
#if !UE_BUILD_SHIPPING
		static const bool bDetourLog = FParse::Param(FCommandLine::Get(), TEXT("LanWalkDetour"));
		static int32 DetourLogs = 0;
		if (bDetourLog && Person.Detour.Size() > 25.0f && Elapsed > 15.0f && DetourLogs++ < 400 && (DetourLogs % 7) == 0)
		{
			float Best = 1e9f;
			LanWorldMotion::FLanObstacleCircle Near{ FVector2D::ZeroVector, 0.0f };
			for (const LanWorldMotion::FLanObstacleCircle& Circle : SolidObstacles)
			{
				const float D = FVector2D::Distance(Circle.Center, RouteNow) - Circle.Radius;
				if (D < Best) { Best = D; Near = Circle; }
			}
			UE_LOG(LogTemp, Warning, TEXT("WalkDetour %s at=(%.0f,%.0f) dir=(%.2f,%.2f) detour=(%.0f,%.0f) nearSolid=(%.0f,%.0f r=%.0f gap=%.0f) static=%d"),
				*Person.PoolKey.ToString(), RouteNow.X, RouteNow.Y, RouteDir.X, RouteDir.Y, Person.Detour.X, Person.Detour.Y,
				Near.Center.X, Near.Center.Y, Near.Radius, Best, SolidObstacles.Num() <= StaticSolidCount ? 1 : 0);
		}
#endif
	}
#if !UE_BUILD_SHIPPING
	static const bool bNoPush = FParse::Param(FCommandLine::Get(), TEXT("LanWalkNoSteer"));
	const FVector2D SafeLocation = bNoPush ? FVector2D(Person.CurrentLocation.X, Person.CurrentLocation.Y) : LanWorldMotion::PushOutOfObstacles(
		FVector2D(Person.CurrentLocation.X, Person.CurrentLocation.Y), WalkerClearance, SolidObstacles);
#else
	const FVector2D SafeLocation = LanWorldMotion::PushOutOfObstacles(
		FVector2D(Person.CurrentLocation.X, Person.CurrentLocation.Y), WalkerClearance, SolidObstacles);
#endif
	Person.CurrentLocation.X = SafeLocation.X;
	Person.CurrentLocation.Y = SafeLocation.Y;
	// A route that crosses the centre of an obstacle makes the radial push-out flip sides (40-130 uu in one frame = a teleport).
	// Cap the move to what the walker's speed allows; it slides round the obstacle and catches up with the route afterwards.
	if (!PreviousLocation.IsNearlyZero())
	{
		const FVector2D Wanted(Person.CurrentLocation.X - PreviousLocation.X, Person.CurrentLocation.Y - PreviousLocation.Y);
		const float Allowed = FMath::Abs(Person.Speed) * (Person.bFleeing ? 2.5f : 1.25f) * DeltaTime * 1.6f + 1.5f;
		if (Wanted.Size() > Allowed)
		{
			const FVector2D Limited = FVector2D(PreviousLocation.X, PreviousLocation.Y) + Wanted.GetSafeNormal() * Allowed;
			Person.CurrentLocation.X = Limited.X;
			Person.CurrentLocation.Y = Limited.Y;
		}
	}
	float TargetYaw = (End - Start).Rotation().Yaw;
	// When the push-out slides someone around an obstacle, face the way they really move (not the route): no sideways crab-walk arcs.
	const FVector Moved = Person.CurrentLocation - PreviousLocation;
	const float MaxStep = FMath::Abs(Person.Speed) * (Person.bFleeing ? 2.5f : 1.25f) * DeltaTime * 3.0f + 4.0f;
#if !UE_BUILD_SHIPPING
	{
		// QA probe (-LanWalkProbe): report every frame where a walker moves much farther than its speed allows (a "teleport").
		static const bool bJumpProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkProbe"));
		if (bJumpProbe && Moved.Size2D() > MaxStep * 2.0f + 20.0f)
		{
			UE_LOG(LogTemp, Warning, TEXT("WalkJump step=%.0f max=%.0f dt=%.3f seg=%d/%d alpha=%.2f dir=%d fleeing=%d gather=%d from=%s to=%s"),
				Moved.Size2D(), MaxStep, DeltaTime, Person.Segment, Person.Route.Num(), Person.SegmentAlpha, Person.Direction,
				Person.bFleeing ? 1 : 0, Person.bGathering ? 1 : 0, *PreviousLocation.ToString(), *Person.CurrentLocation.ToString());
		}
	}
#endif
	if (Moved.SizeSquared2D() > 0.25f && Moved.Size2D() < MaxStep)
	{
		// Smooth the heading (about 0.15 s) instead of snapping to each frame's step: no twitching, and a turn at a route end is a visible arc.
		const FVector2D StepDir = FVector2D(Moved.X, Moved.Y).GetSafeNormal();
		Person.Heading = Person.Heading.IsNearlyZero() ? StepDir : (Person.Heading + (StepDir - Person.Heading) * FMath::Clamp(DeltaTime * 4.0f, 0.0f, 1.0f)).GetSafeNormal();
		if (!Person.Heading.IsNearlyZero())
		{
			TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(Person.Heading.Y, Person.Heading.X));
		}
	}
	const float YawDelta = FMath::FindDeltaAngleDegrees(Person.Yaw, TargetYaw);
	const float AppliedYaw = FMath::Clamp(YawDelta, -300.0f * DeltaTime, 300.0f * DeltaTime);
	Person.Yaw += AppliedYaw;
#if !UE_BUILD_SHIPPING
	{
		static const bool bFrameProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkFrames"));
		static int32 FrameLogs = 0;
		if (bFrameProbe && Person.Route.Num() == 4 && Elapsed > 20.0f && FMath::Abs(AppliedYaw) > 1.2f && FrameLogs++ < 60)
		{
			UE_LOG(LogTemp, Warning, TEXT("WalkFrame at=%s yaw=%.1f target=%.1f applied=%.2f moved=(%.2f,%.2f) detour=(%.1f,%.1f) heading=(%.2f,%.2f) seg=%d alpha=%.3f dt=%.4f"),
				*Person.CurrentLocation.ToString(), Person.Yaw, TargetYaw, AppliedYaw, Moved.X, Moved.Y, Person.Detour.X, Person.Detour.Y, Person.Heading.X, Person.Heading.Y, Person.Segment, Person.SegmentAlpha, DeltaTime);
		}
	}
#endif
	Person.ProbeTurn += FMath::Abs(AppliedYaw);
	Person.ProbePath += Moved.Size2D();
	Person.ProbeTime += DeltaTime;
	const float SpeedFactor = Person.bFleeing ? 2.5f : (Person.Reaction == LanWorldMotion::ELanPedestrianReaction::Rain ? 1.25f : 1.0f);
	if (Walker)
	{
		Walker->SetPlayRate(LanWorldMotion::WalkerPlayRate(Person.Speed * SpeedFactor, WalkerReferenceSpeed));
#if !UE_BUILD_SHIPPING
		{
			// QA probe (-LanWalkProbe): proves the walk clip really plays, by logging the clip time and a bone's moving position.
			static const bool bProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkProbe"));
			static double LastProbe = 0.0;
			if (bProbe && FPlatformTime::Seconds() - LastProbe > 0.25)
			{
				LastProbe = FPlatformTime::Seconds();
				const int32 Bones = Walker->GetNumBones();
				const FVector Bone = Bones > 0 ? Walker->GetBoneLocation(Walker->GetBoneName(Bones - 1), EBoneSpaces::ComponentSpace) : FVector::ZeroVector;
				UE_LOG(LogTemp, Warning, TEXT("WalkProbe playing=%d pos=%.3f rate=%.2f bones=%d lastBone=%s"), Walker->IsPlaying() ? 1 : 0, Walker->GetPosition(), Walker->GetPlayRate(), Bones, *Bone.ToString());
			}
		}
#endif
		Walker->SetWorldLocation(Person.CurrentLocation);
		Walker->SetWorldRotation(FRotator(0.0f, Person.Yaw + SkeletalFacingYawOffset, 0.0f));
		Walker->SetWorldScale3D(FVector(Person.Scale));
		Walker->SetHiddenInGame(bHasActiveCamera
			&& FVector::DistSquared(Person.CurrentLocation, ActiveCameraLocation) > FMath::Square(WalkerVisibilityDistance));
		return;
	}

	Person.Phase += DeltaTime * Person.WalkHz * SpeedFactor * UE_TWO_PI;
	const float Gait = LanMotion::ReduceMotion() ? 0.0f : FMath::Sin(Person.Phase);
	const float Bob = Gait * Person.Bounce * FMath::Clamp(FMath::Abs(Person.Speed) / 90.0f, 0.35f, 2.4f);
	const float Roll = Gait * Person.Roll;
	const float Lean = Person.bPhone ? -12.0f : -4.0f;
	const float Sway = FMath::Sin(Person.Phase * 0.5f) * 2.5f;
	Pool->UpdateInstanceTransform(Person.PoolIndex,
		FTransform(FRotator(Lean, Person.Yaw + Sway, Roll), Person.CurrentLocation + FVector(0.0f, 0.0f, Person.GroundLift + Bob), FVector(Person.Scale)), false, false, true);
}

void ULanPedestriansComponent::UpdateIdle(FPedestrian& Person)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(Person.PoolKey))
	{
		if (UInstancedStaticMeshComponent* Pool = Existing->Get())
		{
			float Yaw = Person.Yaw;
			float Hop = 0.0f;
			if (bEventActive && Person.Reaction == LanWorldMotion::ELanPedestrianReaction::Observe)
			{
				Yaw = FMath::RadiansToDegrees(FMath::Atan2(EventFocus.Y - Person.IdleLocation.Y, EventFocus.X - Person.IdleLocation.X));
				Hop = FMath::Max(0.0f, FMath::Sin(Elapsed * UE_TWO_PI * 1.6f + Person.Phase)) * 3.0f;
			}
			Pool->UpdateInstanceTransform(Person.PoolIndex,
				FTransform(FRotator(0.0f, Yaw, 0.0f), Person.IdleLocation + FVector(0.0f, 0.0f, Person.GroundLift + Hop), FVector(Person.Scale)), false, false, true);
		}
	}
}

void ULanPedestriansComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (LanMotion::ReduceMotion())
	{
		return;
	}

	Elapsed += DeltaTime;
	bHasActiveCamera = false;
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PlayerController = World->GetFirstPlayerController())
		{
			if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
			{
				ActiveCameraLocation = CameraManager->GetCameraLocation();
				bHasActiveCamera = true;
			}
		}
	}
	for (FPedestrian& Person : People)
	{
		if (Person.bWalking)
		{
			UpdateWalker(Person, DeltaTime);
		}
		else
		{
			UpdateIdle(Person);
		}
	}
#if !UE_BUILD_SHIPPING
	{
		// QA probe (-LanWalkProbe): every 8 s list the walkers that turn most per distance walked (a straight walker is near 0 deg/100uu).
		static const bool bTurnProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkProbe"));
		static float NextTurnLog = 8.0f;
		if (bTurnProbe && Elapsed > NextTurnLog)
		{
			NextTurnLog = Elapsed + 8.0f;
			TArray<TPair<float, FString>> Worst;
			float TotalTurn = 0.0f;
			float TotalPath = 0.0f;
			for (int32 Index = 0; Index < People.Num(); ++Index)
			{
				const FPedestrian& Person = People[Index];
				if (Person.bWalking && Person.ProbePath > 50.0f)
				{
					TotalTurn += Person.ProbeTurn;
					TotalPath += Person.ProbePath;
					Worst.Add(TPair<float, FString>(Person.ProbeTurn / Person.ProbePath * 100.0f,
						FString::Printf(TEXT("#%d %s routeLen=%d turn=%.0f path=%.0f speedRatio=%.2f at %s"), Index, *Person.PoolKey.ToString(), Person.Route.Num(), Person.ProbeTurn, Person.ProbePath, Person.ProbePath / FMath::Max(FMath::Abs(Person.Speed) * Person.ProbeTime, 1.0f), *Person.CurrentLocation.ToString())));
				}
			}
			Worst.Sort([](const TPair<float, FString>& A, const TPair<float, FString>& B) { return A.Key > B.Key; });
			UE_LOG(LogTemp, Warning, TEXT("WalkTurn t=%.0f walkers=%d avg=%.1f deg/100uu"), Elapsed, Worst.Num(), TotalPath > 0.0f ? TotalTurn / TotalPath * 100.0f : 0.0f);
			for (int32 Index = 0; Index < FMath::Min(6, Worst.Num()); ++Index)
			{
				UE_LOG(LogTemp, Warning, TEXT("WalkTurn   %.1f deg/100uu %s"), Worst[Index].Key, *Worst[Index].Value);
			}
		}
	}
#endif
	for (TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : Pools)
	{
		if (Pair.Value)
		{
			Pair.Value->MarkRenderStateDirty();
		}
	}
}
