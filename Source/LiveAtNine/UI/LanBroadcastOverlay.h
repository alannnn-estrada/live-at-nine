// Broadcast phase HUD: LIVE badge, rating meter, chat bubbles, lower-third headline, ticker.
// Content is pushed by main/gameplay (OnBroadcastBeat etc.) through the setters below.
#pragma once

#include "CoreMinimal.h"
#include "UI/LanScreenBase.h"
#include "LanBroadcastOverlay.generated.h"

class UTextBlock;
class UVerticalBox;
class UBorder;
class UOverlay;

/** Speed button on the Broadcast overlay: Multiplier is 1 or 2. Main binds it to time dilation. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanUiSpeed, int32 /*Multiplier*/);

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
	/** Speed button state (1 or 2). */
	int32 Speed = 1;
	TArray<FLanChatLine> Chat;
	/** Reporter intro (before beat 0): badge with the name over the lower-third. */
	bool bIntro = false;
	FText ReporterName;
};

UCLASS()
class ULanBroadcastOverlay : public ULanScreenBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxChatBubbles = 5;

	void SetHeadline(const FText& Text);
	void SetTicker(const FText& Text);
	/** Rating 0..100. bAnimate: ease the bar/number toward Rating in Tick instead of jumping. */
	void SetMeter(float Rating, bool bAnimate = false);
	void PushChat(const FText& Text, int32 Segment = -1);
	void ClearChat();
	/**
	 * Reporter intro on/off. On: pink reporter badge (pulsing ON-AIR dot, name, LIVE REPORT) over the lower-third, headline font 28.
	 * bType (and no Reduce Motion): the current headline (set it first) is typed out at ~30 chars/s. Off: badge hidden, font 34.
	 */
	void SetIntro(bool bOn, const FText& ReporterName, bool bType = true);
	void SetData(const FLanBroadcastData& NewData);
	const FLanBroadcastData& GetData() const { return Data; }

	/** Fired when the player toggles the speed button (1 <-> 2). */
	FOnLanUiSpeed OnSpeed;

protected:
	virtual UWidget* BuildContent() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void OnContentBuilt() override;
	virtual void Refresh() override;
	virtual bool PassThroughClicks() const override { return true; }

private:
	void RebuildChat();
	/** bPop: the bubble pops in (scale + fade, overshoot). */
	void AddChatBubble(const FLanChatLine& Line, bool bPop);
	void RequestSkipBroadcast();
	/** The clapperboard that opens the broadcast: your three beats, numbered, then a snap. Plays once per overlay. */
	void BuildClapper(UOverlay* Parent);
	/** Writes the shown meter value (Data.Meter) to the widgets; text only when the rounded number changes. */
	void ApplyMeter(float Value);
	/** Syncs badge visibility, name and headline font size with Data.bIntro (widgets may not exist yet). */
	void ApplyIntroLook();
	/** Cancels the typewriter and shows the full headline. */
	void FinishTyping();

	FLanBroadcastData Data;
	/** Typewriter state: characters of the headline shown so far (fractional), < 0 = not typing. */
	float TypeChars = -1.f;
	int32 TypeShown = 0;
	/** Where the animated meter is heading (Data.Meter is the value currently shown). */
	float MeterTarget = 0.f;
	int32 ShownMeterInt = -1;
	FLanBar MeterBar;
	float TickerOffset = 0.f;
	int32 ChatSerial = 0;
	/** Seconds spent on this Broadcast presentation (reset when the overlay rebuilds). */
	float BroadcastElapsed = 0.f;
	bool bSkipRequested = false;
	bool bClapperPlayed = false;
	bool bClapperSnapped = false;

	/** Clips the ticker; the text slides inside it. */
	UPROPERTY()
	TObjectPtr<UBorder> TickerClip;

	/** Headline + ticker block; slides in from the left whenever the headline changes. */
	UPROPERTY()
	TObjectPtr<UVerticalBox> LowerThird;

	UPROPERTY()
	TObjectPtr<UTextBlock> DayText;
	UPROPERTY()
	TObjectPtr<UTextBlock> HeadlineText;
	UPROPERTY()
	TObjectPtr<UTextBlock> TickerText;
	/** Same font/wrap as HeadlineText, drawn over it while typing (HeadlineText keeps the layout at opacity 0). */
	UPROPERTY()
	TObjectPtr<UTextBlock> TypeText;
	UPROPERTY()
	TObjectPtr<UBorder> IntroBadge;
	UPROPERTY()
	TObjectPtr<UBorder> IntroDot;
	UPROPERTY()
	TObjectPtr<UTextBlock> IntroName;
	UPROPERTY()
	TObjectPtr<UTextBlock> MeterText;
	UPROPERTY()
	TObjectPtr<UVerticalBox> ChatBox;
};
