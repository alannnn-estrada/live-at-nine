#include "UI/LanUiPreview.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UI/LanBroadcastOverlay.h"
#include "UI/LanScreens.h"
#include "UI/LanUiManager.h"

// ---------------------------------------------------------------------------------------------
// ULanFakeRunView
// ---------------------------------------------------------------------------------------------
void ULanFakeRunView::EnsureRows()
{
	if (Rows.Num() > 0)
	{
		return;
	}
	auto Add = [this](const TCHAR* Id, int32 Intensity, int32 Truth, bool bGrounded)
	{
		FLanEventRow R;
		R.Id = FName(Id);
		R.Name = LanUi::T(FString::Printf(TEXT("ui.preview.ev.%s"), Id));
		R.Intensity = Intensity;
		R.Truth = Truth;
		R.bGrounded = bGrounded;
		R.AnchorLine = LanUi::T(FString::Printf(TEXT("event.%s.anchor"), Id));
		if (bGrounded)
		{
			R.FactLine = LanUi::T(FString::Printf(TEXT("ui.preview.fact.%s"), Id));
		}
		Rows.Add(R.Id, R);
	};
	Add(TEXT("rain"), 1, 3, true);
	Add(TEXT("cat"), 1, 2, true);
	Add(TEXT("traffic"), 1, 3, true);
	Add(TEXT("hurricane"), 4, 1, false);
	Add(TEXT("ufo"), 5, 0, false);
	Add(TEXT("giantcat"), 5, 0, false);
	Add(TEXT("zoompop"), 2, 1, false);
	Add(TEXT("expert"), 1, 3, false);
}

FLanEventRow ULanFakeRunView::GetEventRow(FName EventId) const
{
	const FLanEventRow* R = Rows.Find(EventId);
	return R ? *R : FLanEventRow();
}

FBeatPick ULanFakeRunView::GetSlot(int32 Slot) const
{
	return Slots[FMath::Clamp(Slot, 0, 2)];
}

bool ULanFakeRunView::IsToneUnlocked(ETone Tone) const
{
	switch (Tone)
	{
	case ETone::Humor: return Day >= 2;
	case ETone::Outrage: return Day >= 3;
	default: return true;
	}
}

bool ULanFakeRunView::CanGoLive() const
{
	return !Slots[0].EventId.IsNone() && !Slots[1].EventId.IsNone() && !Slots[2].EventId.IsNone();
}

bool ULanFakeRunView::GetContractProgress(float& OutValue, float& OutTarget) const
{
	if (Contract.IsNone())
	{
		return false;
	}
	// Mirror default contract targets (Contracts.csv / ULanUiSettings).
	if (Contract == FName(TEXT("cats")))
	{
		OutValue = Stats.Catness;
		OutTarget = 80.f;
	}
	else if (Contract == FName(TEXT("panic")))
	{
		OutValue = Stats.Fear;
		OutTarget = 80.f;
	}
	else
	{
		OutValue = Stats.Buzz;
		OutTarget = 70.f;
	}
	return true;
}

FBroadcastResult ULanFakeRunView::GetPreview() const
{
	// Rough stand-in for URatingCalculator::Preview: intensity * affinity[segment][tone].
	static const float Affinity[3][4] = { { 0.2f, 1.5f, 0.5f, 1.2f }, { 0.5f, 0.8f, 0.6f, 1.f }, { 1.5f, 0.4f, 1.3f, 0.8f } };
	static const float Weight[3] = { 0.4f, 0.3f, 0.3f };
	FBroadcastResult R;
	R.Rating = 0.f;
	for (int32 s = 0; s < 3; ++s)
	{
		float Sum = 0.f;
		float Best = -1.f;
		float Worst = 1e9f;
		for (int32 i = 0; i < 3; ++i)
		{
			if (!Slots[i].EventId.IsNone())
			{
				const float Aff = Affinity[s][static_cast<int32>(Slots[i].Tone)];
				Sum += GetEventRow(Slots[i].EventId).Intensity * Aff;
				R.bToneKnown[s] = true;
				if (Aff > Best) { Best = Aff; R.BestTone[s] = Slots[i].Tone; }
				if (Aff < Worst) { Worst = Aff; R.WorstTone[s] = Slots[i].Tone; }
			}
		}
		R.SegmentRating[s] = FMath::Clamp(100.f * Sum / 26.f * 1.6f, 0.f, 100.f);
		R.Rating += Weight[s] * R.SegmentRating[s];
	}
	for (int32 i = 0; i < 3; ++i)
	{
		R.BeatRating[i] = R.Rating / 3.f;
	}
	R.bPassedQuota = R.Rating >= Quota;
	return R;
}

