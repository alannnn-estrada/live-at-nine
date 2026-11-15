#include "UI/LanUiManager.h"

#include "Core/LanSettings.h"
#include "Core/LanText.h"
#include "Math/RandomStream.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Containers/Ticker.h"
#include "TimerManager.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/LanFpsOverlay.h"
#include "GameFramework/PlayerController.h"
#include "UI/LanEditScreen.h"

void ULanUiManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ULanSettings::Get()->ApplyAll();
	SettingsBinding.GetVolume = [](int32 Bus) -> float
	{
		const ULanSettings* S = ULanSettings::Get();
		switch (Bus)
		{
		case 0: return S->MasterVolume;
		case 1: return S->MusicVolume;
		case 2: return S->SfxVolume;
		default: return 1.f;
		}
	};
	SettingsBinding.SetVolume = [](int32 Bus, float Value)
	{
		ULanSettings* S = ULanSettings::Get();
		switch (Bus)
		{
		case 0: S->SetMasterVolume(Value); break;
		case 1: S->SetMusicVolume(Value); break;
		case 2: S->SetSfxVolume(Value); break;
		default: return;
		}
		S->Save();
	};
	SettingsBinding.OnLanguageChanged = [](ELanLanguage Language)
	{
		ULanSettings* S = ULanSettings::Get();
		S->SetLanguage(Language);
		S->Save();
	};
	SettingsBinding.GetFullscreen = []() -> bool
	{
		const ULanSettings* S = ULanSettings::Get();
		return S && S->GetFullscreenMode() != EWindowMode::Windowed;
	};
	SettingsBinding.SetFullscreen = [](bool bFull)
	{
		if (ULanSettings* S = ULanSettings::Get())
		{
			S->SetFullscreenMode(bFull ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
			S->ApplySettings(false);
			S->Save();
		}
	};

	if (FSlateApplication::IsInitialized() && !IsRunningDedicatedServer() && !IsRunningCommandlet())
	{
		FpsHotkey = MakeShared<FLanFpsHotkey>();
		FpsHotkey->OnToggle.BindUObject(this, &ULanUiManager::ToggleFpsOverlay);
		FSlateApplication::Get().RegisterInputPreProcessor(FpsHotkey);
	}
}

void ULanUiManager::Deinitialize()
{
	if (FpsHotkey.IsValid())
	{
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().UnregisterInputPreProcessor(FpsHotkey);
		}
		FpsHotkey.Reset();
	}
	if (FpsWidget.IsValid())
	{
		ToggleFpsOverlay(); // removes it
	}
	CancelLineTimer();
	SetView(nullptr);
	HideAll();
	Super::Deinitialize();
}

void ULanUiManager::ToggleFpsOverlay()
{
	if (FpsWidget.IsValid())
	{
		if (UGameViewportClient* VP = FpsViewport.Get())
		{
			VP->RemoveViewportWidgetContent(FpsWidget.ToSharedRef());
		}
		FpsWidget.Reset();
		return;
	}
	UGameViewportClient* VP = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	if (!VP)
	{
		return;
	}
	FpsWidget = SNew(SLanFpsOverlay);
	FpsViewport = VP;
	VP->AddViewportWidgetContent(FpsWidget.ToSharedRef(), 1000); // above every screen (screens use Z 10)
}

TSubclassOf<ULanScreenBase> ULanUiManager::ClassFor(ELanUiScreen Screen)
{
	switch (Screen)
	{
	case ELanUiScreen::Title: return ULanTitleScreen::StaticClass();
	case ELanUiScreen::Contract: return ULanContractScreen::StaticClass();
	case ELanUiScreen::Brief: return ULanBriefScreen::StaticClass();
	case ELanUiScreen::Recon: return ULanReconHud::StaticClass();
	case ELanUiScreen::Edit: return ULanEditScreen::StaticClass();
	case ELanUiScreen::Broadcast: return ULanBroadcastOverlay::StaticClass();
	case ELanUiScreen::Debrief: return ULanDebriefScreen::StaticClass();
	case ELanUiScreen::Ending: return ULanEndingScreen::StaticClass();
	case ELanUiScreen::Settings: return ULanPauseSettings::StaticClass();
	case ELanUiScreen::Credits: return ULanCreditsScreen::StaticClass();
	default: return nullptr;
	}
}

