// Shows the right screen for the run phase. Setup (main/gameplay, e.g. in the GameMode):
//   auto* Ui = GetGameInstance()->GetSubsystem<ULanUiManager>();
//   Ui->SetView(RunSubsystem);   // ULanRunSubsystem implements ILanRunView
//   Ui->ShowTitle();
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UI/LanBroadcastOverlay.h"
#include "UI/LanScreens.h"
#include "LanUiManager.generated.h"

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
	void SetMeter(float Rating);
	void PushChat(const FText& Text, int32 Segment = -1);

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
	void HandleViewChanged();
	APlayerController* GetPC() const;

	ILanRunView* View = nullptr;
	FDelegateHandle ChangedHandle;
	bool bRunActive = false;
	ELanUiScreen CurrentId = ELanUiScreen::Title;
	bool bHasCurrent = false;
	FLanBroadcastData Pending;

	UPROPERTY()
	TObjectPtr<ULanScreenBase> Current;
};
