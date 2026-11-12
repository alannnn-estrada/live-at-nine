#include "UI/LanScreens.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

using namespace LanUi;

// ---------------------------------------------------------------------------------------------
// Title
// ---------------------------------------------------------------------------------------------
UWidget* ULanTitleScreen::BuildContent()
{
	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, Panel(Txt(T(TEXT("ui.common.live")), 22, Cream(), true, ETextJustify::Center), Accent(), 10.f, 3.f, FMargin(14.f, 4.f)), FMargin(0.f, 0.f, 0.f, 12.f), false, HAlign_Center);
	AddV(V, Txt(T(TEXT("ui.title.name")), 96, Cream(), true, ETextJustify::Center), FMargin(0.f), false, HAlign_Center);
	AddV(V, Txt(T(TEXT("ui.title.tagline")), 26, Key(), false, ETextJustify::Center, true), FMargin(0.f, 8.f, 0.f, 40.f), false, HAlign_Center);

	auto Menu = [this, V](const TCHAR* LabelKey, ELanUiScreen Target)
	{
		AddV(V, Sized(Button(T(LabelKey), [this, Target]() { Navigate(Target); }, Cream()), 360.f), FMargin(0.f, 8.f), false, HAlign_Center);
	};
	Menu(TEXT("ui.title.start"), ELanUiScreen::Contract);
	Menu(TEXT("ui.title.settings"), ELanUiScreen::Settings);
	Menu(TEXT("ui.title.credits"), ELanUiScreen::Credits);
	AddV(V, Txt(T(TEXT("ui.title.footer")), 16, Shadow(), false, ETextJustify::Center), FMargin(0.f, 40.f, 0.f, 0.f), false, HAlign_Center);
	return ScreenFrame(V, 0.92f);
}

// ---------------------------------------------------------------------------------------------
// Contract select
// ---------------------------------------------------------------------------------------------
UWidget* ULanContractScreen::BuildContent()
{
	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, Txt(T(TEXT("ui.contract.header")), 44, Cream(), true, ETextJustify::Center), FMargin(0.f), false, HAlign_Center);
	AddV(V, Txt(T(TEXT("ui.contract.sub")), 22, Key(), false, ETextJustify::Center, true), FMargin(0.f, 6.f, 0.f, 28.f), false, HAlign_Center);

	UHorizontalBox* Row = W<UHorizontalBox>();
	for (const FLanUiContract& C : ULanUiSettings::Get()->Contracts)
	{
		const FName Id = C.Id;
		const FName IconId = Id == FName("cats") ? FName("catparade") : Id == FName("panic") ? FName("crowd") : Id;
		UVerticalBox* Face = W<UVerticalBox>();
		AddV(Face, EventIcon(IconId), FMargin(0.f, 0.f, 0.f, 12.f), false, HAlign_Center);
		AddV(Face, InkTxt(T(FString::Printf(TEXT("contract.%s.name"), *Id.ToString())), 30, true, ETextJustify::Center, true), FMargin(0.f, 0.f, 0.f, 14.f));
		AddV(Face, InkTxt(T(FString::Printf(TEXT("contract.%s.desc"), *Id.ToString())), 20, false, ETextJustify::Center, true));
		UButton* Card = ClickPanel(Face, Cream(), [this, Id]()
		{
			if (View)
			{
				View->StartRun(Id);
			}
			Navigate(ELanUiScreen::Brief);
		}, FName("ui.contract.pick"), FMargin(22.f));
		AddH(Row, Sized(Card, 340.f, 300.f), FMargin(12.f, 0.f), false, VAlign_Fill);
	}
	AddV(V, Row, FMargin(0.f), false, HAlign_Center);
	AddV(V, Button(T(TEXT("ui.common.back")), [this]() { Navigate(ELanUiScreen::Title); }, Cream(), 22), FMargin(0.f, 28.f, 0.f, 0.f), false, HAlign_Center);
	return ScreenFrame(V, 0.92f);
}