ELanUiScreen ULanUiManager::ScreenForPhase(EDayPhase Phase)
{
	switch (Phase)
	{
	case EDayPhase::Brief: return ELanUiScreen::Brief;
	case EDayPhase::Recon: return ELanUiScreen::Recon;
	case EDayPhase::Edit: return ELanUiScreen::Edit;
	case EDayPhase::Broadcast: return ELanUiScreen::Broadcast;
	case EDayPhase::Debrief: return ELanUiScreen::Debrief;
	default: return ELanUiScreen::Ending;
	}
}

void ULanUiManager::SetView(ILanRunView* InView)
{
	if (View && ChangedHandle.IsValid())
	{
		View->OnChanged().Remove(ChangedHandle);
	}
	ChangedHandle.Reset();
	View = InView;
	if (View)
	{
		ChangedHandle = View->OnChanged().AddUObject(this, &ULanUiManager::HandleViewChanged);
		LastPhase = View->GetPhase();
	}
	if (Current)
	{
		Current->SetView(View);
	}
}

APlayerController* ULanUiManager::GetPC() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetFirstLocalPlayerController() : nullptr;
}

void ULanUiManager::HideAll()
{
	if (Current)
	{
		Current->RemoveFromParent();
		Current = nullptr;
	}
	bHasCurrent = false;
}

void ULanUiManager::Navigate(ELanUiScreen Target)
{
	switch (Target)
	{
	case ELanUiScreen::Back:
		if (bRunActive && View)
		{
			ShowForPhase();
		}
		else
		{
			Show(ELanUiScreen::Title);
		}
		return;
	case ELanUiScreen::Brief: // contract picked: the run starts, the phase drives the screens
		bRunActive = true;
		ShowForPhase();
		return;
	case ELanUiScreen::Title:
		if (bRunActive && View)
		{
			bRunActive = false;
			View->AbandonRun(); // main menu mid-run: stop the day, the saved day stays for CONTINUE
		}
		bRunActive = false;
		Show(ELanUiScreen::Title);
		return;
	default:
		Show(Target);
	}
}

void ULanUiManager::TogglePause()
{
	if (!bHasCurrent)
	{
		return;
	}
	if (CurrentId == ELanUiScreen::Settings)
	{
		Navigate(ELanUiScreen::Back);
	}
	else if (bRunActive)
	{
		Show(ELanUiScreen::Settings);
	}
}

void ULanUiManager::ShowForPhase()
{
	if (View)
	{
		Show(ScreenForPhase(View->GetPhase()));
	}
}

void ULanUiManager::ResetFeed()
{
	const bool bWasFast = Pending.Speed != 1;
	Pending = FLanBroadcastData(); // broadcast content is per day
	UsedChat.Reset();
	if (bWasFast)
	{
		OnSpeed.Broadcast(1); // main restores normal time
	}
}

void ULanUiManager::HandleViewChanged()
{
	// Phase transition into or out of Broadcast: reset the feed whatever screen is visible
	// (Settings/Pause open, Skip, etc.). Runs before PlayBeat(0), so the new day starts empty.
	// ILanRunView has no phase delegate; OnChanged fires after every SetPhase, so diff the phase here.
	if (View)
	{
		const EDayPhase NewPhase = View->GetPhase();
		if (NewPhase != LastPhase)
		{
			if (NewPhase == EDayPhase::Brief && View->GetDayIndex() == 1)
			{
				Tutorial = FLanTutorialState(); // new run (StartRun / Restart run)
			}
			if (NewPhase == EDayPhase::Broadcast || LastPhase == EDayPhase::Broadcast)
			{
				ResetFeed();
			}
			LastPhase = NewPhase;
		}
	}
	if (!bRunActive || !View || CurrentId == ELanUiScreen::Settings || CurrentId == ELanUiScreen::Credits)
	{
		return;
	}
	const ELanUiScreen Wanted = ScreenForPhase(View->GetPhase());
	if (!bHasCurrent || Wanted != CurrentId)
	{
		Show(Wanted);
	}
}

