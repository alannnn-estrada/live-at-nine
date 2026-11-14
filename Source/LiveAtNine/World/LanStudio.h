#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/LanBroadcastStage.h"
#include "LanStudio.generated.h"

class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UMaterialInterface;

namespace LanStudioTuning
{
	constexpr float DefaultWorldX = 70000.0f;
	constexpr float GroundZ = 18.0f;
}

namespace LanStudioMotion
{
	struct FLanStudioGesture
	{
		float NodDegrees = 0.0f;
		float LeanUU = 0.0f;
		float SwayDegrees = 0.0f;
		float BounceUU = 0.0f;
	};

	LIVEATNINE_API FLanStudioGesture GestureAt(float TimeSeconds, bool bTalking, bool bReduceMotion);
}

UCLASS()
class LIVEATNINE_API ALanStudio : public AActor, public ILanBroadcastStage
{
	GENERATED_BODY()

public:
	ALanStudio();

	UPROPERTY(EditAnywhere, Category = "Studio")
	FVector DefaultWorldLocation = FVector(LanStudioTuning::DefaultWorldX, 0.0f, 0.0f);

	virtual void CutToStudio(bool bExpertOnCamera) override;
	virtual void CutToStreet(const FVector& EventFocus, int32 PasserbyIndex) override;
	virtual void CutToCity() override;
	virtual void SetSpeaker(ELanStageSpeaker Speaker, bool bTalking) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	static constexpr int32 AnchorIndex = 0;
	static constexpr int32 ExpertIndex = 1;
	static constexpr int32 ReporterIndex = 2;
	static constexpr int32 CameramanIndex = 3;
	static constexpr int32 PasserbyStartIndex = 4;
	static constexpr int32 CharacterCount = 7;

	UPROPERTY(VisibleAnywhere, Category = "Studio")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> CharacterRoots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CharacterBodies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CharacterHeads;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> SetComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> SetLights;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> StreetMic;

	TArray<FVector> CharacterBaseLocations;
	TArray<FRotator> CharacterBaseRotations;
	TArray<float> CharacterGroundOffsets;
	TArray<float> CharacterPhases;
	TArray<bool> CharacterTalking;
	ELanStageSpeaker CurrentSpeaker = ELanStageSpeaker::None;
	bool bSpeakerTalking = false;
	bool bStageVisible = false;
	bool bBuilt = false;
	float MotionTime = 0.0f;
	int32 ActivePasserbyIndex = 0;
	float ShotElapsed = 0.0f;
	float ShotPushDuration = 0.0f;
	float ShotStartFov = 55.0f;
	float ShotEndFov = 48.0f;
	bool bShotReduceMotion = false;
	int32 StreetInterviewNumber = -1;
	bool bPasserbyWalking = false;
	bool bPasserbyWalkingOut = false;
	FVector PasserbyWalkStart = FVector::ZeroVector;
	FVector PasserbyWalkTarget = FVector::ZeroVector;
	FVector StreetInterviewDirection = FVector::ForwardVector;
	bool bStreetInterview = false;
	float PasserbyWalkElapsed = 0.0f;
	float PasserbyWalkDuration = 1.15f;
	bool bReporterNodding = false;
	float ReporterNodElapsed = 0.0f;

	void BuildSet();
	UStaticMeshComponent* AddBox(const FName& Name, const FVector& Location, const FVector& Size, const FLinearColor& Color,
		const FRotator& Rotation = FRotator::ZeroRotator, bool bEmissive = false);
	void AddLight(const FName& Name, const FVector& Location, const FLinearColor& Color, float Intensity);
	void AddCharacter(int32 Index, const FName& MeshKey, const FVector& Location, const FRotator& Rotation, const FLinearColor& Tint);
	void ApplyCharacterModel(int32 Index, const FName& MeshKey, const FLinearColor& Tint);
	UMaterialInterface* MakeMaterial(const FLinearColor& Color, bool bEmissive);
	UMaterialInterface* MakeCharacterMaterial(const FName& MeshKey, const FLinearColor& Tint);
	void SetSetVisible(bool bVisible);
	void SetCharacterVisible(int32 Index, bool bVisible);
	void SetCharacterWorldPose(int32 Index, const FVector& Location, const FRotator& Rotation);
	void StartShot(float StartFov, float EndFov, float PushSeconds);
	FVector FindFreeReporterLocation(const FVector& EventFocus, FVector& OutInterviewDirection) const;
	bool IsStreetSpotFree(const FVector& Location, float ClearanceUU = 120.0f) const;
	FVector ResolveCameraLocation(const FVector& Target, const FVector& DesiredLocation) const;
	float HighestNearbyRoofZ(const FVector& Focus) const;
	FName PasserbyMeshFor(int32 PasserbyIndex) const;
	class ALanReconPawn* FindReconPawn() const;
};