// ---------------------------------------------------------------------------------------------
// Brief (Dolores card)
// ---------------------------------------------------------------------------------------------
UWidget* ULanBriefScreen::BuildContent()
{
	const int32 Day = View ? View->GetDayIndex() : 1;
	const int32 Quota = View ? View->GetQuota() : 0;
	const FString StoryKey = FString::Printf(TEXT("day.%d.story"), Day);
	const FString CompKey = FString::Printf(TEXT("day.%d.complication"), Day);

	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, InkTxt(T(TEXT("ui.brief.from")), 18), FMargin(0.f, 0.f, 0.f, 2.f));
	AddV(V, InkTxt(FText::Format(T(TEXT("ui.common.day")), Num(Day)), 44, true), FMargin(0.f, 0.f, 0.f, 18.f));
	AddV(V, InkTxt(T(TEXT("ui.brief.story")), 16));
	AddV(V, InkTxt(T(StoryKey), 28, false, ETextJustify::Left, true), FMargin(0.f, 0.f, 0.f, 16.f));
	AddV(V, Panel(Txt(FText::Format(T(TEXT("ui.brief.quota")), Num(Quota)), 30, Cream(), true), Accent(), 12.f, 3.f, FMargin(16.f, 6.f)), FMargin(0.f, 0.f, 0.f, 16.f), false, HAlign_Left);
	AddV(V, InkTxt(T(TEXT("ui.brief.complication")), 16));
	AddV(V, InkTxt(T(CompKey), 24, false, ETextJustify::Left, true), FMargin(0.f, 0.f, 0.f, 24.f));
	AddV(V, Button(T(TEXT("ui.brief.roll")), [this]()
	{
		if (View)
		{
			View->BeginRecon();
		}
	}, Key(), 30), FMargin(0.f), false, HAlign_Right);
	return ScreenFrame(Sized(Panel(V, Cream(), 20.f, 4.f, FMargin(32.f)), 760.f), 0.7f, true);
}

// ---------------------------------------------------------------------------------------------
// Recon HUD
// ---------------------------------------------------------------------------------------------
int32 ULanReconHud::CountClips() const
{
	int32 Clips = 0;
	if (View)
	{
		// During Recon GetHand() is exactly the clips filmed so far (any event, grounded or not).
		Clips = View->GetHand().Num();
	}
	return Clips;
}

void ULanReconHud::Refresh()
{
	Rebuild();
	if (View && View->GetPhase() == EDayPhase::Recon && CountClips() >= ULanUiSettings::Get()->MaxClips)
	{
		View->EndRecon();
	}
}

UWidget* ULanReconHud::BuildContent()
{
	const int32 Clips = CountClips();
	const int32 Max = ULanUiSettings::Get()->MaxClips;

	UVerticalBox* Info = W<UVerticalBox>();
	AddV(Info, Txt(FText::Format(T(TEXT("ui.recon.clips")), Num(Clips), Num(Max)), 30, Cream(), true, ETextJustify::Center), FMargin(0.f), false, HAlign_Center);
	AddV(Info, Txt(T(TEXT("ui.recon.hint")), 18, Key(), false, ETextJustify::Center), FMargin(0.f, 2.f, 0.f, 0.f), false, HAlign_Center);

	UOverlay* O = W<UOverlay>();
	AddO(O, Panel(Info, LanUi::WithAlpha(Ink(), 0.88f), 16.f, 3.f, FMargin(24.f, 10.f)), HAlign_Center, VAlign_Top, FMargin(0.f, 24.f));
	AddO(O, Button(T(TEXT("ui.recon.skip")), [this]()
	{
		if (View)
		{
			View->EndRecon();
		}
	}, Cream(), 22), HAlign_Right, VAlign_Bottom, FMargin(0.f, 0.f, 32.f, 32.f));
	return O;
}

// ---------------------------------------------------------------------------------------------
// Debrief
// ---------------------------------------------------------------------------------------------
UWidget* ULanDebriefScreen::StatRow(ELanUiStat Stat, const FLanStats& Now, const FLanStats& Delta)
{
	UHorizontalBox* Vals = W<UHorizontalBox>();
	AddH(Vals, InkTxt(Num(StatValue(Now, Stat), 0), 22, true), FMargin(0.f, 0.f, 10.f, 0.f));
	AddH(Vals, InkTxt(Num(StatValue(Delta, Stat), 1, true), 20));
	return Row2(InkTxt(StatName(Stat), 22), Vals);
}

