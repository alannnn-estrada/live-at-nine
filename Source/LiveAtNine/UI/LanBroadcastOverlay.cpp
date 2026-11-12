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

	// right: chat bubbles
	ChatBox = W<UVerticalBox>();
	AddO(O, Sized(ChatBox, 380.f), HAlign_Right, VAlign_Bottom, FMargin(0.f, 0.f, 32.f, 210.f));
	RebuildChat();

	// bottom: lower third + ticker
	UVerticalBox* Lower = W<UVerticalBox>();
	HeadlineText = Txt(Data.Headline, 36, Cream(), true, ETextJustify::Left, true);
	AddV(Lower, Panel(HeadlineText, WithAlpha(Ink(), 0.92f), 14.f, 4.f, FMargin(24.f, 12.f)));
	TickerText = InkTxt(Data.Ticker, 20, false, ETextJustify::Left);
	TickerClip = Panel(TickerText, Cream(), 10.f, 3.f, FMargin(18.f, 4.f));
	TickerClip->SetClipping(EWidgetClipping::ClipToBounds);
	AddV(Lower, TickerClip, FMargin(24.f, 6.f, 24.f, 0.f));
	AddO(O, Lower, HAlign_Fill, VAlign_Bottom, FMargin(60.f, 0.f, 60.f, 32.f));

	// Skip / failsafe: same ILanRunView::SkipBroadcast intent (Broadcast -> Debrief).
	AddO(O, Button(T(TEXT("ui.broadcast.skip")), [this]() { RequestSkipBroadcast(); }, Cream(), 22, FName("ui.skip")),
		HAlign_Left, VAlign_Bottom, FMargin(32.f, 0.f, 0.f, 32.f));
	return O;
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
	if (!FMath::IsNearlyEqual(Data.Meter, MeterTarget))
	{
		constexpr float MeterSpeed = 25.f; // rating points per second
		ApplyMeter(FMath::FInterpConstantTo(Data.Meter, MeterTarget, InDeltaTime, MeterSpeed));
	}
	// Scrolling ticker: a render translation only, no text rebuild.
	if (TickerText && TickerClip)
	{
		const float ClipW = TickerClip->GetCachedGeometry().GetLocalSize().X;
		const float TextW = TickerText->GetDesiredSize().X;
		if (ClipW > 0.f && TextW > 0.f)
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
	Data.Headline = Text;
	if (HeadlineText)
	{
		HeadlineText->SetText(Text);
	}
}

void ULanBroadcastOverlay::SetTicker(const FText& Text)
{
	Data.Ticker = Text;
	TickerOffset = 0.f;
	if (TickerText)
	{
		TickerText->SetText(Text);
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
	RebuildChat();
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
		const FLinearColor Fill = L.Segment >= 0 ? Tint(Cream(), SegmentColor(L.Segment), 0.35f) : Cream();
		AddV(ChatBox, Panel(InkTxt(L.Text, 18, false, ETextJustify::Left, true), Fill, 14.f, 3.f, FMargin(12.f, 6.f)), FMargin(0.f, 4.f), false, HAlign_Right);
	}
}
