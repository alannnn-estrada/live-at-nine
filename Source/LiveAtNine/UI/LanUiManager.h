// Shows the right screen for the run phase. Setup (main/gameplay, e.g. in the GameMode):
//   auto* Ui = GetGameInstance()->GetSubsystem<ULanUiManager>();
//   Ui->SetView(RunSubsystem);   // ULanRunSubsystem implements ILanRunView
//   Ui->ShowTitle();
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/LanEventRow.h"
#include "Core/LanBroadcastStage.h"
#include "Engine/TimerHandle.h"
#include "Math/RandomStream.h"
#include "UI/LanBroadcastOverlay.h"
#include "UI/LanEditScreen.h"
#include "UI/LanScreens.h"
#include "LanUiManager.generated.h"

class FLanFpsHotkey;
class SLanFpsOverlay;
class UGameViewportClient;

/** Fired when a spoken line is presented. TextKey is the LanText key of the line ("reporter.<Day>.intro", "event.<id>.anchor", "anchor.generic.N"); Audio plays the matching clip. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanVoiceLine, FName /*TextKey*/);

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

	/** The newscast headline of a beat. Also used by the front-page ending, so it is static; it draws from Rng in a fixed order. */
	static FText BuildHeadline(const FLanEventRow& Row, ETone Tone, FRandomStream& Rng);
	static int32 HeadlineSeed(FName EventId, int32 BeatIndex, ETone Tone, int32 DayIndex);

	/**
	 * Reporter intro shown BEFORE beat 0 (the GameMode calls it when the broadcast starts and delays beat 0 by IntroSeconds; the manager never calls it).
	 * Headline = reporter.<Day>.intro (typewriter), ticker = "<ui.broadcast.live_report> - <reporter.<Day>.name>", feed reset like beat 0
	 * (meter 0, chat cleared), reporter badge shown, OnVoiceLine("reporter.<Day>.intro"). DayIndex is clamped to 1..7.
	 * PresentBeat() (any beat) ends the intro and overwrites it.
	 */
	void PresentIntro(int32 DayIndex);

	/**
	 * Studio broadcast caption (used by the broadcast sequencer): news lower-third with the line text (TextKey, en/es) as the
	 * headline and the speaker label (studio.label.anchor|expert|reporter|passerby) as the ticker, then fires OnVoiceLine(TextKey).
	 * Visible for Seconds (> 0) or SpeakLineSeconds(text length); auto-clears. A new SpeakLine replaces the current one;
	 * PresentBeat/PresentIntro cancel the auto-clear. Works in the Broadcast phase (content is cached for other screens).
	 */
	void SpeakLine(FName TextKey, ELanStageSpeaker Speaker, float Seconds = 0.f);
	/** Hides the SpeakLine caption now (empty headline + ticker collapse the lower-third). */
	void ClearLine();
	/** How long a line stays up: Seconds if > 0, else 0.06 s per character clamped to 2.5..9 s. */
	static float SpeakLineSeconds(int32 NumChars, float Seconds = 0.f)
	{
		return Seconds > 0.f ? Seconds : FMath::Clamp(static_cast<float>(NumChars) * 0.06f, 2.5f, 9.f);
	}

	/** Settings plumbing (volume callbacks etc.). Fullscreen defaults to UGameUserSettings. */
	FLanSettingsBinding SettingsBinding;

	/** Audio/motion hook: every click on any screen. */
	FOnLanUiFeedback OnFeedback;
	/** Broadcast overlay speed button (1 or 2). Main binds this to time dilation; Speed resets to 1 when the day's broadcast screen closes. */
	FOnLanUiSpeed OnSpeed;
	/** Audio hook: a voice line is being presented (reporter intro, anchor ticker line). Payload is its text key. */
	FOnLanVoiceLine OnVoiceLine;
	/** Text key of the anchor line the last PresentBeat announced (so the cue script can wait for it to finish). */
	FName GetLastAnchorKey() const { return LastAnchorKey; }

	/** Factory shared with the preview actor. */
	static TSubclassOf<ULanScreenBase> ClassFor(ELanUiScreen Screen);
	static ELanUiScreen ScreenForPhase(EDayPhase Phase);

private:
	FName LastAnchorKey;
	void Show(ELanUiScreen Screen);
	void ShowForPhase();
	/** F3: adds/removes the fps widget on the game viewport. */
	void ToggleFpsOverlay();
	void HandleViewChanged();
	/** Clears Pending feed + UsedChat and restores speed 1 (OnSpeed). Called on phase change into/out of Broadcast. */
	void ResetFeed();
	/** Clears the reporter intro state (badge, typewriter, font) in Pending and the live overlay. */
	void EndIntro();
	APlayerController* GetPC() const;
	void CancelLineTimer();

	FTimerHandle LineTimer;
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