UWidget* ULanDebriefScreen::BuildContent()
{
	FBroadcastResult R = View ? View->GetLastResult() : FBroadcastResult();
	const FLanStats Now = View ? View->GetStats() : FLanStats();
	const int32 Day = View ? View->GetDayIndex() : 1;
	const int32 Quota = View ? View->GetQuota() : 0;
	const int32 Strikes = View ? View->GetStrikes() : 3;

	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, InkTxt(FText::Format(T(TEXT("ui.debrief.title")), Num(Day)), 40, true), FMargin(0.f, 0.f, 0.f, 14.f));

	// Rating + segments
	UHorizontalBox* Top = W<UHorizontalBox>();
	UVerticalBox* Big = W<UVerticalBox>();
	AddV(Big, Txt(T(TEXT("ui.debrief.rating")), 16, Cream(), false, ETextJustify::Center), FMargin(0.f), false, HAlign_Center);
	AddV(Big, Txt(Num(R.Rating, 0), 84, Cream(), true, ETextJustify::Center), FMargin(0.f), false, HAlign_Center);
	AddH(Top, Panel(Big, Accent(), 16.f, 3.f, FMargin(26.f, 10.f)), FMargin(0.f, 0.f, 24.f, 0.f), false, VAlign_Fill);

	UVerticalBox* Segs = W<UVerticalBox>();
	for (int32 s = 0; s < 3; ++s)
	{
		const int32 Stars = FMath::Clamp(FMath::RoundToInt(R.SegmentRating[s] / 33.3f), 0, 3);
		UHorizontalBox* Vals = W<UHorizontalBox>();
		AddH(Vals, Pips(Stars, 3, Accent()), FMargin(0.f, 0.f, 10.f, 0.f));
		AddH(Vals, InkTxt(Num(R.SegmentRating[s], 0), 20, true));
		AddV(Segs, Row2(InkTxt(SegmentName(s), 22), Vals), FMargin(0.f, 4.f));
	}
	AddH(Top, Segs, FMargin(0.f), true);
	AddV(V, Top, FMargin(0.f, 0.f, 0.f, 16.f));

	// Stat deltas
	for (const ELanUiStat Stat : { ELanUiStat::Fear, ELanUiStat::Trust, ELanUiStat::Catness, ELanUiStat::Buzz })
	{
		AddV(V, StatRow(Stat, Now, R.Delta), FMargin(0.f, 2.f));
	}

	// Quota + pink slips
	UHorizontalBox* Q = W<UHorizontalBox>();
	AddH(Q, InkTxt(FText::Format(T(R.bPassedQuota ? TEXT("ui.debrief.passed") : TEXT("ui.debrief.missed")), Num(Quota)), 24, true), FMargin(0.f, 0.f, 20.f, 0.f), true);
	AddH(Q, InkTxt(T(TEXT("ui.debrief.slips")), 18), FMargin(0.f, 0.f, 8.f, 0.f));
	AddH(Q, Pips(Strikes, 3, Accent()));
	AddV(V, Q, FMargin(0.f, 14.f, 0.f, 6.f));
	if (!R.bPassedQuota)
	{
		AddV(V, InkTxt(T(TEXT("ui.debrief.strike")), 18));
	}

	// Contract progress (ILanRunView::GetContractProgress — not UiSettings mirror)
	if (View)
	{
		float ProgressValue = 0.f;
		float ProgressTarget = 0.f;
		if (View->GetContractProgress(ProgressValue, ProgressTarget))
		{
			const FName Cid = View->GetContractId();
			FLanBar B = Bar(Ground(), 22.f);
			B.Set(ProgressTarget > 0.f ? ProgressValue / ProgressTarget : 0.f);
			UHorizontalBox* P = W<UHorizontalBox>();
			AddH(P, InkTxt(T(FString::Printf(TEXT("contract.%s.name"), *Cid.ToString())), 20, true), FMargin(0.f, 0.f, 14.f, 0.f));
			AddH(P, B.Root, FMargin(0.f, 0.f, 14.f, 0.f), true);
			AddH(P, InkTxt(FText::Format(T(TEXT("ui.debrief.progress")), Num(ProgressValue), Num(ProgressTarget)), 18));
			AddV(V, P, FMargin(0.f, 10.f, 0.f, 0.f));
		}

		// Rival steal (day 5): show while GetStolenClip is set through Debrief
		const FName Stolen = View->GetStolenClip();
		if (!Stolen.IsNone())
		{
			const FText StolenName = View->GetEventRow(Stolen).Name;
			AddV(V, InkTxt(FText::Format(T(TEXT("ui.debrief.stolen")), StolenName), 20, true), FMargin(0.f, 10.f, 0.f, 0.f));
		}
	}

	// Dolores line
	const TCHAR* Outcome = !R.bPassedQuota ? TEXT("fail") : (R.Rating >= Quota * 1.5f ? TEXT("great") : TEXT("pass"));
	const FString LineKey = FString::Printf(TEXT("boss.%d.%s"), Day, Outcome);
	AddV(V, Panel(Txt(T(LineKey), 22, Cream(), false, ETextJustify::Left, true), Ink(), 14.f, 3.f, FMargin(18.f, 12.f)), FMargin(0.f, 16.f, 0.f, 0.f));

	AddV(V, Button(T(TEXT("ui.debrief.next")), [this]()
	{
		if (View)
		{
			View->NextDay();
		}
	}, Key(), 28), FMargin(0.f, 20.f, 0.f, 0.f), false, HAlign_Right);
	return ScreenFrame(Sized(Panel(V, Cream(), 20.f, 4.f, FMargin(32.f)), 820.f), 0.7f, true);
}

