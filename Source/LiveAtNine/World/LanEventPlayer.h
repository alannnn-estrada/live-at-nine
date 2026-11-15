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
class USkeletalMeshComponent;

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

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> ActiveFizzAltPool;

	FLanEventRow ActiveRow;
	EEventPattern ActivePattern = EEventPattern::Pop;
	FVector ActiveCenter = FVector::ZeroVector;
	int32 ActiveBeatIndex = INDEX_NONE;
	int32 ActiveCount = 0;
	int32 ActivePrimaryCount = 0;
	int32 ActiveDarkCount = 0;
	int32 ActiveAuxCount = 0;
	int32 ActiveFizzCount = 0;
	int32 ActiveFizzAltCount = 0;
	float ActiveElapsed = 0.0f;
	/** Signed distance from the mesh pivot to its lowest point, in mesh units, for exact grounding. */
	float ActiveMeshLift = 0.0f;
	float ActiveGroundZ = 16.0f; // top of the road deck, or the roof top for the cat
	float ActiveShapeScale = 1.0f;
	/** Multiplies every instance: cat events swap in a model whose size differs from the one the sizes were tuned for. */
	float ActiveMeshNormalize = 1.0f;

	/** Blackout: the sun and sky light are dimmed in flickers; the original intensities are kept here and restored when the beat stops. */
	void DimWorldLights(float Factor);
	void RestoreWorldLights();
	TMap<TWeakObjectPtr<class ULightComponent>, float> DimmedLights;
	bool bBeatActive = false;

	/** A real city actor the tornado picks up (tag "Liftable"); it spirals around the funnel and is put back at the end of the beat. */
	struct FLiftItem
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<class ULanAmbientMotion> Ambient;
		FTransform Home;
		FVector AirLocation = FVector::ZeroVector;
		FQuat AirRotation = FQuat::Identity;
		float GrabTime = -1.0f;
		float ReleaseTime = 0.0f;
		float StartRadius = 0.0f;
		float StartAngle = 0.0f;
		float OrbitRadius = 150.0f;
		float MaxLift = 500.0f;
		float Omega = 2.0f;
		float Phase = 0.0f;
	};
	TArray<FLiftItem> LiftItems;
	void GatherLiftables();
	void UpdateLift(const FVector& FunnelWorld, float EventScale);
	void RestoreLift();
	void ApplyMeshyMaterial(UInstancedStaticMeshComponent* Pool, const TCHAR* Kind) const;
	void ApplyTripoMaterial(UInstancedStaticMeshComponent* Pool, const TCHAR* Kind) const;
	void SetPedestrianFocus(bool bActive) const;
	bool IsPropLocationClear(const FVector& Location, float Radius) const;
	TArray<FTransform> FrameTransforms;
	TArray<FTransform> AuxTransforms;
	TArray<FTransform> FizzTransforms;
	TArray<FTransform> FizzAltTransforms;
	// Flying junk / flood floaters: one extra instanced pool per Tripo prop beyond the primary + aux pools.
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> ExtraPools;
	TArray<TArray<FTransform>> ExtraTransforms;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> CrowdWalkers;
	TArray<uint8> CrowdWalkerReady;
	TArray<float> CrowdWalkerYaw;
	TArray<int32> CrowdStaticCounts;
	bool bFlyingProps = false;
	bool bFloodProps = false;
	bool bCrowdProps = false;
	void HideExtraPools();
	void EnsureCrowdWalkers();
	void HideCrowdWalkers();
	TArray<float> TrafficOccupiedX;

	UInstancedStaticMeshComponent* EnsurePool(FName PoolKey, UStaticMesh* Mesh);
	UStaticMesh* ResolveMesh(FName MeshKey) const;
	void ApplyToneTint(UInstancedStaticMeshComponent* Pool, ETone Tone) const;
	/** Composite props are authored in world units; ApplyTransforms multiplies by PropScale, so divide it out first. */
	void UnscaleProps(TArray<FTransform>& Transforms) const;
	void SetPoolTint(UInstancedStaticMeshComponent* Pool, const FLinearColor& Color) const;
	void ApplyTransforms(UInstancedStaticMeshComponent* Pool, const TArray<FTransform>& Transforms, float EventScale, bool bMarkRenderStateDirty, bool bApplyMeshLift = true) const;
	void UpdatePattern();
	void ApplyCameraShake() const;
	static FLinearColor ToneColor(ETone Tone);
};