TArray<FLanDayRecord> ULanFakeRunView::GetHistory() const
{
	// Canned week for the front-page preview.
	static const char* const Events[7] = { "rain", "cat", "traffic", "hurricane", "ufo", "giantcat", "rain" };
	TArray<FLanDayRecord> Out;
	if (Phase != EDayPhase::Ending)
	{
		return Out;
	}
	for (int32 d = 0; d < 7; ++d)
	{
		FLanDayRecord R;
		R.Day = d + 1;
		R.EventId = FName(Events[d]);
		R.Tone = static_cast<ETone>(d % 4);
		R.Beat = d % 3;
		R.Rating = 40.f + d * 5.f;
		R.bPassed = d != 2;
		Out.Add(R);
	}
	return Out;
}

void ULanFakeRunView::PrepareFor(ELanUiScreen Screen)
{
	EnsureRows();
	Phase = EDayPhase::Brief;
	Day = 1;
	Quota = 30;
	Strikes = 3;
	Contract = FName("zoompop");
	Ending = FName("hero");
	bPerfectWeek = Screen == ELanUiScreen::Ending;
	LockedSlot = INDEX_NONE;
	StolenClip = NAME_None;
	Stats.Fear = 20.f;
	Stats.Trust = 70.f;
	Stats.Catness = 10.f;
	Stats.Buzz = 42.f;
	Hand = { FName("rain"), FName("cat"), FName("traffic"), FName("hurricane"), FName("ufo") };
	Spice = { FName("zoompop"), FName("expert") };
	for (FBeatPick& S : Slots)
	{
		S.EventId = NAME_None;
		S.Tone = ETone::Fear;
	}
	Last = GetPreview();

	switch (Screen)
	{
	case ELanUiScreen::Recon:
		Phase = EDayPhase::Recon;
		Hand = { FName("rain") }; // 1 clip filmed
		break;
	case ELanUiScreen::Edit:
		Phase = EDayPhase::Edit;
		Day = 6; // locked-tone day affordance in the preview
		Quota = 55;
		LockedSlot = 1;
		Slots[0].EventId = FName("rain");
		Slots[1].EventId = FName("hurricane");
		Slots[1].Tone = ETone::Cute; // locked
		break;
	case ELanUiScreen::Broadcast:
	case ELanUiScreen::Debrief:
		Phase = Screen == ELanUiScreen::Broadcast ? EDayPhase::Broadcast : EDayPhase::Debrief;
		Day = 5; // rival-steals preview for Debrief
		Quota = 50;
		StolenClip = Screen == ELanUiScreen::Debrief ? FName("cat") : NAME_None;
		Slots[0].EventId = FName("rain");
		Slots[0].Tone = ETone::Fear;
		Slots[1].EventId = FName("hurricane");
		Slots[1].Tone = ETone::Cute;
		Slots[2].EventId = FName("giantcat");
		Slots[2].Tone = ETone::Humor;
		Last = GetPreview();
		Last.Delta.Fear = 4.2f;
		Last.Delta.Trust = -1.5f;
		Last.Delta.Catness = 6.f;
		Last.Delta.Buzz = 0.f;
		Last.bPassedQuota = true;
		Stats.Catness = 16.f;
		Stats.Buzz = 42.f;
		break;
	case ELanUiScreen::Ending:
		Phase = EDayPhase::Ending;
		break;
	default:
		break;
	}
	Changed.Broadcast();
}

