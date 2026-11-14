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

	// ---- One street grid for the whole city. The hand-built board (Tools/build_diorama.py) uses the same lines, so every road
	// ---- of the board continues straight into the sprawl. N-S streets sit at x = 1500 + k * CellX, E-W streets at y = k * CellY
	// ---- (y = 0 is the main avenue). A block is the rectangle between four streets and holds LotsPerBlock buildings side by side.
	constexpr float CellX = 3000.0f;
	constexpr float CellY = 1500.0f;
	constexpr float StreetWidthNS = 340.0f; // streets running along Y
	constexpr float StreetWidthEW = 300.0f; // streets running along X (incl. the avenue)
	constexpr float BlockHalfX = (CellX - StreetWidthNS) * 0.5f; // 1330
	constexpr float BlockHalfY = (CellY - StreetWidthEW) * 0.5f; // 600
	constexpr int32 LotsPerBlock = 3;
	constexpr float LotWidth = BlockHalfX * 2.0f / LotsPerBlock;
	// The hand-built board = 3 blocks wide (x -4330..4330) and the avenue plus one block row on each side (y -1650..1650, ending on the
	// outer edge of the E-W streets at y = +-1500). Everything outside is generated.
	constexpr float BoardHalfExtentX = 4330.0f;
	constexpr float BoardHalfExtentY = 1650.0f;

	LIVEATNINE_API TArray<FIntPoint> BuildBlockGrid(float ExtentUU);
	LIVEATNINE_API FVector2D BlockCenter(const FIntPoint& Grid);
	/** Centre of lot 0..LotsPerBlock-1 of a block (lots are laid out along X). */
	LIVEATNINE_API FVector2D LotCenter(const FIntPoint& Grid, int32 Lot);
	/** Candidate sidewalk points, nearest first, using the shared city street grid. */
	LIVEATNINE_API TArray<FVector2D> BuildSidewalkCandidates(const FVector2D& Focus, int32 MaxRings = 4);
	LIVEATNINE_API int32 RingIndex(const FIntPoint& Grid);
	LIVEATNINE_API bool IsBoardOverlap(const FVector2D& Center, const FVector2D& HalfExtent,
		const FVector2D& BoardHalfExtent = FVector2D(BoardHalfExtentX, BoardHalfExtentY));
	LIVEATNINE_API int32 DeterministicPick(int32 Seed, const FIntPoint& Grid, int32 ChoiceCount);
	LIVEATNINE_API bool ShouldPopulateBlock(int32 Seed, const FIntPoint& Grid);
	LIVEATNINE_API bool IsParkBlock(int32 Seed, const FIntPoint& Grid);
	LIVEATNINE_API float TowerHeightScale(int32 Ring);
	LIVEATNINE_API int32 EstimateInstanceCount(float ExtentUU, int32 Seed);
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
