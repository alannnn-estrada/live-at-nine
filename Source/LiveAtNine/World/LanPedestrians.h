#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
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

	/** Keys are person_walk, person_phone and person_sit. Missing Tripo assets fall back to these entries, then a cube. */
	UPROPERTY(EditAnywhere, Category = "Pedestrians")
	TMap<FName, TSoftObjectPtr<UStaticMesh>> MeshByKey;

	UPROPERTY(EditAnywhere, Category = "Pedestrians", meta = (ClampMin = "0", ClampMax = "56"))
	int32 WalkerCount = 32;

	UPROPERTY(EditAnywhere, Category = "Pedestrians", meta = (ClampMin = "0", ClampMax = "8"))
	int32 PlazaCount = 4;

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
		float Yaw = 0.0f;
		FVector IdleLocation = FVector::ZeroVector;
		bool bWalking = false;
	};

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	TArray<FPedestrian> People;
	float Elapsed = 0.0f;
	bool bBuilt = false;

	UInstancedStaticMeshComponent* EnsurePool(FName PoolKey);
	UStaticMesh* ResolveMesh(FName MeshKey) const;
	void ApplyPaletteTint(UInstancedStaticMeshComponent* Pool, FName PoolKey) const;
	void BuildPeople();
	void AddWalker(FName PoolKey, const TArray<FVector>& Route, float Speed, float Phase, bool bReverse);
	void AddIdlePerson(FName PoolKey, const FVector& Location, float Yaw, float Phase);
	void UpdateWalker(FPedestrian& Person, float DeltaTime);
};
