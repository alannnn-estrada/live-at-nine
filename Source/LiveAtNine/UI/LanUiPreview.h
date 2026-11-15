// Preview tooling: a fake ILanRunView with canned data + a placeable actor that shows any screen
// on it, so main can screenshot every screen without ULanRunSubsystem.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/LanRunView.h"
#include "UI/LanScreenBase.h"
#include "UI/LanEditScreen.h"
#if __has_include("Core/LanEventRow.h")
#include "Core/LanEventRow.h"
#endif
#include "LanUiPreview.generated.h"

/** Canned run state; intents mutate it and fire OnChanged, so the screens are fully clickable. */
UCLASS()
class ULanFakeRunView : public UObject, public ILanRunView
{
	GENERATED_BODY()

public:
	/** Reset to the canned state that makes `Screen` look good. */
	void PrepareFor(ELanUiScreen Screen);

	// ILanRunView
	virtual FOnLanRunChanged& OnChanged() override { return Changed; }
	virtual EDayPhase GetPhase() const override { return Phase; }
	virtual int32 GetDayIndex() const override { return Day; }
	virtual int32 GetQuota() const override { return Quota; }
	virtual int32 GetStrikes() const override { return Strikes; }
	virtual FName GetContractId() const override { return Contract; }
	virtual const FLanStats& GetStats() const override { return Stats; }
	virtual TArray<FName> GetHand() const override { return Hand; }
	virtual TArray<FName> GetSpice() const override { return Spice; }
	virtual FBeatPick GetSlot(int32 Slot) const override;
	virtual bool IsToneUnlocked(ETone Tone) const override;
	virtual bool CanGoLive() const override;
	virtual FBroadcastResult GetPreview() const override;
	virtual FBroadcastResult GetLastResult() const override { return Last; }
	virtual FLanEventRow GetEventRow(FName EventId) const override;
	virtual FName GetEndingId() const override { return Ending; }
	virtual bool IsPerfectWeek() const override { return bPerfectWeek; }
	virtual TArray<FLanDayRecord> GetHistory() const override;
	virtual int32 GetLockedSlot() const override { return LockedSlot; }
	virtual FName GetStolenClip() const override { return StolenClip; }
	virtual bool GetContractProgress(float& OutValue, float& OutTarget) const override;
	virtual void StartRun(FName ContractId) override;
	virtual void BeginRecon() override;
	virtual void FilmClip(FName EventId) override;
	virtual void EndRecon() override;
	virtual void PlaceCard(int32 Slot, FName EventId) override;
	virtual void SetTone(int32 Slot, ETone Tone) override;
	virtual void GoLive() override;
	virtual void SkipBroadcast() override;
	virtual void NextDay() override;

private:
	void EnsureRows();

	FOnLanRunChanged Changed;
	EDayPhase Phase = EDayPhase::Brief;
	int32 Day = 1;
	int32 Quota = 30;
	int32 Strikes = 3;
	FName Contract;
	FName Ending;
	bool bPerfectWeek = false;
	int32 LockedSlot = INDEX_NONE;
	FName StolenClip;
	FLanStats Stats;
	TArray<FName> Hand;
	TArray<FName> Spice;
	FBeatPick Slots[3];
	FBroadcastResult Last;
	TMap<FName, FLanEventRow> Rows;
};

UCLASS()
class ALanUiPreviewActor : public AActor
{
	GENERATED_BODY()

public:
	ALanUiPreviewActor();

	UPROPERTY(EditAnywhere, Category = "Preview")
	ELanUiScreen StartScreen = ELanUiScreen::Title;

	/** Edit screen preview: show the Day-1 tutorial overlay (fake data stays on its own day). Restarts at step 1 each time Edit is presented fresh. */
	UPROPERTY(EditAnywhere, Category = "Preview")
	bool bPreviewTutorial = false;

	UPROPERTY(EditAnywhere, Category = "Preview")
	bool bShowOnBeginPlay = true;

	/** Show a screen with fresh canned data (replaces the current one). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preview")
	void ShowScreen(ELanUiScreen Screen);

	/** Next screen in enum order (Title -> ... -> Credits -> Title). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preview")
	void CycleScreen();

	UFUNCTION(BlueprintCallable, Category = "Preview")
	void HideScreen();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Present(ELanUiScreen Screen);
	void HandleNavigate(ELanUiScreen Target);
	void HandleChanged();

	UPROPERTY()
	TObjectPtr<ULanFakeRunView> FakeView;

	UPROPERTY()
	TObjectPtr<ULanScreenBase> Current;

	ELanUiScreen CurrentId = ELanUiScreen::Title;
	ELanUiScreen ReturnTo = ELanUiScreen::Title;
	FLanTutorialState Tutorial;
	FDelegateHandle ChangedHandle;
	float FakeVolume[3] = { 1.f, 0.8f, 0.8f };
	bool bFakeFullscreen = false;
};
