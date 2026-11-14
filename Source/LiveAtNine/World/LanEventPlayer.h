#pragma once

#include "CoreMinimal.h"
#include "Core/LanEventRow.h"
#include "Core/LanTypes.h"
#include "GameFramework/Actor.h"
#include "LanEventPlayer.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class USceneComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanBeatFinished, int32);

UCLASS()
class LIVEATNINE_API ALanEventPlayer : public AActor
{
	GENERATED_BODY()

public:
	ALanEventPlayer();

	UPROPERTY(EditAnywhere, Category = "Event Player")
	TMap<FName, TSoftObjectPtr<UStaticMesh>> MeshByKey;

	UPROPERTY(EditAnywhere, Category = "Event Player")
	TMap<FName, FVector> DistrictCenters;

	/** Master toy material (params Color, Tint). Every pool gets a dynamic instance of it tinted by the beat's tone. */
	UPROPERTY(EditAnywhere, Category = "Event Player")
	TObjectPtr<UMaterialInterface> ToneMaterial;

	/** Uniform size multiplier for event props (they read small from the Recon/Broadcast camera at 1.0). */
	UPROPERTY(EditAnywhere, Category = "Event Player", meta = (ClampMin = "0.1"))
	float PropScale = 2.2f;

	FOnLanBeatFinished OnBeatFinished;

	void PlayBeat(const FLanEventRow& Row, ETone Tone, int32 BeatIndex);
	void StopAll();
	bool GetDistrictCenter(FName District, FVector& Out) const;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Event Player")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> ActivePool;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> ActiveAuxPool;

	FLanEventRow ActiveRow;
	EEventPattern ActivePattern = EEventPattern::Pop;
	FVector ActiveCenter = FVector::ZeroVector;
	int32 ActiveBeatIndex = INDEX_NONE;
	int32 ActiveCount = 0;
	int32 ActivePrimaryCount = 0;
	int32 ActiveDarkCount = 0;
	int32 ActiveAuxCount = 0;
	float ActiveElapsed = 0.0f;
	bool bBeatActive = false;
	TArray<FTransform> FrameTransforms;
	TArray<FTransform> AuxTransforms;

	UInstancedStaticMeshComponent* EnsurePool(FName PoolKey, UStaticMesh* Mesh);
	UStaticMesh* ResolveMesh(FName MeshKey) const;
	void ApplyToneTint(UInstancedStaticMeshComponent* Pool, ETone Tone) const;
	/** Composite props are authored in world units; ApplyTransforms multiplies by PropScale, so divide it out first. */
	void UnscaleProps(TArray<FTransform>& Transforms) const;
	void SetPoolTint(UInstancedStaticMeshComponent* Pool, const FLinearColor& Color) const;
	void ApplyTransforms(UInstancedStaticMeshComponent* Pool, const TArray<FTransform>& Transforms, float EventScale, bool bMarkRenderStateDirty) const;
	void UpdatePattern();
	void ApplyCameraShake() const;
	static FLinearColor ToneColor(ETone Tone);
};
