#include "UI/LanUiManager.h"

#include "Core/LanSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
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
}

void ULanUiManager::Deinitialize()
{
	SetView(nullptr);
	HideAll();
	Super::Deinitialize();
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

void ULanUiManager::HandleViewChanged()
{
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
	if (bHasCurrent && CurrentId == ELanUiScreen::Broadcast && Screen != ELanUiScreen::Broadcast)
	{
		const bool bWasFast = Pending.Speed != 1;
		Pending = FLanBroadcastData(); // broadcast content is per day
		if (bWasFast)
		{
			OnSpeed.Broadcast(1); // main restores normal time
		}
	}
	HideAll();

	ULanScreenBase* S = CreateWidget<ULanScreenBase>(PC, Class);
	S->OnFeedback.AddWeakLambda(this, [this](FName Sound) { OnFeedback.Broadcast(Sound); });
	S->OnNavigate.AddUObject(this, &ULanUiManager::Navigate);
	if (ULanPauseSettings* P = Cast<ULanPauseSettings>(S))
	{
		P->Binding = SettingsBinding;
		P->bShowRestart = bRunActive;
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

void ULanUiManager::SetMeter(float Rating)
{
	Pending.Meter = Rating;
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(Current))
	{
		B->SetMeter(Rating);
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
