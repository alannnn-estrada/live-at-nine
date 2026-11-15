// ILanRunView: CONTRACTS "RunView v1". Pure interface; ULanRunSubsystem (T2) implements it, UI codes against it.
#pragma once

#include "CoreMinimal.h"
#include "Core/LanTypes.h"
#include "Core/LanEventRow.h"

DECLARE_MULTICAST_DELEGATE(FOnLanRunChanged); // fired on ANY state change (phase, stats, hand, slots, result)

class ILanRunView
{
public:
	virtual ~ILanRunView() = default;

	virtual FOnLanRunChanged& OnChanged() = 0;

	// read
	virtual EDayPhase GetPhase() const = 0;
	virtual int32 GetDayIndex() const = 0;                 // 1-based
	virtual int32 GetQuota() const = 0;
	virtual int32 GetStrikes() const = 0;                  // remaining pink slips (3..0)
	virtual FName GetContractId() const = 0;
	virtual const FLanStats& GetStats() const = 0;
	virtual TArray<FName> GetHand() const = 0;             // event ids (clips + dealt)
	virtual TArray<FName> GetSpice() const = 0;            // joker ids available today
	virtual FBeatPick GetSlot(int32 Slot) const = 0;       // EventId == NAME_None when empty
	virtual bool IsToneUnlocked(ETone Tone) const = 0;
	virtual bool CanGoLive() const = 0;
	virtual FBroadcastResult GetPreview() const = 0;       // uses current slots, noise 0
	virtual FBroadcastResult GetLastResult() const = 0;    // after Broadcast
	virtual FLanEventRow GetEventRow(FName EventId) const = 0;
	virtual FName GetEndingId() const = 0;
	virtual TArray<FLanDayRecord> GetHistory() const { return TArray<FLanDayRecord>(); } // aired days so far (front-page ending)
	virtual bool IsPerfectWeek() const = 0;                // all days passed quota, no strike (shows ending.perfect.line)
	virtual int32 GetLockedSlot() const = 0;               // locked-tone day slot, INDEX_NONE if none
	virtual FName GetStolenClip() const = 0;               // rival_steals_clip, NAME_None if none
	/** Contract progress for the Debrief bar. False if no run / unknown contract. */
	virtual bool GetContractProgress(float& OutValue, float& OutTarget) const = 0;

	// intents (same semantics as the RunState API)
	// Local progress (saved at the start of every day). Defaults: no saving.
	virtual bool HasSavedRun() const { return false; }
	virtual int32 GetSavedDay() const { return 0; }
	virtual bool ContinueRun() { return false; }           // load the saved day; false if none / invalid
	virtual void AbandonRun() {}                           // leave the run for the main menu (the save stays)

	virtual void StartRun(FName ContractId) = 0;
	virtual void BeginRecon() = 0;
	virtual void FilmClip(FName EventId) = 0;               // EventId of the clicked hotspot (D10)
	virtual void EndRecon() = 0;                           // Recon -> Edit (Skip button, or after the last clip)
	virtual void PlaceCard(int32 Slot, FName EventId) = 0; // NAME_None clears the slot
	virtual void SetTone(int32 Slot, ETone Tone) = 0;
	virtual void GoLive() = 0;
	virtual void SkipBroadcast() = 0;                      // Broadcast -> Debrief (skip / timeout)
	virtual void NextDay() = 0;
};
