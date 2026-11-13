// Shows the right screen for the run phase. Setup (main/gameplay, e.g. in the GameMode):
//   auto* Ui = GetGameInstance()->GetSubsystem<ULanUiManager>();
//   Ui->SetView(RunSubsystem);   // ULanRunSubsystem implements ILanRunView
//   Ui->ShowTitle();
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/LanEventRow.h"
#include "UI/LanBroadcastOverlay.h"
#include "UI/LanEditScreen.h"
#include "UI/LanScreens.h"
#include "LanUiManager.generated.h"

class FLanFpsHotkey;
class SLanFpsOverlay;
class UGameViewportClient;

UCLASS()
class ULanUiManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The run state to render (not owned). Pass nullptr to detach. */
	void SetView(ILanRunView* InView);
	ILanRunView* GetView() const { return View; }

	void ShowTitle() { Navigate(ELanUiScreen::Title); }
	/** Esc handler for main: opens Settings, or closes it again. */
	void TogglePause();
	void Navigate(ELanUiScreen Target);
	void HideAll();
	ELanUiScreen GetCurrentScreen() const { return CurrentId; }

	// Broadcast content (cached, so calls before the overlay exists are not lost).
	void SetHeadline(const FText& Text);
	void SetTicker(const FText& Text);
	/** Rating 0..100. bAnimate: the overlay eases toward it instead of jumping. */
	void SetMeter(float Rating, bool bAnimate = false);
	void PushChat(const FText& Text, int32 Segment = -1);
	void ClearChat();

	/**
	 * Fills the whole broadcast feed for one beat (headline, ticker, meter, 1-2 chat bubbles). WIRING (main, LanGameMode):
	 *   RunSubsystem->OnBroadcastBeat.AddUObject(this, &ALanGameMode::HandleBroadcastBeat);
	 *   void ALanGameMode::HandleBroadcastBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone)
	 *   { GetGameInstance()->GetSubsystem<ULanUiManager>()->PresentBeat(BeatIndex, Row, Tone); }
	 * Row must be the resolved row OnBroadcastBeat already passes. BeatIndex 0 resets the feed (new broadcast);
	 * any phase change into or out of Broadcast resets it too (independent of the visible screen; Pause/Settings keep it). Needs SetView() so it can
	 * read GetPreview() (meter + chat segments).
	 * Text keys: headline.tpl.1-12, reaction.<fear|cute|outrage|humor>.1-10, district.<downtown|harbor|suburb>,
	 * anchor.generic.1-6 (when the event has no AnchorLine), chat.<families|skeptics|thrill>.<low|mid|high>.1-6.
	 */
	void PresentBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone);

	/** Settings plumbing (volume callbacks etc.). Fullscreen defaults to UGameUserSettings. */
	FLanSettingsBinding SettingsBinding;

	/** Audio/motion hook: every click on any screen. */
	FOnLanUiFeedback OnFeedback;
	/** Broadcast overlay speed button (1 or 2). Main binds this to time dilation; Speed resets to 1 when the day's broadcast screen closes. */
	FOnLanUiSpeed OnSpeed;

	/** Factory shared with the preview actor. */
	static TSubclassOf<ULanScreenBase> ClassFor(ELanUiScreen Screen);
	static ELanUiScreen ScreenForPhase(EDayPhase Phase);

private:
	void Show(ELanUiScreen Screen);
	void ShowForPhase();
	/** F3: adds/removes the fps widget on the game viewport. */
	void ToggleFpsOverlay();
	void HandleViewChanged();
	/** Clears Pending feed + UsedChat and restores speed 1 (OnSpeed). Called on phase change into/out of Broadcast. */
	void ResetFeed();
	APlayerController* GetPC() const;

	ILanRunView* View = nullptr;
	EDayPhase LastPhase = EDayPhase::Brief;
	FDelegateHandle ChangedHandle;
	bool bRunActive = false;
	ELanUiScreen CurrentId = ELanUiScreen::Title;
	bool bHasCurrent = false;
	FLanBroadcastData Pending;
	/** Day-1 Edit tutorial; re-armed whenever a run starts (phase enters Brief on day 1). */
	FLanTutorialState Tutorial;
	/** Chat keys already shown in the current broadcast (no repeats while unused ones remain). */
	TSet<FName> UsedChat;

	TSharedPtr<FLanFpsHotkey> FpsHotkey;
	TSharedPtr<SLanFpsOverlay> FpsWidget;
	TWeakObjectPtr<UGameViewportClient> FpsViewport;

	UPROPERTY()
	TObjectPtr<ULanScreenBase> Current;
};