void ULanUiManager::Show(ELanUiScreen Screen)
{
	const TSubclassOf<ULanScreenBase> Class = ClassFor(Screen);
	APlayerController* PC = GetPC();
	if (!Class || !PC)
	{
		return;
	}
	// Feed reset lives in HandleViewChanged (phase transitions), not here: Pause/Settings keep Pending.
	if (Current)
	{
		Current->Dismiss(); // fades out (0.15 s) while the new screen fades in
		// Safety net: if the fade never finishes (a stalled tick on a slow phone) the old screen must not stay faintly visible behind the new one.
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Old = TWeakObjectPtr<ULanScreenBase>(Current)](float) -> bool
		{
			if (ULanScreenBase* Stale = Old.Get())
			{
				Stale->RemoveFromParent();
			}
			return false;
		}), 0.5f);
		Current = nullptr;
		bHasCurrent = false;
	}

	ULanScreenBase* S = CreateWidget<ULanScreenBase>(PC, Class);
	S->OnFeedback.AddWeakLambda(this, [this](FName Sound) { OnFeedback.Broadcast(Sound); });
	S->OnNavigate.AddUObject(this, &ULanUiManager::Navigate);
	if (ULanPauseSettings* P = Cast<ULanPauseSettings>(S))
	{
		P->Binding = SettingsBinding;
		P->bShowRestart = bRunActive;
	}
	else if (ULanEditScreen* E = Cast<ULanEditScreen>(S))
	{
		E->Tutorial = (bRunActive && View && View->GetDayIndex() == 1 && Tutorial.bPending) ? &Tutorial : nullptr;
	}
	else if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(S))
	{
		B->SetData(Pending);
		B->OnSpeed.AddWeakLambda(this, [this](int32 Multiplier)
		{
			Pending.Speed = Multiplier;
			OnSpeed.Broadcast(Multiplier);
		});
	}
	S->SetView(View);
	S->AddToViewport(10);

	Current = S;
	CurrentId = Screen;
	bHasCurrent = true;

	PC->SetShowMouseCursor(true);
	PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void ULanUiManager::SetHeadline(const FText& Text)
{
	Pending.Headline = Text;
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->SetHeadline(Text);
	}
}

void ULanUiManager::SetTicker(const FText& Text)
{
	Pending.Ticker = Text;
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->SetTicker(Text);
	}
}

void ULanUiManager::SetMeter(float Rating, bool bAnimate)
{
	Pending.Meter = FMath::Clamp(Rating, 0.f, 100.f);
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->SetMeter(Rating, bAnimate);
	}
}

void ULanUiManager::ClearChat()
{
	Pending.Chat.Reset();
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->ClearChat();
	}
}

namespace
{
	// Content caps from GAME_DESIGN section 8 (how many numbered keys exist per family).
	constexpr int32 NumHeadlineTemplates = 12;
	constexpr int32 NumReactions = 10;
	constexpr int32 NumGenericAnchors = 6;
	constexpr int32 NumChatLines = 6;

	const TCHAR* ToneIds[LanConst::NumTones] = { TEXT("fear"), TEXT("cute"), TEXT("outrage"), TEXT("humor") };
	const TCHAR* SegmentIds[LanConst::NumSegments] = { TEXT("families"), TEXT("skeptics"), TEXT("thrill") };
	const TCHAR* DistrictIds[] = { TEXT("downtown"), TEXT("harbor"), TEXT("suburb") };

	FName NumberedKey(const TCHAR* Prefix, int32 N)
	{
		return FName(*FString::Printf(TEXT("%s.%d"), Prefix, N));
	}
}

