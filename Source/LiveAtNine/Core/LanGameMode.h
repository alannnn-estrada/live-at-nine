// Minimal GameMode: wires Run <-> UI <-> world hotspots / event player (CONTRACTS RunState + BeatPlayback + Hotspot).
#pragma once

#include "CoreMinimal.h"
#include "Core/LanBroadcastCues.h"
#include "Core/LanEventRow.h"
#include "Core/LanTypes.h"
#include "GameFramework/GameModeBase.h"
#include "LanGameMode.generated.h"

class ILanBroadcastStage;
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

	/** Dev cheat (console: LanEvent <Id>): plays one event beat in the wide city view, without the run flow. */
	UFUNCTION(Exec)
	void LanEvent(FName Id);

	/** Dev cheat (console: LanEventTour rain,cat,... Seconds): plays the listed events one after another for screenshots. */
	UFUNCTION(Exec)
	void LanEventTour(const FString& CommaSeparatedIds, float SecondsEach);

private:
	class ALanReconPawn* GetReconPawn() const;
	void HandleStatsChanged(const FLanStats& Stats);
	void HandleBroadcastBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone);
	void StartBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone);
	void HandleBeatFinished(int32 BeatIndex);

	// T54 newscast sequencer: pure scripts (LanBroadcastCues) executed here; every stage call is null-safe.
	ILanBroadcastStage* GetStage() const;
	FVector DistrictFocus(FName District) const;
	void BeginIntro(int32 BeatIndex, const FLanEventRow& Row, ETone Tone);
	void RunScript(const FLanCueScript& Script);
	void ExecuteCue(const FLanCue& Cue);
	void ClearCues();
	void ResetStage();
	void FinishBeat(int32 BeatIndex);

	void TourStep();
	TArray<FName> TourIds;
	int32 TourIndex = 0;
	FTimerHandle TourTimer;

	FTimerHandle IntroTimer;
	FTimerHandle OutroTimer;
	FTimerHandle CueEndTimer;
	FTimerHandle CueStartTimer;
	TArray<FTimerHandle> CueTimers;
	TWeakObjectPtr<AActor> StageActor;
	FVector StreetFocus = FVector::ZeroVector;
	TArray<FName> PlayedIds;
	TArray<int32> PlayedIntensity;
	int32 PendingFinish = INDEX_NONE;   // beat finished while its cuts were still running
	bool bCueRunning = false;
	bool bOutroRunning = false;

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
