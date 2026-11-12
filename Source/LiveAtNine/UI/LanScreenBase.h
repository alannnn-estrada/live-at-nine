// Base widgets for the code-built UI: ULanHostWidget (tree + builders), ULanScreenBase (view binding).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Core/LanRunView.h"
#include "UI/LanUiStyle.h"
#include "LanScreenBase.generated.h"

class UBorder;
class UButton;
class UTextBlock;
class USlider;
class USizeBox;
class UVerticalBox;
class UHorizontalBox;
class UOverlay;
class UVerticalBoxSlot;
class UHorizontalBoxSlot;
class UOverlaySlot;
struct FLanEventRow;

/** Every screen, plus pseudo-target Back (close an overlay such as Settings). */
UENUM(BlueprintType)
enum class ELanUiScreen : uint8
{
	Title,
	Contract,
	Brief,
	Recon,
	Edit,
	Broadcast,
	Debrief,
	Ending,
	Settings,
	Credits,
	Back UMETA(Hidden)
};

/** Hook for audio/motion: fired on every click with a sound key (e.g. "ui.click"). */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanUiFeedback, FName /*Sound key*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanUiNavigate, ELanUiScreen);

/** Horizontal fill bar built from two weighted slots; Set() just changes the weights. */
struct FLanBar
{
	UWidget* Root = nullptr;
	UHorizontalBoxSlot* Fill = nullptr;
	UHorizontalBoxSlot* Rest = nullptr;
	void Set(float Pct01) const;
};

/** Bridges non-dynamic callbacks to UMG's dynamic delegates (owned by the widget that created it). */
UCLASS()
class ULanClickRelay : public UObject
{
	GENERATED_BODY()

public:
	TFunction<void()> OnClick;
	TFunction<void(float)> OnFloat;

	UFUNCTION()
	void HandleClick() { if (OnClick) { OnClick(); } }

	UFUNCTION()
	void HandleFloat(float V) { if (OnFloat) { OnFloat(V); } }
};

/**
 * A UUserWidget whose whole tree is built in C++. The root is a persistent Host border; Rebuild()
 * swaps its content (language switch etc.), so the viewport never holds a stale Slate widget.
 */
UCLASS(Abstract)
class ULanHostWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnLanUiFeedback OnFeedback;

	/** Rebuild the tree from BuildContent(). */
	void Rebuild();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual UWidget* BuildContent() { return nullptr; }
	virtual void OnContentBuilt() {}
	/** HUD screens let world clicks through (only their buttons are hit-testable). */
	virtual bool PassThroughClicks() const { return false; }

	void Feedback(FName Sound) { OnFeedback.Broadcast(Sound); }

	template <class T>
	T* W() { return WidgetTree->ConstructWidget<T>(); }

	// ---- builders (all owned by this widget's tree) ----
	UTextBlock* Txt(const FText& Text, int32 Size = 20, const FLinearColor& Color = FLinearColor::Black, bool bDisplay = false, ETextJustify::Type Just = ETextJustify::Left, bool bWrap = false);
	/** Cream text defaults are chosen by callers; this is ink on whatever. */
	UTextBlock* InkTxt(const FText& Text, int32 Size = 20, bool bDisplay = false, ETextJustify::Type Just = ETextJustify::Left, bool bWrap = false);
	UBorder* Panel(UWidget* Content, const FLinearColor& Fill, float Radius = 16.f, float OutlineWidth = 3.f, FMargin Pad = FMargin(16.f));
	UBorder* Backdrop(UWidget* Content, const FLinearColor& Color);
	USizeBox* Sized(UWidget* Content, float Width, float Height = 0.f);
	UWidget* Spacer(float Width, float Height);
	UButton* Button(const FText& Label, TFunction<void()> OnClick, const FLinearColor& Fill, int32 FontSize = 24, FName Sound = FName("ui.click"));
	UButton* ClickPanel(UWidget* Content, const FLinearColor& Fill, TFunction<void()> OnClick, FName Sound = FName("ui.click"), FMargin Pad = FMargin(20.f, 10.f));
	USlider* Slider(float Value, TFunction<void(float)> OnChange);
	FLanBar Bar(const FLinearColor& Fill, float Height = 24.f);
	UWidget* Pips(int32 Filled, int32 Total, const FLinearColor& On, float PipSize = 14.f, float PipGap = 2.f);
	/** Small label : value row used by stat lists. */
	UWidget* Row2(UWidget* Left, UWidget* Right);
	/** Card face shared by hand cards and storyboard slots (power pips, truth pips, icon, fact line). */
	UWidget* CardFace(const FLanEventRow& Row, bool bFull);
	/** 96x96 code-built glyph for an event id (rounded shapes only; generic star fallback). */
	UWidget* EventIcon(FName EventId);
	/** Dim a widget + disable it. */
	static void SetEnabledLook(UWidget* Widget, bool bEnabled);

	UVerticalBoxSlot* AddV(UVerticalBox* Box, UWidget* Child, FMargin Pad = FMargin(0.f), bool bFill = false, EHorizontalAlignment H = HAlign_Fill);
	UHorizontalBoxSlot* AddH(UHorizontalBox* Box, UWidget* Child, FMargin Pad = FMargin(0.f), bool bFill = false, EVerticalAlignment V = VAlign_Center);
	UOverlaySlot* AddO(UOverlay* Box, UWidget* Child, EHorizontalAlignment H = HAlign_Fill, EVerticalAlignment V = VAlign_Fill, FMargin Pad = FMargin(0.f));

private:
	UPROPERTY()
	TObjectPtr<UBorder> Host;

	UPROPERTY()
	TArray<TObjectPtr<ULanClickRelay>> Relays;

	bool bPassThroughApplied = false;
};

/** Screen bound to an ILanRunView: refreshes only when the view reports a change (coalesced per frame). */
UCLASS(Abstract)
class ULanScreenBase : public ULanHostWidget
{
	GENERATED_BODY()

public:
	FOnLanUiNavigate OnNavigate;

	void SetView(ILanRunView* InView);
	ILanRunView* GetView() const { return View; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void BeginDestroy() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**
	 * Update widgets from View. Called at most once per frame, only after a change (and once after
	 * construct / SetView). Simple screens just call Rebuild() here and read the view in BuildContent().
	 */
	virtual void Refresh() {}
	void MarkDirty() { bDirty = true; }
	void Navigate(ELanUiScreen Target) { OnNavigate.Broadcast(Target); }

	/** Backdrop + centred content (+ optional Menu button top-right that opens Settings). */
	UWidget* ScreenFrame(UWidget* Inner, float BackdropAlpha = 0.9f, bool bMenuButton = false);

	ILanRunView* View = nullptr;

private:
	void Unsubscribe();

	FDelegateHandle ChangedHandle;
	bool bDirty = false;
};