int32 ULanUiManager::HeadlineSeed(FName EventId, int32 BeatIndex, ETone Tone, int32 DayIndex)
{
	return GetTypeHash(EventId) + BeatIndex * 7919 + static_cast<int32>(Tone) * 104729 + DayIndex * 15485863;
}

FText ULanUiManager::BuildHeadline(const FLanEventRow& Row, ETone Tone, FRandomStream& Rng)
{
	const int32 ToneIdx = static_cast<int32>(Tone);
	if (ToneIdx < 0 || ToneIdx >= LanConst::NumTones)
	{
		return Row.Name; // no tone: plain headline, no reaction template
	}
	FName DistrictKey;
	const FString D = Row.District.ToString().ToLower();
	if (D == TEXT("downtown") || D == TEXT("harbor") || D == TEXT("suburb"))
	{
		DistrictKey = FName(*(FString(TEXT("district.")) + D));
	}
	else // Any / unset: stable pick
	{
		DistrictKey = FName(*(FString(TEXT("district.")) + DistrictIds[Rng.RandHelper(UE_ARRAY_COUNT(DistrictIds))]));
	}
	const FName TemplateKey = NumberedKey(TEXT("headline.tpl"), Rng.RandRange(1, NumHeadlineTemplates));
	const FName ReactionKey = NumberedKey(*FString::Printf(TEXT("reaction.%s"), ToneIds[ToneIdx]), Rng.RandRange(1, NumReactions));
	FFormatNamedArguments Args;
	Args.Add(TEXT("Event"), Row.Name);
	Args.Add(TEXT("District"), LanText::T(DistrictKey));
	Args.Add(TEXT("Reaction"), LanText::T(ReactionKey));
	return FText::Format(LanText::T(TemplateKey), Args);
}

void ULanUiManager::EndIntro()
{
	if (!Pending.bIntro)
	{
		return;
	}
	Pending.bIntro = false;
	Pending.ReporterName = FText::GetEmpty();
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->SetIntro(false, FText::GetEmpty());
	}
}

void ULanUiManager::PresentIntro(int32 DayIndex)
{
	CancelLineTimer();
	const int32 Day = FMath::Clamp(DayIndex, 1, 7);
	const FName IntroKey(*FString::Printf(TEXT("reporter.%d.intro"), Day));
	const FText Name = LanText::T(FName(*FString::Printf(TEXT("reporter.%d.name"), Day)));

	// Same reset as beat 0 of PresentBeat (the headline is replaced below, so no empty flash).
	UsedChat.Reset();
	SetMeter(0.f);
	ClearChat();
	SetTicker(FText::Format(LanText::T(FName("ui.broadcast.ticker_fmt")), LanText::T(FName("ui.broadcast.live_report")), Name));
	SetHeadline(LanText::T(IntroKey));

	Pending.bIntro = true;
	Pending.ReporterName = Name;
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->SetIntro(true, Name); // badge + typewriter (the headline is already set)
	}
	OnVoiceLine.Broadcast(IntroKey);
}

void ULanUiManager::CancelLineTimer()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().ClearTimer(LineTimer);
	}
}

void ULanUiManager::SpeakLine(FName TextKey, ELanStageSpeaker Speaker, float Seconds)
{
	EndIntro();
	CancelLineTimer();

	const TCHAR* LabelId = nullptr;
	switch (Speaker)
	{
	case ELanStageSpeaker::Anchor: LabelId = TEXT("studio.label.anchor"); break;
	case ELanStageSpeaker::Expert: LabelId = TEXT("studio.label.expert"); break;
	case ELanStageSpeaker::Reporter: LabelId = TEXT("studio.label.reporter"); break;
	case ELanStageSpeaker::Passerby: LabelId = TEXT("studio.label.passerby"); break;
	default: break;
	}
	const FText Text = LanText::T(TextKey);
	SetHeadline(Text);
	SetTicker(LabelId ? LanText::T(FName(LabelId)) : FText::GetEmpty());
	OnVoiceLine.Broadcast(TextKey);

	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().SetTimer(LineTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ClearLine(); }),
			SpeakLineSeconds(Text.ToString().Len(), Seconds), false);
	}
}

