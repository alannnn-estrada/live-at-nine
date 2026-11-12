#pragma once

#include "CoreMinimal.h"
#include "Core/LanTypes.h"
#include "GameFramework/Actor.h"
#include "LanCityMood.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class USceneComponent;

UCLASS()
class LIVEATNINE_API ALanCityMood : public AActor
{
	GENERATED_BODY()

public:
	ALanCityMood();

	UPROPERTY(EditAnywhere, Category = "City Mood")
	TMap<FName, TSoftObjectPtr<UStaticMesh>> MeshByKey;

	UPROPERTY(EditAnywhere, Category = "City Mood")
	TArray<FVector> RoofAnchors;

	UPROPERTY(EditAnywhere, Category = "City Mood")
	TArray<FVector> SignAnchors;

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector GiantCatLocation = FVector(0.0f, 0.0f, 250.0f);

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector BlimpLocation = FVector(0.0f, 0.0f, 900.0f);

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector FearLayerLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City Mood")
	float CurrentFearTint = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "City Mood")
	void Apply(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static int32 CatsOnRoofs(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool ShowGiantCat(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static float FearTint(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool ShowBlimp(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool TrustSigns(const FLanStats& Stats);

private:
	UPROPERTY(VisibleAnywhere, Category = "City Mood")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	int32 AppliedCats = INDEX_NONE;
	bool bAppliedGiantCat = false;
	bool bAppliedBlimp = false;
	bool bAppliedTrustSigns = false;
	bool bHasApplied = false;

	UInstancedStaticMeshComponent* EnsurePool(FName PoolKey);
	UStaticMesh* ResolveMesh(FName MeshKey) const;
	void UpdateCats(int32 Count);
	void UpdateSigns(bool bHighTrust);
	void UpdateFearLayer(float Amount);
	void SetPoolEnabled(FName PoolKey, bool bEnabled);
	void SetPoolScalar(FName PoolKey, FName Parameter, float Value);
};
