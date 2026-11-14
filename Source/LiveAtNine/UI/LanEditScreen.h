// Edit phase: storyboard slots, hand, spice jokers, tone buttons, live preview, Go live.
// Placement: click card then click slot, OR drag a card onto a slot.
#pragma once

#include "CoreMinimal.h"
#include "UI/LanScreenBase.h"
#if __has_include("Core/LanEventRow.h")
#include "Core/LanEventRow.h"
#endif
#include "LanEditScreen.generated.h"

class UWrapBox;
class UTextBlock;
class ULanSlotWidget;
class ULanCardWidget;

/** EXP soft-newsroom: host with a layered "soft surface" builder (shadow + frame + upper-edge highlight), Edit screen only. */
UCLASS(Abstract)
class ULanSoftHostWidget : public ULanHostWidget
{
	GENERATED_BODY()

protected:
	/**
	 * Wraps Content in Overlay[shadow, Frame, highlight]. Frame (out) is the bordered body; callers restyle it via SetBrush.
	 * Shadow is a render-transform offset and the highlight lives in Pad, so layout size equals a plain Panel().
	 */
	UWidget* SoftSurface(UWidget* Content, const FLinearColor& Fill, float Radius, float OutlineWidth, FMargin Pad,
		const FLinearColor& Highlight, float ShadowAlpha, float ShadowDrop, UBorder*& OutFrame);
};

/** One event card: click selects, drag starts a drag-drop (payload = this widget). */
UCLASS()
class ULanCardWidget : public ULanSoftHostWidget
{
	GENERATED_BODY()

public:
	FName EventId;
	/** Called on mouse down (select / toggle). */
	TFunction<void(ULanCardWidget*)> OnPressed;

	void Setup(FName InId, const FLanEventRow& InRow, bool bInInteractive, bool bInUsed);
	void SetSelected(bool bInSelected);
	/** Pops in from below (0.3 s, overshoot) after DelaySec. Used to stagger the hand 40 ms per card. No-op under reduce motion. */
	void PlayPop(float DelaySec);

protected:
	virtual UWidget* BuildContent() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;

private:
	void ApplyFrame();
	/** Pop + hover lift/tilt on the card body (a child, so hit-testing of this widget never moves). */
	void ApplyMotion();

	TWeakObjectPtr<UWidget> Body;
	LanMotion::FSpring Hover;
	bool bHoverMoving = false;
	bool bPopping = false;
	float PopT = 0.f;
	float PopDur = 0.f;

	FLanEventRow Row;
	bool bInteractive = false;
	bool bUsed = false;
	bool bSelected = false;
	UPROPERTY()
	TObjectPtr<UBorder> Frame;
};

/** Storyboard slot: drop target + click target. */
UCLASS()
class ULanSlotWidget : public ULanSoftHostWidget
{
	GENERATED_BODY()

public:
	int32 Index = 0;
	TFunction<void(int32 /*Slot*/)> OnClicked;
	TFunction<void(int32 /*Slot*/, FName /*EventId*/)> OnDropped;

	/** Row == nullptr => empty slot. */
	void SetEvent(const FLanEventRow* InRow);
	/** Hint that a card is selected and this slot can take it. */
	void SetHint(bool bInHint);
	/** Locked-tone day: this slot's tone cannot change (GetLockedSlot). */
	void SetLocked(bool bInLocked);

protected:
	virtual UWidget* BuildContent() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override { return true; }
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	void ApplyFrame();
	/** Dropped card: the card scales 1.12 -> 1 with a spring overshoot, and the slot flashes. */
	void StartSnap();
	void ApplyMotion();

	TWeakObjectPtr<UWidget> SnapBody;
	TWeakObjectPtr<UWidget> Flash;
	LanMotion::FSpring Snap;
	bool bSnapMoving = false;
	float FlashT = 1.f; // seconds since the flash started; >= FlashDur = finished
	static constexpr float FlashDur = 0.25f;

	FLanEventRow Row;
	bool bFilled = false;
	bool bHint = false;
	bool bHover = false;
	bool bLocked = false;
	UPROPERTY()
	TObjectPtr<UBorder> Frame;
	UPROPERTY()
	TObjectPtr<UTextBlock> LockLabel;
};

/** Day-1 tutorial progress. Owned by ULanUiManager (survives screen re-creation: Settings -> Back); reset on a new run. */
struct FLanTutorialState
{
	static constexpr int32 NumSteps = 5; // keys tutorial.1 .. tutorial.5
	bool bPending = true;
	int32 Step = 0;
};

UCLASS()
class ULanEditScreen : public ULanScreenBase
{
	GENERATED_BODY()

public:
	/** Non-null only while the Day-1 tutorial should show (set by the manager before the screen is added). */
	FLanTutorialState* Tutorial = nullptr;

protected:
	virtual UWidget* BuildContent() override;
	virtual void OnContentBuilt() override { MarkDirty(); }
	virtual void Refresh() override;

private:
	void PlaceSelected(int32 Slot);
	void PlaceCard(int32 Slot, FName EventId);
	void OnCardPressed(ULanCardWidget* Card);
	void RebuildHand(const TArray<FName>& Hand, const TArray<FName>& Spice, bool bPop);
	void UpdateSelection();
	void StyleToneButton(int32 Slot, int32 ToneIdx, bool bSelected);
	/** Emoji-like 22x22 pictogram for a tone chip, built from palette shapes (no font glyph, no texture). */
	UWidget* ToneIcon(ETone Tone);
	/** Sized(Content) with a minimum touch height (>= 44 px at phone scale). */
	USizeBox* TouchSized(UWidget* Content);
	/** Full-width in-flow tutorial strip above the cards (only its own buttons are hit-testable). */
	UWidget* BuildTutorial();
	void ApplyTutorialStep();
	void AdvanceTutorial();
	void EndTutorial();

	FName Selected;
	FString HandSignature;
	/** Hand/spice ids only (no "used" marks): the stagger pop plays when this changes, not on every placement. */
	FString HandIdsSignature;
	/** Per tone chip: -1 unknown yet, 0 off, 1 selected (bounce on 0 -> 1). */
	int8 ToneWasSelected[12];

	UPROPERTY()
	TObjectPtr<UWrapBox> HandBox;
	UPROPERTY()
	TObjectPtr<UWrapBox> SpiceBox;
	UPROPERTY()
	TObjectPtr<UTextBlock> DayText;
	UPROPERTY()
	TObjectPtr<UTextBlock> QuotaText;
	UPROPERTY()
	TObjectPtr<UTextBlock> SpiceHeader;
	UPROPERTY()
	TObjectPtr<UBorder> StrikeHolder;
	UPROPERTY()
	TObjectPtr<UTextBlock> TotalText;
	UPROPERTY()
	TObjectPtr<UButton> GoLiveButton;
	UPROPERTY()
	TObjectPtr<UBorder> TutorialRoot;
	UPROPERTY()
	TObjectPtr<UBorder> TutorialPips;
	UPROPERTY()
	TObjectPtr<UTextBlock> TutorialText;
	UPROPERTY()
	TObjectPtr<UTextBlock> TutorialNextLabel;
	UPROPERTY()
	TObjectPtr<UButton> TutorialSkip;
	UPROPERTY()
	TObjectPtr<ULanSlotWidget> SlotWidgets[3];
	/** Index = Slot * 4 + (int32)Tone. */
	UPROPERTY()
	TObjectPtr<UButton> ToneButtons[12];
	UPROPERTY()
	TObjectPtr<UTextBlock> SegText[3];

	FLanBar SegBars[3];
};
