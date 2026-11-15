#pragma once

#include "CoreMinimal.h"
#include "Core/LanTypes.h"
#include "GameFramework/Actor.h"
#include "LanCityMood.generated.h"

class UInstancedStaticMeshComponent;
class ULanAmbientMotion;
class UStaticMesh;
class USceneComponent;
class ULanPedestriansComponent;
class AExponentialHeightFog;
class APostProcessVolume;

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
	TArray<FVector> CatAnchors;

	UPROPERTY(EditAnywhere, Category = "City Mood")
	TArray<FVector> SignAnchors;

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector GiantCatLocation = FVector(0.0f, 1450.0f, 600.0f);

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector GiantCatScale = FVector(12.0f);

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector BlimpLocation = FVector(0.0f, 0.0f, 900.0f);

	UPROPERTY(EditAnywhere, Category = "City Mood")
	FVector FearLayerLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City Mood")
	float CurrentFearTint = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "City Mood")
	void Apply(const FLanStats& Stats);

	void BuildRoofCatAnchors(TArray<FVector>& OutAnchors) const;

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static int32 CatsOnRoofs(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static float CatScale(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool ShowGiantCat(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static float FearTint(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static float FogDensity(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static FLinearColor FearFogColor(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static float FearVignette(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static float FearSaturation(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool ShowBlimp(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool BlimpDrifts(const FLanStats& Stats);

	UFUNCTION(BlueprintPure, Category = "City Mood")
	static bool TrustSigns(const FLanStats& Stats);

	/** Pure hop helpers kept separate so the motion remains cheap and testable. */
	static float CatHopHeight(float Elapsed, float Phase, float Duration, float Amplitude = 18.0f);

	static FVector CatHopScale(float Elapsed, float Phase, float Duration);

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "City Mood")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "City Mood")
	TObjectPtr<ULanPedestriansComponent> Pedestrians;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ULanAmbientMotion>> AmbientMotions;

	int32 AppliedCats = INDEX_NONE;
	bool bAppliedGiantCat = false;
	bool bAppliedBlimp = false;
	bool bAppliedTrustSigns = false;
	bool bAppliedTrustHigh = false;
	bool bHasApplied = false;
	bool bTargetGiantCat = false;
	bool bTargetBlimp = false;
	bool bTargetBlimpDrift = false;
	bool bAmbientScanned = false;
	bool bEnvironmentSearched = false;
	bool bHasOriginalFog = false;
	bool bHasOriginalPostProcess = false;
	float TargetFearTint = 0.0f;
	float TargetFogDensity = 0.004f;
	FLinearColor TargetFearColor = FLinearColor(0.90f, 0.62f, 0.36f);
	float TargetFearVignette = 0.35f;
	float TargetFearSaturation = 1.0f;
	float TargetCatScale = 1.0f;
	float GiantCatVisibility = 0.0f;
	float BlimpVisibility = 0.0f;
	float TrustSignVisibility = 0.0f;
	float BlimpDriftTime = 0.0f;
	float OriginalFogDensity = 0.0f;
	FLinearColor OriginalFogColor = FLinearColor::White;
	float OriginalVignette = 0.0f;
	FVector4 OriginalSaturation = FVector4(1.0f, 1.0f, 1.0f, 1.0f);
	bool bOriginalVignetteOverride = false;
	bool bOriginalSaturationOverride = false;
	int32 TargetCatCount = 0;
	TArray<FTransform> CatTransforms;
	TArray<float> CatScales;
	TArray<float> CatHopCooldowns;
	TArray<float> CatHopElapsed;
	TArray<float> CatHopDurations;
	TArray<float> CatHopPhases;
	TWeakObjectPtr<AExponentialHeightFog> FogActor;
	TWeakObjectPtr<APostProcessVolume> PostProcessVolume;

	UInstancedStaticMeshComponent* EnsurePool(FName PoolKey);
	static const TCHAR* TripoModelFor(FName MeshKey);
	UStaticMesh* ResolveMesh(FName MeshKey) const;
	void UpdateCats(int32 Count);
	void UpdateSigns(bool bShowSigns, bool bHighTrust);
	void SetPoolScalar(FName PoolKey, FName Parameter, float Value);
	void BuildCatTransforms();
	void CacheEnvironment();
	void ApplyFearEnvironment(float Blend);
	void RestoreEnvironment();
	void UpdateAnimatedPools(float DeltaSeconds);
	void ScanAmbientMotionActors();
};
