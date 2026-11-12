// Run state machine: CONTRACTS "RunState" + "RunView". Brief -> Recon -> Edit -> Broadcast -> Debrief -> (next day | Ending).
// All numbers come from FLanTables (Content/_Game/Data/*.csv). UI calls the intents and subscribes; world subscribes to
// OnBroadcastBeat and reports NotifyBeatFinished(BeatIndex).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/LanTypes.h"
#include "Core/LanTables.h"
#include "Core/LanRunView.h"
#include "LanRunSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanPhaseChanged, EDayPhase);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanStatsChanged, const FLanStats&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanClipFilmed, FName /*EventId*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnLanBroadcastBeat, int32 /*BeatIndex*/, const FLanEventRow& /*resolved*/, ETone);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanDayResult, const FBroadcastResult&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanRunEnded, FName /*EndingId*/);

/** Pure complication modifiers (CONTRACTS v1.2). Applied to a calculator result before the quota check. */
namespace LanRunMath
{
	/** Day-7 finale: scale Rating / SegmentRating / BeatRating by Mult (not stat deltas). */
	LIVEATNINE_API void ApplyFinaleRatingWeight(FBroadcastResult& R, float Mult);
	/** Boss ZoomPop day: scale Rating / SegmentRating / BeatRating and Buzz delta by Mult. */
	LIVEATNINE_API void ApplyZoomPopBossMult(FBroadcastResult& R, float Mult);
}

UCLASS()
class LIVEATNINE_API ULanRunSubsystem : public UGameInstanceSubsystem, public ILanRunView
{
	GENERATED_BODY()

public:
	// --- RunState delegates
	FOnLanPhaseChanged OnPhaseChanged;
	FOnLanStatsChanged OnStatsChanged;
	FOnLanClipFilmed OnClipFilmed;
	FOnLanBroadcastBeat OnBroadcastBeat;
	FOnLanDayResult OnDayResult;
	FOnLanRunEnded OnRunEnded;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// --- ILanRunView
	virtual FOnLanRunChanged& OnChanged() override { return ChangedDelegate; }
	virtual EDayPhase GetPhase() const override { return Phase; }
	virtual int32 GetDayIndex() const override { return Day; }
	virtual int32 GetQuota() const override;
	virtual int32 GetStrikes() const override { return Strikes; }
	virtual FName GetContractId() const override { return ContractId; }
	virtual const FLanStats& GetStats() const override { return Stats; }
	virtual TArray<FName> GetHand() const override { return Hand; }
	virtual TArray<FName> GetSpice() const override { return Spice; }
	virtual FBeatPick GetSlot(int32 Slot) const override;
	virtual bool IsToneUnlocked(ETone Tone) const override;
	virtual bool CanGoLive() const override;
	virtual FBroadcastResult GetPreview() const override { return ComputeResult(false); }
	virtual FBroadcastResult GetLastResult() const override { return LastResult; }
	virtual FLanEventRow GetEventRow(FName EventId) const override;
	virtual FName GetEndingId() const override { return EndingId; }
	virtual bool IsPerfectWeek() const override { return bPerfectWeek; }

	virtual void StartRun(FName InContractId) override;
	virtual void BeginRecon() override;
	virtual void FilmClip(FName EventId) override;
	virtual void EndRecon() override;
	virtual void PlaceCard(int32 Slot, FName EventId) override;
	virtual void SetTone(int32 Slot, ETone Tone) override;
	virtual void GoLive() override;
	virtual void NextDay() override;

	// --- Beyond ILanRunView (subsystem-only; see report: candidates for the contract)
	/** World reports a finished beat (ALanEventPlayer::OnBeatFinished). Stale / out-of-order indices are ignored. */
	void NotifyBeatFinished(int32 BeatIndex);
	/** Skip / timeout path: jumps from Broadcast straight to Debrief. */
	void SkipBroadcast();
	/** Same as StartRun with a fixed seed (reproducible deck + noise). StartRun picks a random seed. */
	void StartRunSeeded(FName InContractId, int32 Seed);
	/** Slot whose tone is locked today (complication locked_tone), INDEX_NONE if none. Its tone is fixed. */
	int32 GetLockedSlot() const { return LockedSlot; }
	/** Clip taken by the rival today (complication rival_steals_clip), NAME_None if none. */
	FName GetStolenClip() const { return StolenClip; }
	/** Current contract: stat value and target (Debrief progress bar). False if no run / unknown contract. */
	bool GetContractProgress(float& OutValue, float& OutTarget) const;
	/** Tests: swap the tables (no disk) and reset the run. */
	void InitForTest(const FLanTables& InTables);
	const FLanTables& GetTables() const { return Tables; }

private:
	FLanTables Tables;
	FOnLanRunChanged ChangedDelegate;

	EDayPhase Phase = EDayPhase::Brief;
	int32 Day = 1;
	int32 Strikes = 0;
	FName ContractId;
	FLanStats Stats;
	int32 RunSeed = 0;
	int32 CatBeatsSoFar = 0;
	bool bPerfectWeek = true;
	bool bRunActive = false;
	int32 PhaseNotifyDepth = 0;

	TArray<FName> Clips;
	TArray<FName> Hand;
	TArray<FName> Spice;
	FBeatPick Slots[LanConst::NumBeats];
	int32 LockedSlot = INDEX_NONE;
	FName StolenClip;
	int32 CurrentBeat = 0;
	FBroadcastResult LastResult;
	FName EndingId;

	int32 DaySeed() const;
	const FLanDayRow* DayRow() const;
	FName ComplicationKind() const;
	int32 NumDays() const { return Tables.Days.Num(); }
	bool SlotInRange(int32 Slot) const { return Slot >= 0 && Slot < LanConst::NumBeats; }
	void ResetDay();
	void BuildHand();
	FBroadcastResult ComputeResult(bool bNoise) const;
	void PlayBeat(int32 BeatIndex);
	void EnterDebrief();
	void EnterEnding();
	void SetPhase(EDayPhase NewPhase);
};
