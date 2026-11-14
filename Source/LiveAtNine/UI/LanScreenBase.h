// Base widgets for the code-built UI: ULanHostWidget (tree + builders), ULanScreenBase (view binding).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Core/LanRunView.h"
#include "UI/LanUiMotion.h"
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

	// ---- button motion: hover 1.05, press squash 0.94, spring back (render transform only) ----
	TWeakObjectPtr<UWidget> MotionTarget;
	LanMotion::FSpring Scale;
	/** Optional hover lift/tilt (cards): Lift spring runs 0 (rest) .. 1 (hovered), pressed returns to 0. */
	LanMotion::FSpring Lift;
	float LiftPx = 0.f;
	float TiltDeg = 0.f;
	float HoverScale = 1.05f;
	bool bHover = false;
	bool bDown = false;
	bool bMoving = false;

	UFUNCTION()
	void HandleHover() { bHover = true; Retarget(); }
	UFUNCTION()
	void HandleUnhover() { bHover = false; bDown = false; Retarget(); }
	UFUNCTION()
	void HandlePress() { bDown = true; Retarget(); }
	UFUNCTION()
	void HandleRelease() { bDown = false; Retarget(); }

	void Retarget()
	{
		Scale.Target = LanMotion::ReduceMotion() ? 1.f : (bDown ? 0.94f : (bHover ? HoverScale : 1.f));
		Scale.Stiffness = bDown ? 700.f : 420.f; // press is snappy, release springs back loose
		Scale.Damping = bDown ? 32.f : 18.f;
		Lift.Target = (!LanMotion::ReduceMotion() && bHover && !bDown) ? 1.f : 0.f;
		Lift.Stiffness = bDown ? 700.f : 300.f;
		Lift.Damping = bDown ? 32.f : 14.f; // underdamped: the card lifts with a little overshoot
		bMoving = true;
	}
	/** Kick the spring (tone chip bounce): jump to Peak, spring back. */
	void Bounce(float Peak)
	{
		if (!LanMotion::ReduceMotion())
		{
			Scale.X = Peak;
			Scale.V = 0.f;
			Retarget();
		}
	}
	void TickMotion(float Dt)
	{
		if (!bMoving)
		{
			return;
		}
		UWidget* T = MotionTarget.Get();
		if (!T)
		{
			bMoving = false;
			return;
		}
		const bool bScaleMoving = Scale.Step(Dt);
		const bool bLiftMoving = Lift.Step(Dt);
		bMoving = bScaleMoving || bLiftMoving;
		LanMotion::SetXform(T, FVector2D(0.f, -LiftPx * Lift.X), Scale.X, TiltDeg * Lift.X);
	}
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

	/** Count-up duration in seconds (public: the debrief stamp timing reads it). */
	static constexpr float CountDur = 0.6f;

	/** Rebuild the tree from BuildContent(). */
	void Rebuild();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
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

	// ---- motion (LanUiMotion.h). Tweens tick only while active; durations go through LanMotion::Dur (reduce motion => 0). ----
	using FEaseFn = float (*)(float);
	/**
	 * Tween Key from From to To, restarting. Apply(Value) writes it to widgets and returns false when they are gone
	 * (the tween then stops). A second Play/Track with the same Key replaces the first.
	 */
	void Play(FName Key, float From, float To, float DurSec, float DelaySec, FEaseFn Ease, TFunction<bool(float)> Apply);
	/** Like Play, but keeps the tween state across Rebuild(): same To => continues (rebinds Apply), new To => eases from the value shown now. */
	void Track(FName Key, float To, float DurSec, float DelaySec, FEaseFn Ease, TFunction<bool(float)> Apply, float FirstFrom = 0.f);
	/** Number count-up (0.6 s easeOutQuad). Format (optional) gets the number as {0}. Text only changes when the rounded value does. */
	void CountText(UTextBlock* Text, FName Key, float To, float From = 0.f, int32 Decimals = 0, bool bSign = false, const FText& Format = FText::GetEmpty(), float DelaySec = 0.f);
	/** Eases a FLanBar to Pct01 instead of jumping. */
	void AnimateBar(const FLanBar& InBar, FName Key, float Pct01, float DelaySec = 0.f);
	/** Looping ambient animation: Fn(TimeSeconds) returns false to stop. No-op under reduce motion. */
	void AddLoop(FName Key, TFunction<bool(float)> Fn);
	/** Squash/overshoot a ClickPanel button (tone chip selected). */
	void BounceButton(UButton* Button, float Peak = 1.18f);
	/** Card-style hover for a ClickPanel button: lifts LiftPx up, tilts TiltDeg, scales to HoverScale (spring). Pressed squashes. */
	void HoverStyle(UButton* Button, float LiftPx, float TiltDeg, float HoverScale = 1.03f);
	/** Seconds a CountText / AnimateBar tween takes (screens derive "after the numbers settle" delays from it). */

private:
	struct FTrack
	{
		float From = 0.f;
		float To = 0.f;
		float T = 0.f; // negative = still in the start delay
		float Dur = 0.f;
		FEaseFn Ease = nullptr;
		float Value() const { return Dur <= 0.f ? To : From + (To - From) * (Ease ? Ease(T / Dur) : FMath::Clamp(T / Dur, 0.f, 1.f)); }
		bool Done() const { return T >= Dur; }
	};
	struct FAnim
	{
		FName Key;
		TFunction<bool(float)> Fn; // dt -> still running
	};
	void Launch(FName Key, const FTrack& Init, TFunction<bool(float)> Apply);

	TMap<FName, FTrack> Tracks;
	TArray<FAnim> Anims;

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

	/** Fade out (0.15 s) then RemoveFromParent. Instant under reduce motion. The screen stops reading the view and ignores clicks meanwhile. */
	void Dismiss();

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

	/**
	 * Full-screen backdrops/overlays extend this many slate units past every edge of the screen (negative overlay padding),
	 * so a safe-zone inset, notch margin or DPI rounding on phones can never expose the 3D scene. Interactive content is not oversized.
	 */
	static constexpr float Overscan = 640.f;
	static FMargin Bleed() { return FMargin(-Overscan); }

	/**
	 * Backdrop + centred content (+ optional Menu button top-right that opens Settings).
	 * bFitDown: Inner is wrapped in a down-only ScaleBox (fills the screen, content centred), so a tall screen on a low-height
	 * viewport (phone 20:9 / 16:9) shrinks uniformly instead of being clipped by the top/bottom edge. Never scales up.
	 */
	UWidget* ScreenFrame(UWidget* Inner, float BackdropAlpha = 0.9f, bool bMenuButton = false, bool bFitDown = false);

	ILanRunView* View = nullptr;

	/** Slides/scales in with the screen intro (0.25 s); ScreenFrame sets it to the centred content. Followed across Rebuild(). */
	TWeakObjectPtr<UWidget> IntroBody;
	/** Where IntroBody starts, relative to its resting place. */
	FVector2D IntroOffset = FVector2D(0.f, 24.f);

private:
	void Unsubscribe();
	void StartIntro();

	FDelegateHandle ChangedHandle;
	bool bDirty = false;
};