// ---------------------------------------------------------------------------------------------
// Ending
// ---------------------------------------------------------------------------------------------
UWidget* ULanEndingScreen::BuildContent()
{
	const FString Id = View ? View->GetEndingId().ToString() : FString();
	const FLanStats Now = View ? View->GetStats() : FLanStats();

	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, InkTxt(T(FString::Printf(TEXT("ending.%s.title"), *Id)), 46, true, ETextJustify::Center, true), FMargin(0.f, 0.f, 0.f, 14.f));
	AddV(V, InkTxt(T(FString::Printf(TEXT("ending.%s.text"), *Id)), 24, false, ETextJustify::Center, true), FMargin(0.f, 0.f, 0.f, 20.f));
	if (View && View->IsPerfectWeek())
	{
		AddV(V, InkTxt(T(TEXT("ending.perfect.line")), 20, true, ETextJustify::Center, true), FMargin(0.f, 0.f, 0.f, 20.f));
	}
	for (const ELanUiStat Stat : { ELanUiStat::Fear, ELanUiStat::Trust, ELanUiStat::Catness, ELanUiStat::Buzz })
	{
		AddV(V, Row2(InkTxt(StatName(Stat), 22), InkTxt(Num(StatValue(Now, Stat), 0), 22, true)), FMargin(0.f, 2.f));
	}
	AddV(V, InkTxt(T(TEXT("ui.ending.mittens")), 18, false, ETextJustify::Center), FMargin(0.f, 18.f, 0.f, 18.f), false, HAlign_Center);
	AddV(V, Button(T(TEXT("ui.ending.back")), [this]() { Navigate(ELanUiScreen::Title); }, Key(), 28), FMargin(0.f), false, HAlign_Center);
	return ScreenFrame(Sized(Panel(V, Cream(), 20.f, 4.f, FMargin(36.f)), 760.f), 0.8f);
}

// ---------------------------------------------------------------------------------------------
// Pause / Settings
// ---------------------------------------------------------------------------------------------
UWidget* ULanPauseSettings::VolumeRow(const TCHAR* LabelKey, int32 Bus)
{
	const float Value = Binding.GetVolume ? Binding.GetVolume(Bus) : 1.f;
	USlider* S = Slider(Value, [this, Bus](float V)
	{
		if (Binding.SetVolume)
		{
			Binding.SetVolume(Bus, V);
		}
	});
	return Row2(InkTxt(T(LabelKey), 22), Sized(S, 300.f, 28.f));
}

UWidget* ULanPauseSettings::ToggleRow(const FText& Label, UWidget* A, UWidget* B)
{
	UHorizontalBox* H = W<UHorizontalBox>();
	AddH(H, A, FMargin(0.f, 0.f, 8.f, 0.f));
	AddH(H, B);
	return Row2(InkTxt(Label, 22), H);
}

