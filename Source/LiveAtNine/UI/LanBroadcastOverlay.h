// Broadcast phase HUD: LIVE badge, rating meter, chat bubbles, lower-third headline, ticker.
// Content is pushed by main/gameplay (OnBroadcastBeat etc.) through the setters below.
#pragma once

#include "CoreMinimal.h"
#include "UI/LanScreenBase.h"
#include "LanBroadcastOverlay.generated.h"

class UTextBlock;
class UVerticalBox;

struct FLanChatLine
{
	FText Text;
	/** 0 Families, 1 Skeptics, 2 Thrill-seekers, -1 none (tints the bubble). */
	int32 Segment = -1;
};

/** Plain state of the overlay, so it survives screen re-creation (the manager keeps one). */
struct FLanBroadcastData
{
	FText Headline;
	FText Ticker;
	/** Rating 0..100. */
	float Meter = 0.f;
	TArray<FLanChatLine> Chat;
};

UCLASS()
class ULanBroadcastOverlay : public ULanScreenBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxChatBubbles = 5;

	void SetHeadline(const FText& Text);
	void SetTicker(const FText& Text);
	/** Rating 0..100. */
	void SetMeter(float Rating);
	void PushChat(const FText& Text, int32 Segment = -1);
	void ClearChat();
	void SetData(const FLanBroadcastData& NewData);
	const FLanBroadcastData& GetData() const { return Data; }

protected:
	virtual UWidget* BuildContent() override;
	virtual void OnContentBuilt() override { MarkDirty(); }
	virtual void Refresh() override;
	virtual bool PassThroughClicks() const override { return true; }

private:
	void RebuildChat();

	FLanBroadcastData Data;
	FLanBar MeterBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> DayText;
	UPROPERTY()
	TObjectPtr<UTextBlock> HeadlineText;
	UPROPERTY()
	TObjectPtr<UTextBlock> TickerText;
	UPROPERTY()
	TObjectPtr<UTextBlock> MeterText;
	UPROPERTY()
	TObjectPtr<UVerticalBox> ChatBox;
};
