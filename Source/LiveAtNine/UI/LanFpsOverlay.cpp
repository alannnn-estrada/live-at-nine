#include "UI/LanFpsOverlay.h"

#include "InputCoreTypes.h"
#include "Input/Events.h"
#include "UI/LanUiStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SLanFpsOverlay::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible); // never blocks clicks
	Background = LanUi::Box(LanUi::WithAlpha(LanUi::Ink(), 0.8f), 6.f, 2.f);

	const FSlateFontInfo F = LanUi::Font(false, 14);
	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Top)
	.Padding(8.f)
	[
		SNew(SBorder)
		.BorderImage(&Background)
		.Padding(FMargin(8.f, 4.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(Line1, STextBlock).Font(F).ColorAndOpacity(LanUi::Cream())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(Line2, STextBlock).Font(F).ColorAndOpacity(LanUi::Key())
			]
		]
	];
}

void SLanFpsOverlay::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (InDeltaTime <= 0.f)
	{
		return;
	}
	Cur.Frames++;
	Cur.Time += InDeltaTime;
	Cur.MaxDt = FMath::Max(Cur.MaxDt, InDeltaTime);
	if (Cur.Time >= BucketSec)
	{
		Flush();
	}
}

void SLanFpsOverlay::Flush()
{
	const float CurFps = Cur.Frames / Cur.Time;
	const float CurMs = 1000.f * Cur.Time / Cur.Frames;
	Ring[Head] = Cur;
	Head = (Head + 1) % NumBuckets;
	Cur = FBucket();

	int32 Frames = 0;
	float Time = 0.f;
	float MaxDt = 0.f;
	for (const FBucket& B : Ring)
	{
		Frames += B.Frames;
		Time += B.Time;
		MaxDt = FMath::Max(MaxDt, B.MaxDt);
	}
	Line1->SetText(FText::Format(LanUi::T(TEXT("ui.fps.label")), LanUi::Num(CurFps), LanUi::Num(CurMs, 1)));
	Line2->SetText(FText::Format(LanUi::T(TEXT("ui.fps.minavg")), LanUi::Num(1.f / MaxDt), LanUi::Num(Frames / Time)));
}

bool FLanFpsHotkey::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::F3 && !InKeyEvent.IsRepeat())
	{
		OnToggle.ExecuteIfBound();
	}
	return false;
}
