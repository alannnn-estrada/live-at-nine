// F3 fps overlay (works in Shipping, where `stat fps` does not). Owned by ULanUiManager.
// Hidden by default; exists as a viewport widget only while visible, so nothing ticks when off.
#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "GenericPlatform/ICursor.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

class SBorder;
class STextBlock;

class SLanFpsOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLanFpsOverlay) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	/** 0.5 s bucket; the ring of them covers ~5 s (min fps = slowest frame, avg = frames / time). */
	struct FBucket
	{
		int32 Frames = 0;
		float Time = 0.f;
		float MaxDt = 0.f;
	};
	static constexpr int32 NumBuckets = 10;
	static constexpr float BucketSec = 0.5f;

	void Flush();

	FSlateBrush Background;
	TSharedPtr<STextBlock> Line1;
	TSharedPtr<STextBlock> Line2;
	FBucket Ring[NumBuckets];
	FBucket Cur;
	int32 Head = 0;
};

/** Pre-input handler: F3 toggles. Never consumes the key. */
class FLanFpsHotkey : public IInputProcessor
{
public:
	DECLARE_DELEGATE(FOnToggle);
	FOnToggle OnToggle;

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
};
