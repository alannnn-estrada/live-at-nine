#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LanCitySprawl.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

namespace LanCitySprawl
{
	constexpr int32 MaxInstanceBudget = 4000;
	constexpr float BoardHalfExtentX = 3800.0f; // board half-width: the city blocks start right at the board edge (no empty moat).
	constexpr float BoardHalfExtentY = 2000.0f; // board half-depth.

	LIVEATNINE_API TArray<FIntPoint> BuildBlockGrid(float ExtentUU, float BlockSize, float StreetWidth);
	LIVEATNINE_API FVector2D BlockCenter(const FIntPoint& Grid, float BlockSize, float StreetWidth);
	LIVEATNINE_API int32 RingIndex(const FIntPoint& Grid, float BlockSize, float StreetWidth);
	LIVEATNINE_API bool IsBoardOverlap(const FVector2D& Center, const FVector2D& HalfExtent,
		const FVector2D& BoardHalfExtent = FVector2D(BoardHalfExtentX, BoardHalfExtentY));
	LIVEATNINE_API int32 DeterministicPick(int32 Seed, const FIntPoint& Grid, int32 ChoiceCount);
	LIVEATNINE_API bool ShouldPopulateBlock(int32 Seed, const FIntPoint& Grid);
	LIVEATNINE_API bool IsParkBlock(int32 Seed, const FIntPoint& Grid);
	LIVEATNINE_API float TowerHeightScale(int32 Ring);
	LIVEATNINE_API int32 EstimateInstanceCount(float ExtentUU, float BlockSize, float StreetWidth, int32 Seed);
}

UCLASS()
class LIVEATNINE_API ALanCitySprawl : public AActor
{
	GENERATED_BODY()

public:
	ALanCitySprawl();

	UPROPERTY(EditAnywhere, Category = "City Sprawl")
	int32 Seed = 1947;

	UPROPERTY(EditAnywhere, Category = "City Sprawl", meta = (ClampMin = "1000.0"))
	float ExtentUU = 22000.0f;

	UPROPERTY(EditAnywhere, Category = "City Sprawl", meta = (ClampMin = "400.0"))
	float BlockSize = 800.0f;

	UPROPERTY(EditAnywhere, Category = "City Sprawl", meta = (ClampMin = "80.0"))
	float StreetWidth = 400.0f; // block 800 + street 400 = 1200 cell: the first block row/column ends up flush with the board edge

	UPROPERTY(EditAnywhere, Category = "City Sprawl", meta = (ClampMin = "1000.0"))
	float FarCullDistance = 45000.0f;

	UPROPERTY(EditAnywhere, Category = "City Sprawl")
	bool bEnabled = true;

protected:
	virtual void BeginPlay() override;

private:
	void BuildSprawl();
	void BuildRoads();
	void BuildBuildings();
	UInstancedStaticMeshComponent* GetBuildingComponent(const FName& Kind, bool bFarRing);
	UInstancedStaticMeshComponent* CreateComponent(const FName& Name, UStaticMesh* Mesh, UMaterialInterface* Material, bool bCastShadow);
	void AddRoad(const FVector2D& Center, const FVector2D& Size);
	void AddMesh(const FName& Kind, const FVector2D& Center, float Yaw, const FVector& Scale, int32 Ring);
	void AddPark(const FVector2D& Center, int32 Ring, const FIntPoint& Grid);
	/** Far skyline: a flat-coloured box (palette material) instead of a detailed mesh, so distant towers read as clean silhouettes. */
	void AddSkylineBox(const FVector2D& Center, const FVector& Scale);
	FString MeshPath(const FName& Kind) const;
	int32 FindKindIndex(const FName& Kind) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> NearBuildingComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> FarBuildingComponents;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> RoadComponent;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> GroundComponent;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> SkylineBoxComponents;

	TArray<FName> MeshKinds;
	TSet<FName> MissingMeshKinds;
	int32 NumSpawnedInstances = 0;
};
