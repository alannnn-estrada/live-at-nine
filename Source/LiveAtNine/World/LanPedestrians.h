#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "World/LanWorldMotion.h"
#include "LanPedestrians.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

/** Pooled, transform-only diorama pedestrians. */
UCLASS(ClassGroup = (World), meta = (BlueprintSpawnableComponent))
class LIVEATNINE_API ULanPedestriansComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULanPedestriansComponent();

	/** Optional editor overrides. The default Tripo paths are soft-loaded by model key. */
	UPROPERTY(EditAnywhere, Category = "Pedestrians")
	TMap<FName, TSoftObjectPtr<UStaticMesh>> MeshByKey;

	UPROPERTY(EditAnywhere, Category = "Pedestrians", meta = (ClampMin = "0", ClampMax = "80"))
	int32 WalkerCount = 32;

	UPROPERTY(EditAnywhere, Category = "Pedestrians", meta = (ClampMin = "0", ClampMax = "8"))
	int32 PlazaCount = 4;

	/** Called by the event player; the run subsystem remains the owner of event state. */
	void SetEventFocus(const FVector& Focus, FName EventId, bool bActive);
	/** Used by event props to avoid static street furniture and parked vehicles. */
	bool IsPropLocationClear(const FVector& Location, float Radius) const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FPedestrian
	{
		FName PoolKey = NAME_None;
		int32 PoolIndex = INDEX_NONE;
		TArray<FVector> Route;
		int32 Segment = 0;
		int32 Direction = 1;
		float SegmentAlpha = 0.0f;
		float Speed = 0.0f;
		float Phase = 0.0f;
		float GroundLift = 0.0f;
		float Scale = 1.0f;
		float WalkHz = 2.2f;
		float Bounce = 5.0f;
		float Roll = 6.0f;
		float Yaw = 0.0f;
		FVector CurrentLocation = FVector::ZeroVector;
		FVector IdleLocation = FVector::ZeroVector;
		LanWorldMotion::ELanPedestrianReaction Reaction = LanWorldMotion::ELanPedestrianReaction::None;
		bool bWalking = false;
		bool bPhone = false;
		bool bObserving = false;
		bool bGathering = false;
		bool bFleeing = false;
	};

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	TArray<FPedestrian> People;
	TArray<LanWorldMotion::FLanObstacleCircle> Obstacles;
	FVector EventFocus = FVector::ZeroVector;
	float Elapsed = 0.0f;
	bool bEventActive = false;
	bool bBuilt = false;

	UInstancedStaticMeshComponent* EnsurePool(FName PoolKey);
	UStaticMesh* ResolveMesh(FName MeshKey) const;
	void ApplyMeshyMaterial(UInstancedStaticMeshComponent* Pool, FName PoolKey) const;
	void BuildObstacles();
	void BuildPeople();
	void AddWalker(FName PoolKey, const TArray<FVector>& Route, float Speed, float Phase, bool bReverse, float LaneOffset);
	void AddIdlePerson(FName PoolKey, const FVector& Location, float Yaw, float Phase);
	void UpdateWalker(FPedestrian& Person, float DeltaTime);
	void UpdateIdle(FPedestrian& Person);
	void ReanchorToRoute(FPedestrian& Person);
};
