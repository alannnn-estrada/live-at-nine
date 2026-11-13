// Minimal GameMode: wires Run <-> UI <-> world hotspots / event player (CONTRACTS RunState + BeatPlayback + Hotspot).
#pragma once

#include "CoreMinimal.h"
#include "Core/LanEventRow.h"
#include "Core/LanTypes.h"
#include "GameFramework/GameModeBase.h"
#include "LanGameMode.generated.h"

class ALanCityMood;
class ALanEventPlayer;
class ALanHotspot;
class ULanRunSubsystem;
class ULanUiManager;

UCLASS()
class LIVEATNINE_API ALanGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALanGameMode();

protected:
	virtual void StartPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void WireWorld(ULanRunSubsystem* Run);
	void Unwire();

	void HandleHotspotClicked(FName EventId);
	void HandleClipFilmed(FName EventId);
	void HandlePhaseChanged(EDayPhase NewPhase);

public:
	/** Dev cheat (console: LanMood Fear Trust Catness Buzz): drives the CityMood directly to preview the world response. */
	UFUNCTION(Exec)
	void LanMood(float Fear, float Trust, float Catness, float Buzz);

private:
	class ALanReconPawn* GetReconPawn() const;
	void HandleStatsChanged(const FLanStats& Stats);
	void HandleBroadcastBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone);
	void StartBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone);
	void HandleBeatFinished(int32 BeatIndex);

	FTimerHandle IntroTimer;

	UPROPERTY(Transient)
	TObjectPtr<ULanRunSubsystem> RunSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<ULanUiManager> UiManager;

	UPROPERTY(Transient)
	TObjectPtr<ALanEventPlayer> EventPlayer;

	UPROPERTY(Transient)
	TObjectPtr<ALanCityMood> CityMood;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALanHotspot>> Hotspots;

	FDelegateHandle ClipFilmedHandle;
	FDelegateHandle PhaseChangedHandle;
	FDelegateHandle StatsChangedHandle;
	FDelegateHandle BroadcastBeatHandle;
	FDelegateHandle BeatFinishedHandle;
};
