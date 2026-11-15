#include "UI/LanBroadcastOverlay.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "UI/LanUiStyle.h"

using namespace LanUi;

UWidget* ULanBroadcastOverlay::BuildContent()
{
	UOverlay* O = W<UOverlay>();

	// top-left: LIVE badge + day
	UHorizontalBox* Live = W<UHorizontalBox>();
	AddH(Live, Panel(Txt(T(TEXT("ui.common.live")), 28, Cream(), true, ETextJustify::Center), Accent(), 10.f, 3.f, FMargin(16.f, 4.f)), FMargin(0.f, 0.f, 14.f, 0.f));
	DayText = Txt(FText::GetEmpty(), 26, Cream(), true);
	AddH(Live, Panel(DayText, WithAlpha(Ink(), 0.85f), 10.f, 3.f, FMargin(14.f, 4.f)), FMargin(0.f, 0.f, 14.f, 0.f));
	// Speed toggle: label shows the speed a click switches to (2x now, 1x once fast).
	const int32 NextSpeed = Data.Speed == 1 ? 2 : 1;
	AddH(Live, Button(FText::Format(T(TEXT("ui.broadcast.speed")), Num(NextSpeed)), [this, NextSpeed]()
	{
		Data.Speed = NextSpeed;
		OnSpeed.Broadcast(NextSpeed);
		Rebuild(); // relabels the button; chat/meter/headline come back from Data
	}, Cream(), 20, FName("ui.speed")));
	AddO(O, Live, HAlign_Left, VAlign_Top, FMargin(32.f));

	// top-right: rating meter
	UVerticalBox* Meter = W<UVerticalBox>();
	UHorizontalBox* Head = W<UHorizontalBox>();
	AddH(Head, Txt(T(TEXT("ui.broadcast.rating")), 18, Cream(), true), FMargin(0.f), true);
	ShownMeterInt = FMath::RoundToInt(Data.Meter);
	MeterText = Txt(Num(Data.Meter, 0), 44, Accent(), true, ETextJustify::Right);
	AddH(Head, MeterText);
	AddV(Meter, Head);
	MeterBar = Bar(Accent(), 26.f);
	MeterBar.Set(Data.Meter / 100.f);
	AddV(Meter, MeterBar.Root, FMargin(0.f, 6.f, 0.f, 0.f));
	AddO(O, Sized(Panel(Meter, WithAlpha(Ink(), 0.88f), 16.f, 3.f, FMargin(18.f, 10.f)), 380.f), HAlign_Right, VAlign_Top, FMargin(32.f));

	// Chat column (right). Bottom clearance keeps 2-line headlines + ticker free of the bubbles.
	constexpr float ChatColW = 380.f;
	constexpr float SidePad = 32.f;
	constexpr float BottomPad = 28.f;
	constexpr float ChatAboveBottom = 168.f;
	ChatBox = W<UVerticalBox>();
	AddO(O, Sized(ChatBox, ChatColW), HAlign_Right, VAlign_Bottom, FMargin(0.f, 0.f, SidePad, ChatAboveBottom));
	RebuildChat();

	// Bottom band: Skip | lower-third (fills) | chat-width spacer — no overlap at 16:9.
	UHorizontalBox* Bottom = W<UHorizontalBox>();
	AddH(Bottom,
		Button(T(TEXT("ui.broadcast.skip")), [this]() { RequestSkipBroadcast(); }, Cream(), 22, FName("ui.skip")),
		FMargin(0.f, 0.f, 28.f, 0.f), false, VAlign_Bottom);

	UVerticalBox* Lower = W<UVerticalBox>();
	LowerThird = Lower;

	// Reporter badge (intro only; ApplyIntroLook shows/hides it): pulsing ON-AIR dot, LIVE REPORT label, reporter name.
	IntroDot = W<UBorder>();
	IntroDot->SetBrush(Box(Accent(), 8.f, 2.f));
	IntroName = InkTxt(Data.ReporterName, 22, true);
	UVerticalBox* BadgeText = W<UVerticalBox>();
	AddV(BadgeText, InkTxt(T(TEXT("ui.broadcast.live_report")), 14));
	AddV(BadgeText, IntroName);
	UHorizontalBox* BadgeRow = W<UHorizontalBox>();
	AddH(BadgeRow, Sized(IntroDot, 16.f, 16.f), FMargin(0.f, 0.f, 12.f, 0.f));
	AddH(BadgeRow, BadgeText);
	IntroBadge = Panel(BadgeRow, Pink(), 12.f, 3.f, FMargin(14.f, 6.f));
	IntroBadge->SetVisibility(ESlateVisibility::Collapsed);
	AddV(Lower, IntroBadge, FMargin(0.f, 0.f, 0.f, 6.f), false, HAlign_Left);

	// Headline: HeadlineText holds the layout; during the intro typewriter it is transparent and TypeText draws the growing prefix.
	HeadlineText = Txt(Data.Headline, 34, Cream(), true, ETextJustify::Left, true);
	TypeText = Txt(FText::GetEmpty(), 34, Cream(), true, ETextJustify::Left, true);
	TypeText->SetVisibility(ESlateVisibility::Collapsed);
	UOverlay* HeadStack = W<UOverlay>();
	AddO(HeadStack, HeadlineText);
	AddO(HeadStack, TypeText);
	AddV(Lower, Panel(HeadStack, WithAlpha(Ink(), 0.92f), 14.f, 4.f, FMargin(20.f, 10.f)));
	TickerText = InkTxt(Data.Ticker, 20, false, ETextJustify::Left);
	TickerClip = Panel(TickerText, Cream(), 10.f, 3.f, FMargin(18.f, 4.f));
	TickerClip->SetClipping(EWidgetClipping::ClipToBounds);
	AddV(Lower, TickerClip, FMargin(0.f, 6.f, 0.f, 0.f));
	AddH(Bottom, Lower, FMargin(0.f), true, VAlign_Bottom);
	AddH(Bottom, Spacer(ChatColW, 1.f), FMargin(16.f, 0.f, 0.f, 0.f), false, VAlign_Bottom);

	AddO(O, Bottom, HAlign_Fill, VAlign_Bottom, FMargin(SidePad, 0.f, SidePad, BottomPad));

	// CRT treatment: sparse translucent scanlines plus layered edge bars, no texture asset.
	UOverlay* CRT = W<UOverlay>();
	CRT->SetVisibility(ESlateVisibility::HitTestInvisible);
	UVerticalBox* Scanlines = W<UVerticalBox>();
	constexpr int32 ScanlineCount = 90; // 1 px every 8 px at the 720p target.
	for (int32 Line = 0; Line < ScanlineCount; ++Line)
	{
		AddV(Scanlines, Sized(Backdrop(nullptr, WithAlpha(Ink(), 0.07f)), 0.f, 1.f), FMargin(0.f), false, HAlign_Fill);
		if (Line + 1 < ScanlineCount)
		{
			AddV(Scanlines, Spacer(0.f, 7.f), FMargin(0.f), false, HAlign_Fill);
		}
	}
	AddO(CRT, Scanlines, HAlign_Fill, VAlign_Fill);
	auto VignetteEdge = [this, CRT](float Width, float Height, EHorizontalAlignment H, EVerticalAlignment V, float Alpha)
	{
		AddO(CRT, Sized(Backdrop(nullptr, WithAlpha(Ink(), Alpha)), Width, Height), H, V);
	};
	VignetteEdge(0.f, 24.f, HAlign_Fill, VAlign_Top, 0.10f);
	VignetteEdge(0.f, 24.f, HAlign_Fill, VAlign_Bottom, 0.10f);
	VignetteEdge(24.f, 0.f, HAlign_Left, VAlign_Fill, 0.10f);
	VignetteEdge(24.f, 0.f, HAlign_Right, VAlign_Fill, 0.10f);
	VignetteEdge(0.f, 48.f, HAlign_Fill, VAlign_Top, 0.035f);
	VignetteEdge(0.f, 48.f, HAlign_Fill, VAlign_Bottom, 0.035f);
	VignetteEdge(48.f, 0.f, HAlign_Left, VAlign_Fill, 0.035f);
	VignetteEdge(48.f, 0.f, HAlign_Right, VAlign_Fill, 0.035f);
	AddO(O, CRT, HAlign_Fill, VAlign_Fill);
	LowerThird->SetVisibility(Data.Headline.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	TickerClip->SetVisibility(Data.Ticker.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	ApplyIntroLook();
	if (!bClapperPlayed && View && View->GetPhase() == EDayPhase::Broadcast)
	{
		BuildClapper(O);
	}
	return O;
}

void ULanBroadcastOverlay::BuildClapper(UOverlay* Parent)
{
	bClapperPlayed = true;
	bClapperSnapped = false;

	// Clap stick: alternating bars, hinged at its bottom-left corner.
	UHorizontalBox* Stripes = W<UHorizontalBox>();
	for (int32 i = 0; i < 8; ++i)
	{
		AddH(Stripes, Sized(Backdrop(nullptr, (i & 1) ? Cream() : Shadow()), 57.5f, 38.f), FMargin(0.f));
	}
	UBorder* Stick = Panel(Stripes, Cream(), 6.f, 3.f, FMargin(0.f));
	Stick->SetRenderTransformPivot(FVector2D(0.f, 1.f));

	// Board: the three beats of this cut, numbered.
	UVerticalBox* Body = W<UVerticalBox>();
	AddV(Body, Spacer(420.f, 1.f));
	AddV(Body, Txt(T(TEXT("ui.clapper.title")), 30, Cream(), true, ETextJustify::Center), FMargin(0.f, 0.f, 0.f, 6.f));
	AddV(Body, Row2(Txt(T(TEXT("ui.clapper.director")), 18, Key(), true),
		Txt(FText::Format(T(TEXT("ui.clapper.take")), Num(View->GetDayIndex())), 18, Key(), true)), FMargin(0.f, 0.f, 0.f, 8.f));
	static const TCHAR* const SlotKeys[3] = { TEXT("ui.edit.slot.open"), TEXT("ui.edit.slot.middle"), TEXT("ui.edit.slot.close") };
	for (int32 BeatIdx = 0; BeatIdx < LanConst::NumBeats; ++BeatIdx)
	{
		const FBeatPick Pick = View->GetSlot(BeatIdx);
		if (Pick.EventId.IsNone())
		{
			continue;
		}
		AddV(Body, Txt(FText::Format(T(TEXT("ui.clapper.beat")), Num(BeatIdx + 1), T(SlotKeys[BeatIdx]), View->GetEventRow(Pick.EventId).Name, ToneName(Pick.Tone)),
			20, Cream(), false, ETextJustify::Left, true), FMargin(0.f, 2.f));
	}

	UVerticalBox* Board = W<UVerticalBox>();
	AddV(Board, Stick, FMargin(0.f, 0.f, 0.f, 4.f));
	AddV(Board, Panel(Body, Ink(), 10.f, 3.f, FMargin(20.f, 12.f)));

	UOverlay* Layer = W<UOverlay>();
	Layer->SetVisibility(ESlateVisibility::HitTestInvisible);
	UBorder* Dim = Backdrop(nullptr, WithAlpha(Ink(), 0.5f));
	AddO(Layer, Dim, HAlign_Fill, VAlign_Fill);
	UWidget* Sizedboard = Sized(Board, 460.f);
	AddO(Layer, Sizedboard, HAlign_Center, VAlign_Center);
	AddO(Parent, Layer, HAlign_Fill, VAlign_Fill);

	const bool bReduce = LanMotion::ReduceMotion();
	Sizedboard->SetRenderOpacity(bReduce ? 1.f : 0.f);
	if (!bReduce)
	{
		Stick->SetRenderTransformAngle(-26.f);
	}

	// In: the board pops up and the stick is open.
	Track(FName("clap.in"), 1.f, 0.3f, 0.f, [](float T) { return LanMotion::EaseOutBack(T, 1.3f); },
		[Weak = TWeakObjectPtr<UWidget>(Sizedboard)](float E) -> bool
		{
			UWidget* B = Weak.Get();
			if (!B)
			{
				return false;
			}
			LanMotion::SetXform(B, FVector2D::ZeroVector, 0.7f + 0.3f * E, 0.f);
			B->SetRenderOpacity(FMath::Clamp(E * 4.f, 0.f, 1.f));
			return true;
		}, 0.f);
	// Snap: the stick falls shut, the board shakes once, the stamp thud plays.
	Track(FName("clap.snap"), 1.f, 0.1f, 0.5f, nullptr,
		[this, WeakStick = TWeakObjectPtr<UBorder>(Stick), WeakBoard = TWeakObjectPtr<UWidget>(Sizedboard)](float E) -> bool
		{
			UBorder* S = WeakStick.Get();
			UWidget* B = WeakBoard.Get();
			if (!S || !B)
			{
				return false;
			}
			if (!LanMotion::ReduceMotion())
			{
				S->SetRenderTransformAngle(-26.f * (1.f - E));
			}
			if (E >= 1.f && !bClapperSnapped)
			{
				bClapperSnapped = true;
				Feedback(FName("ui.stamp"));
			}
			return true;
		}, 0.f);
	// Out: fade and remove.
	Track(FName("clap.out"), 1.f, 0.3f, bReduce ? 1.2f : 1.7f, nullptr,
		[WeakLayer = TWeakObjectPtr<UOverlay>(Layer)](float E) -> bool
		{
			UOverlay* L = WeakLayer.Get();
			if (!L)
			{
				return false;
			}
			L->SetRenderOpacity(1.f - E);
			if (E >= 1.f)
			{
				L->SetVisibility(ESlateVisibility::Collapsed);
			}
			return true;
		}, 0.f);
}

void ULanBroadcastOverlay::ApplyIntroLook()
{
	const bool bOn = Data.bIntro;
	const int32 Size = bOn ? 28 : 34; // the intro text is longer: no clipping in Spanish
	if (HeadlineText)
	{
		HeadlineText->SetFont(LanUi::Font(true, Size));
	}
	if (TypeText)
	{
		TypeText->SetFont(LanUi::Font(true, Size));
	}
	if (IntroName)
	{
		IntroName->SetText(Data.ReporterName);
	}
	if (IntroBadge)
	{
		IntroBadge->SetVisibility(bOn ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (bOn && IntroDot)
	{
		AddLoop(FName("intro.dot"), [this, Weak = TWeakObjectPtr<UBorder>(IntroDot)](float Time) -> bool
		{
			UBorder* D = Weak.Get();
			if (!D || !Data.bIntro)
			{
				return false;
			}
			const float S = 0.5f + 0.5f * FMath::Sin(Time * 6.f);
			D->SetRenderOpacity(0.45f + 0.55f * S);
			LanMotion::SetXform(D, FVector2D::ZeroVector, 0.85f + 0.3f * S, 0.f);
			return true;
		});
	}
	if (HeadlineText && TypeText)
	{
		const bool bTyping = TypeChars >= 0.f; // mid-typewriter Rebuild(): resume the prefix on the fresh widgets
		HeadlineText->SetRenderOpacity(bTyping ? 0.f : 1.f);
		TypeText->SetVisibility(bTyping ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bTyping)
		{
			TypeText->SetText(FText::FromString(Data.Headline.ToString().Left(TypeShown)));
		}
	}
}

void ULanBroadcastOverlay::FinishTyping()
{
	TypeChars = -1.f;
	TypeShown = 0;
	if (HeadlineText)
	{
		HeadlineText->SetRenderOpacity(1.f);
	}
	if (TypeText)
	{
		TypeText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void ULanBroadcastOverlay::SetIntro(bool bOn, const FText& ReporterName, bool bType)
{
	Data.bIntro = bOn;
	Data.ReporterName = ReporterName;
	FinishTyping();
	ApplyIntroLook();
	if (bOn && bType && !LanMotion::ReduceMotion() && HeadlineText && TypeText && !Data.Headline.IsEmpty())
	{
		TypeChars = 0.f;
		TypeShown = 0;
		ApplyIntroLook(); // hides the full headline, shows the (empty) typed prefix
	}
}

void ULanBroadcastOverlay::OnContentBuilt()
{
	BroadcastElapsed = 0.f;
	bSkipRequested = false;
	MarkDirty();
}

void ULanBroadcastOverlay::RequestSkipBroadcast()
{
	if (bSkipRequested || !View || View->GetPhase() != EDayPhase::Broadcast)
	{
		return;
	}
	bSkipRequested = true;
	View->SkipBroadcast();
}

void ULanBroadcastOverlay::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const bool bReduce = LanMotion::ReduceMotion();
	if (TypeChars >= 0.f)
	{
		// Typewriter (~30 chars/s): the text only changes when a new character appears.
		const FString& Full = Data.Headline.ToString();
		TypeChars += 30.f * InDeltaTime;
		const int32 N = FMath::Min(Full.Len(), FMath::FloorToInt(TypeChars));
		if (bReduce || N >= Full.Len())
		{
			FinishTyping();
		}
		else if (N != TypeShown)
		{
			TypeShown = N;
			if (TypeText)
			{
				TypeText->SetText(FText::FromString(Full.Left(N)));
			}
		}
	}
	if (!FMath::IsNearlyEqual(Data.Meter, MeterTarget))
	{
		constexpr float MeterSpeed = 25.f; // rating points per second
		ApplyMeter(bReduce ? MeterTarget : FMath::FInterpConstantTo(Data.Meter, MeterTarget, InDeltaTime, MeterSpeed));
	}
	// Scrolling ticker: a render translation only, no text rebuild. Reduce motion: static, start of the text, clipped.
	if (bReduce)
	{
		if (TickerOffset != 0.f && TickerText)
		{
			TickerOffset = 0.f;
			TickerText->SetRenderTranslation(FVector2D::ZeroVector);
		}
	}
	else if (TickerText && TickerClip)
	{
		const float ClipW = TickerClip->GetCachedGeometry().GetLocalSize().X;
		const float TextW = TickerText->GetDesiredSize().X;
		constexpr float ClipPadding = 40.f; // border + padding around the text
		if (ClipW > 0.f && TextW > 0.f && TextW + ClipPadding <= ClipW)
		{
			// Short ticker (a speaker label): stays put, no scroll.
			if (TickerOffset != 0.f)
			{
				TickerOffset = 0.f;
				TickerText->SetRenderTranslation(FVector2D::ZeroVector);
			}
		}
		else if (ClipW > 0.f && TextW > 0.f)
		{
			TickerOffset -= 110.f * InDeltaTime;
			if (TickerOffset < -TextW)
			{
				TickerOffset = ClipW;
			}
			TickerText->SetRenderTranslation(FVector2D(TickerOffset, 0.f));
		}
	}
	if (View && View->GetPhase() == EDayPhase::Broadcast)
	{
		BroadcastElapsed += InDeltaTime;
		const float Failsafe = ULanUiSettings::Get()->BroadcastFailsafeSec;
		if (BroadcastElapsed >= Failsafe)
		{
			RequestSkipBroadcast();
		}
	}
}

void ULanBroadcastOverlay::Refresh()
{
	if (DayText && View)
	{
		DayText->SetText(FText::Format(T(TEXT("ui.common.day")), Num(View->GetDayIndex())));
	}
}

void ULanBroadcastOverlay::SetHeadline(const FText& Text)
{
	FinishTyping(); // a new headline overrides a running typewriter
	Data.Headline = Text;
	if (LowerThird)
	{
		// No headline (cleared SpeakLine / feed reset): the whole lower-third hides instead of showing an empty bar.
		LowerThird->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (HeadlineText)
	{
		const bool bChanged = !HeadlineText->GetText().EqualTo(Text);
		HeadlineText->SetText(Text);
		if (bChanged && !Text.IsEmpty() && LowerThird)
		{
			// Lower-third slides in from the left with overshoot (render translation only).
			Play(FName("lowerthird"), -640.f, 0.f, 0.45f, 0.f, [](float T) { return LanMotion::EaseOutBack(T, 1.1f); },
				[Weak = TWeakObjectPtr<UVerticalBox>(LowerThird)](float X) -> bool
				{
					UVerticalBox* L = Weak.Get();
					if (!L)
					{
						return false;
					}
					L->SetRenderTranslation(FVector2D(X, 0.f));
					return true;
				});
		}
	}
}

void ULanBroadcastOverlay::SetTicker(const FText& Text)
{
	Data.Ticker = Text;
	TickerOffset = 0.f;
	if (TickerText)
	{
		TickerText->SetText(Text);
		TickerText->SetRenderTranslation(FVector2D::ZeroVector);
	}
	if (TickerClip)
	{
		TickerClip->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void ULanBroadcastOverlay::SetMeter(float Rating, bool bAnimate)
{
	MeterTarget = FMath::Clamp(Rating, 0.f, 100.f);
	if (!bAnimate)
	{
		ApplyMeter(MeterTarget);
	}
}

void ULanBroadcastOverlay::ApplyMeter(float Value)
{
	Data.Meter = Value;
	if (MeterText)
	{
		const int32 Rounded = FMath::RoundToInt(Value);
		if (Rounded != ShownMeterInt)
		{
			ShownMeterInt = Rounded;
			MeterText->SetText(Num(Value, 0));
		}
		MeterBar.Set(Value / 100.f);
	}
}

void ULanBroadcastOverlay::PushChat(const FText& Text, int32 Segment)
{
	FLanChatLine& L = Data.Chat.AddDefaulted_GetRef();
	L.Text = Text;
	L.Segment = Segment;
	if (Data.Chat.Num() > MaxChatBubbles)
	{
		Data.Chat.RemoveAt(0, Data.Chat.Num() - MaxChatBubbles);
	}
	if (!ChatBox)
	{
		return;
	}
	// Incremental: older bubbles stay untouched, only the new one pops in.
	while (ChatBox->GetChildrenCount() >= MaxChatBubbles)
	{
		ChatBox->RemoveChildAt(0);
	}
	AddChatBubble(Data.Chat.Last(), true);
	if (ChatBox->GetChildrenCount() != Data.Chat.Num())
	{
		RebuildChat(); // out of sync (e.g. SetData raced): fall back to a full rebuild
	}
}

void ULanBroadcastOverlay::ClearChat()
{
	Data.Chat.Reset();
	RebuildChat();
}

void ULanBroadcastOverlay::SetData(const FLanBroadcastData& NewData)
{
	Data = NewData;
	SetHeadline(Data.Headline);
	SetTicker(Data.Ticker);
	SetMeter(Data.Meter);
	RebuildChat();
	ApplyIntroLook(); // badge state restored without retyping
}

void ULanBroadcastOverlay::RebuildChat()
{
	if (!ChatBox)
	{
		return;
	}
	ChatBox->ClearChildren();
	for (const FLanChatLine& L : Data.Chat)
	{
		AddChatBubble(L, false);
	}
}

void ULanBroadcastOverlay::AddChatBubble(const FLanChatLine& L, bool bPop)
{
	const FLinearColor Fill = L.Segment >= 0 ? Tint(Cream(), SegmentColor(L.Segment), 0.35f) : Cream();
	UBorder* Bubble = Panel(InkTxt(L.Text, 18, false, ETextJustify::Left, true), Fill, 14.f, 3.f, FMargin(12.f, 6.f));
	AddV(ChatBox, Bubble, FMargin(0.f, 4.f), false, HAlign_Right);
	if (bPop)
	{
		Bubble->SetRenderTransformPivot(FVector2D(1.f, 1.f)); // grows out of the bottom-right corner
		Play(FName(*FString::Printf(TEXT("chatpop.%d"), ChatSerial++ % 8)), 0.f, 1.f, 0.3f, 0.f, [](float T) { return LanMotion::EaseOutBack(T, 2.2f); },
			[Weak = TWeakObjectPtr<UBorder>(Bubble)](float A) -> bool
			{
				UBorder* B = Weak.Get();
				if (!B)
				{
					return false;
				}
				LanMotion::SetXform(B, FVector2D::ZeroVector, 0.6f + 0.4f * A, 0.f);
				B->SetRenderOpacity(FMath::Clamp(A * 2.f, 0.f, 1.f));
				return true;
			});
	}
}