void ULanPauseSettings::SetLanguage(ELanLanguage Language)
{
	LanText::SetLanguage(Language);
	if (Binding.OnLanguageChanged)
	{
		Binding.OnLanguageChanged(Language);
	}
	Rebuild(); // switching rebuilds the visible screen (D6)
}

UWidget* ULanPauseSettings::BuildContent()
{
	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, InkTxt(T(TEXT("ui.settings.title")), 40, true), FMargin(0.f, 0.f, 0.f, 16.f));
	AddV(V, VolumeRow(TEXT("ui.settings.master"), 0), FMargin(0.f, 6.f));
	AddV(V, VolumeRow(TEXT("ui.settings.music"), 1), FMargin(0.f, 6.f));
	AddV(V, VolumeRow(TEXT("ui.settings.sfx"), 2), FMargin(0.f, 6.f));

	const bool bFull = Binding.GetFullscreen ? Binding.GetFullscreen() : false;
	auto Choice = [this](const FText& Label, bool bSelected, TFunction<void()> Fn)
	{
		return Button(Label, MoveTemp(Fn), bSelected ? Shadow() : Cream(), 20);
	};
	auto SetFull = [this](bool bOn)
	{
		if (Binding.SetFullscreen)
		{
			Binding.SetFullscreen(bOn);
		}
		Rebuild();
	};
	AddV(V, ToggleRow(T(TEXT("ui.settings.fullscreen")),
		Choice(T(TEXT("ui.common.on")), bFull, [SetFull]() { SetFull(true); }),
		Choice(T(TEXT("ui.common.off")), !bFull, [SetFull]() { SetFull(false); })), FMargin(0.f, 6.f));

	if (LanText::HasSpanish()) // D6: hidden unless Spanish is complete
	{
		const bool bEn = LanText::GetLanguage() == ELanLanguage::English;
		AddV(V, ToggleRow(T(TEXT("ui.settings.language")),
			Choice(T(TEXT("ui.settings.lang.en")), bEn, [this]() { SetLanguage(ELanLanguage::English); }),
			Choice(T(TEXT("ui.settings.lang.es")), !bEn, [this]() { SetLanguage(ELanLanguage::Spanish); })), FMargin(0.f, 6.f));
	}

	UHorizontalBox* Btns = W<UHorizontalBox>();
	AddH(Btns, Button(T(TEXT("ui.settings.resume")), [this]() { Navigate(ELanUiScreen::Back); }, Key(), 24), FMargin(0.f, 0.f, 12.f, 0.f));
	if (bShowRestart)
	{
		AddH(Btns, Button(T(TEXT("ui.settings.restart")), [this]()
		{
			if (View)
			{
				View->StartRun(View->GetContractId());
			}
			Navigate(ELanUiScreen::Back);
		}, Cream(), 24));
	}
	AddV(V, Btns, FMargin(0.f, 22.f, 0.f, 0.f), false, HAlign_Right);
	return ScreenFrame(Sized(Panel(V, Cream(), 20.f, 4.f, FMargin(32.f)), 640.f), 0.7f);
}

// ---------------------------------------------------------------------------------------------
// Credits
// ---------------------------------------------------------------------------------------------
UWidget* ULanCreditsScreen::BuildContent()
{
	static const TCHAR* Lines[] = {
		TEXT("ui.credits.team"), TEXT("ui.credits.engine"), TEXT("ui.credits.fonts"),
		TEXT("ui.credits.kenney"), TEXT("ui.credits.quaternius"), TEXT("ui.credits.thanks")
	};
	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, Txt(T(TEXT("ui.credits.title")), 52, Cream(), true, ETextJustify::Center), FMargin(0.f, 0.f, 0.f, 24.f), false, HAlign_Center);
	for (const TCHAR* Key_ : Lines)
	{
		AddV(V, Txt(T(Key_), 22, Cream(), false, ETextJustify::Center, true), FMargin(0.f, 6.f), false, HAlign_Center);
	}
	AddV(V, Button(T(TEXT("ui.common.back")), [this]() { Navigate(ELanUiScreen::Title); }, Cream(), 22), FMargin(0.f, 28.f, 0.f, 0.f), false, HAlign_Center);
	return ScreenFrame(Sized(V, 760.f), 0.92f);
}