void ULanFakeRunView::StartRun(FName ContractId)
{
	Contract = ContractId;
	Day = 1;
	Phase = EDayPhase::Brief;
	Changed.Broadcast();
}

void ULanFakeRunView::BeginRecon()
{
	Phase = EDayPhase::Recon;
	Changed.Broadcast();
}

void ULanFakeRunView::FilmClip(FName EventId)
{
	if (Phase != EDayPhase::Recon)
	{
		return;
	}
	int32 Clips = 0;
	for (const FName& Id : Hand)
	{
		Clips += GetEventRow(Id).bGrounded ? 1 : 0;
	}
	if (Clips >= 3)
	{
		return;
	}
	const FLanEventRow* Row = Rows.Find(EventId);
	if (Row && Row->bGrounded && !Hand.Contains(EventId))
	{
		Hand.Add(EventId);
		Changed.Broadcast();
	}
}

void ULanFakeRunView::EndRecon()
{
	if (Phase == EDayPhase::Recon)
	{
		Phase = EDayPhase::Edit;
		Changed.Broadcast();
	}
}

void ULanFakeRunView::PlaceCard(int32 Slot, FName EventId)
{
	for (FBeatPick& S : Slots)
	{
		if (!EventId.IsNone() && S.EventId == EventId)
		{
			S.EventId = NAME_None; // a card sits in one slot only
		}
	}
	Slots[FMath::Clamp(Slot, 0, 2)].EventId = EventId;
	Phase = EDayPhase::Edit;
	Changed.Broadcast();
}

void ULanFakeRunView::SetTone(int32 Slot, ETone Tone)
{
	const int32 Idx = FMath::Clamp(Slot, 0, 2);
	if (Idx == LockedSlot || !IsToneUnlocked(Tone) || Slots[Idx].Tone == Tone)
	{
		return;
	}
	Slots[Idx].Tone = Tone;
	Changed.Broadcast();
}

void ULanFakeRunView::GoLive()
{
	if (!CanGoLive())
	{
		return;
	}
	Last = GetPreview();
	Last.Delta.Fear = 4.2f;
	Last.Delta.Trust = -1.5f;
	Last.Delta.Catness = 6.f;
	Last.Delta.Buzz = 0.f;
	Phase = EDayPhase::Broadcast;
	Changed.Broadcast();
}

void ULanFakeRunView::SkipBroadcast()
{
	if (Phase == EDayPhase::Broadcast)
	{
		Phase = EDayPhase::Debrief;
		Changed.Broadcast();
	}
}

void ULanFakeRunView::NextDay()
{
	++Day;
	Quota += 5;
	LockedSlot = INDEX_NONE;
	StolenClip = NAME_None;
	for (FBeatPick& S : Slots)
	{
		S.EventId = NAME_None;
	}
	Phase = Day > 7 ? EDayPhase::Ending : EDayPhase::Brief;
	Changed.Broadcast();
}

// ---------------------------------------------------------------------------------------------
// ALanUiPreviewActor
// ---------------------------------------------------------------------------------------------
ALanUiPreviewActor::ALanUiPreviewActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ALanUiPreviewActor::BeginPlay()
{
	Super::BeginPlay();
	if (bShowOnBeginPlay)
	{
		ShowScreen(StartScreen);
	}
}

void ALanUiPreviewActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideScreen();
	if (FakeView && ChangedHandle.IsValid())
	{
		FakeView->OnChanged().Remove(ChangedHandle);
		ChangedHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void ALanUiPreviewActor::ShowScreen(ELanUiScreen Screen)
{
	if (Screen == ELanUiScreen::Back)
	{
		return;
	}
	if (!FakeView)
	{
		FakeView = NewObject<ULanFakeRunView>(this);
		ChangedHandle = FakeView->OnChanged().AddUObject(this, &ALanUiPreviewActor::HandleChanged);
	}
	// Block HandleChanged while PrepareFor broadcasts (we present once, below).
	FakeView->OnChanged().Remove(ChangedHandle);
	FakeView->PrepareFor(Screen);
	ChangedHandle = FakeView->OnChanged().AddUObject(this, &ALanUiPreviewActor::HandleChanged);
	Present(Screen);
}

void ALanUiPreviewActor::CycleScreen()
{
	const int32 Count = static_cast<int32>(ELanUiScreen::Back);
	ShowScreen(static_cast<ELanUiScreen>((static_cast<int32>(CurrentId) + 1) % Count));
}

void ALanUiPreviewActor::HideScreen()
{
	if (Current)
	{
		Current->RemoveFromParent();
		Current = nullptr;
	}
}

void ALanUiPreviewActor::HandleNavigate(ELanUiScreen Target)
{
	switch (Target)
	{
	case ELanUiScreen::Back:
		Present(ReturnTo);
		return;
	case ELanUiScreen::Settings:
	case ELanUiScreen::Credits:
		ReturnTo = CurrentId;
		break;
	default:
		break;
	}
	Present(Target);
}

void ALanUiPreviewActor::HandleChanged()
{
	// Follow the fake run's phase while a phase screen is up (Go live -> Broadcast, Next day -> Brief...).
	if (CurrentId >= ELanUiScreen::Brief && CurrentId <= ELanUiScreen::Ending && FakeView)
	{
		const ELanUiScreen Want = ULanUiManager::ScreenForPhase(FakeView->GetPhase());
		if (Want != CurrentId)
		{
			Present(Want);
		}
	}
}

void ALanUiPreviewActor::Present(ELanUiScreen Screen)
{
	const TSubclassOf<ULanScreenBase> Class = ULanUiManager::ClassFor(Screen);
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!Class || !PC)
	{
		return;
	}
	HideScreen();

	ULanScreenBase* S = CreateWidget<ULanScreenBase>(PC, Class);
	S->OnNavigate.AddUObject(this, &ALanUiPreviewActor::HandleNavigate);
	if (ULanPauseSettings* P = Cast<ULanPauseSettings>(S))
	{
		P->bShowRestart = true;
		P->Binding.GetVolume = [this](int32 Bus) { return FakeVolume[FMath::Clamp(Bus, 0, 2)]; };
		P->Binding.SetVolume = [this](int32 Bus, float V) { FakeVolume[FMath::Clamp(Bus, 0, 2)] = V; };
		P->Binding.GetFullscreen = [this]() { return bFakeFullscreen; };
		P->Binding.SetFullscreen = [this](bool b) { bFakeFullscreen = b; };
	}
	if (ULanEditScreen* E = Cast<ULanEditScreen>(S))
	{
		if (CurrentId != ELanUiScreen::Settings && CurrentId != ELanUiScreen::Credits)
		{
			Tutorial = FLanTutorialState(); // fresh entry, not a Settings round trip
		}
		E->Tutorial = bPreviewTutorial && Tutorial.bPending ? &Tutorial : nullptr;
	}
	S->SetView(FakeView);
	S->AddToViewport(10);
	if (ULanBroadcastOverlay* B = Cast<ULanBroadcastOverlay>(S))
	{
		B->SetHeadline(LanUi::T(TEXT("ui.preview.headline")));
		B->SetTicker(LanUi::T(TEXT("ui.preview.ticker")));
		B->SetMeter(58.f);
		B->PushChat(LanUi::T(TEXT("ui.preview.chat1")), 0);
		B->PushChat(LanUi::T(TEXT("ui.preview.chat2")), 1);
		B->PushChat(LanUi::T(TEXT("ui.preview.chat3")), 2);
	}
	Current = S;
	CurrentId = Screen;
	PC->SetShowMouseCursor(true);
}