void ULanUiManager::ClearLine()
{
	CancelLineTimer();
	SetHeadline(FText::GetEmpty());
	SetTicker(FText::GetEmpty());
}

void ULanUiManager::PresentBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone)
{
	CancelLineTimer(); // a beat takes over the lower-third from any SpeakLine caption
	EndIntro(); // the reporter intro (if any) gives way to the beat feed
	if (BeatIndex == 0)
	{
		// New broadcast: drop whatever the previous one left.
		UsedChat.Reset();
		SetHeadline(FText::GetEmpty());
		SetTicker(FText::GetEmpty());
		SetMeter(0.f);
		ClearChat();
	}

	FRandomStream Rng(HeadlineSeed(Row.Id, BeatIndex, Tone, View ? View->GetDayIndex() : 0));

	// Headline
	SetHeadline(BuildHeadline(Row, Tone, Rng));

	// Ticker: the event's own anchor line, else a generic one.
	// The voice line is announced with the TEXT KEY of the ticker line (Audio maps it to a clip).
	FName AnchorKey;
	if (Row.AnchorLine.IsEmpty())
	{
		AnchorKey = NumberedKey(TEXT("anchor.generic"), Rng.RandRange(1, NumGenericAnchors));
		SetTicker(LanText::T(AnchorKey));
	}
	else
	{
		AnchorKey = FName(*FString::Printf(TEXT("event.%s.anchor"), *Row.Id.ToString()));
		SetTicker(Row.AnchorLine);
	}
	LastAnchorKey = AnchorKey;
	OnVoiceLine.Broadcast(AnchorKey);

	if (!View)
	{
		return;
	}

	// Meter: running sum of the preview's per-beat contributions.
	const FBroadcastResult Preview = View->GetPreview();
	float Sum = 0.f;
	for (int32 i = 0; i <= FMath::Min(BeatIndex, LanConst::NumBeats - 1); ++i)
	{
		Sum += Preview.BeatRating[i];
	}
	SetMeter(Sum, true);

	// Chat: best and worst segment (one bubble each; one only if they tie).
	int32 Best = 0;
	int32 Worst = 0;
	for (int32 s = 1; s < LanConst::NumSegments; ++s)
	{
		if (Preview.SegmentRating[s] > Preview.SegmentRating[Best]) { Best = s; }
		if (Preview.SegmentRating[s] < Preview.SegmentRating[Worst]) { Worst = s; }
	}
	TArray<int32, TInlineAllocator<2>> Segments;
	Segments.Add(Best);
	if (Worst != Best)
	{
		Segments.Add(Worst);
	}
	for (const int32 Seg : Segments)
	{
		const float R = Preview.SegmentRating[Seg];
		const TCHAR* Band = R < 33.f ? TEXT("low") : (R < 66.f ? TEXT("mid") : TEXT("high"));
		const FString Prefix = FString::Printf(TEXT("chat.%s.%s"), SegmentIds[Seg], Band);
		const int32 Start = Rng.RandRange(0, NumChatLines - 1);
		FName Pick = NumberedKey(*Prefix, Start + 1);
		for (int32 k = 0; k < NumChatLines; ++k) // first unused key, wrapping from a random start
		{
			const FName Candidate = NumberedKey(*Prefix, (Start + k) % NumChatLines + 1);
			if (!UsedChat.Contains(Candidate))
			{
				Pick = Candidate;
				break;
			}
		}
		UsedChat.Add(Pick);
		PushChat(LanText::T(Pick), Seg);
	}
}

void ULanUiManager::PushChat(const FText& Text, int32 Segment)
{
	FLanChatLine& L = Pending.Chat.AddDefaulted_GetRef();
	L.Text = Text;
	L.Segment = Segment;
	if (Pending.Chat.Num() > ULanBroadcastOverlay::MaxChatBubbles)
	{
		Pending.Chat.RemoveAt(0);
	}
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->PushChat(Text, Segment);
	}
}
