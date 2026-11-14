#include "UI/LanScreenBase.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

// ---------------------------------------------------------------------------------------------
// FLanBar
// ---------------------------------------------------------------------------------------------
void FLanBar::Set(float Pct01) const
{
	if (!Fill || !Rest)
	{
		return;
	}
	const float P = FMath::Clamp(Pct01, 0.f, 1.f);
	FSlateChildSize Size(ESlateSizeRule::Fill);
	Size.Value = P;
	Fill->SetSize(Size);
	Size.Value = 1.f - P;
	Rest->SetSize(Size);
}

// ---------------------------------------------------------------------------------------------
// ULanHostWidget
// ---------------------------------------------------------------------------------------------
TSharedRef<SWidget> ULanHostWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!Host)
	{
		Host = WidgetTree->ConstructWidget<UBorder>();
		Host->SetBrush(FSlateNoResource());
		WidgetTree->RootWidget = Host;
		Rebuild();
	}
	return Super::RebuildWidget();
}

void ULanHostWidget::Rebuild()
{
	if (!Host)
	{
		return;
	}
	Relays.Reset();
	const bool bPass = PassThroughClicks();
	SetVisibility(bPass ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Visible);
	Host->SetVisibility(bPass ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Visible);
	Host->SetContent(BuildContent());
	OnContentBuilt();
}

// ---- motion engine ----
void ULanHostWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Idle host: nothing to advance. (Slate ticking is not toggled per widget: subclasses also use NativeTick
	// for dirty refresh / failsafes, so the tick stays registered and this is a cheap early-out.)
	if (Anims.IsEmpty() && Relays.IsEmpty())
	{
		return;
	}
	for (ULanClickRelay* R : Relays)
	{
		if (R && R->bMoving)
		{
			R->TickMotion(InDeltaTime);
		}
	}
	// Backwards so swap-remove is safe. Fn must not add/remove tweens (Apply callbacks only touch widgets).
	for (int32 i = Anims.Num() - 1; i >= 0; --i)
	{
		if (!Anims[i].Fn(InDeltaTime))
		{
			Anims.RemoveAtSwap(i);
		}
	}
}

void ULanHostWidget::Launch(FName Key, const FTrack& Init, TFunction<bool(float)> Apply)
{
	Tracks.FindOrAdd(Key) = Init;
	Anims.RemoveAll([Key](const FAnim& A) { return A.Key == Key; });
	const FTrack& E = Tracks[Key];
	if (!Apply(E.Value()) || E.Done())
	{
		return;
	}
	Anims.Add({ Key, [this, Key, Apply = MoveTemp(Apply)](float Dt) -> bool
	{
		FTrack* T = Tracks.Find(Key);
		if (!T)
		{
			return false;
		}
		T->T += Dt;
		return Apply(T->Value()) && !T->Done();
	} });
}

void ULanHostWidget::Play(FName Key, float From, float To, float DurSec, float DelaySec, FEaseFn Ease, TFunction<bool(float)> Apply)
{
	FTrack Init;
	Init.From = From;
	Init.To = To;
	Init.Dur = LanMotion::Dur(DurSec);
	Init.T = Init.Dur > 0.f ? -DelaySec : 0.f;
	Init.Ease = Ease;
	Launch(Key, Init, MoveTemp(Apply));
}

void ULanHostWidget::Track(FName Key, float To, float DurSec, float DelaySec, FEaseFn Ease, TFunction<bool(float)> Apply, float FirstFrom)
{
	const FTrack* Old = Tracks.Find(Key);
	if (Old && FMath::IsNearlyEqual(Old->To, To))
	{
		const FTrack Same = *Old; // widgets were rebuilt: keep the progress, rebind Apply
		Launch(Key, Same, MoveTemp(Apply));
		return;
	}
	Play(Key, Old ? Old->Value() : FirstFrom, To, DurSec, DelaySec, Ease, MoveTemp(Apply));
}

void ULanHostWidget::CountText(UTextBlock* Text, FName Key, float To, float From, int32 Decimals, bool bSign, const FText& Format, float DelaySec)
{
	const float Scale = FMath::Pow(10.f, static_cast<float>(Decimals));
	Track(Key, To, CountDur, DelaySec, &LanMotion::EaseOutQuad,
		[Weak = TWeakObjectPtr<UTextBlock>(Text), Scale, Decimals, bSign, Format, Last = MAX_int32](float V) mutable -> bool
		{
			UTextBlock* T = Weak.Get();
			if (!T)
			{
				return false;
			}
			const int32 Q = FMath::RoundToInt(V * Scale);
			if (Q != Last)
			{
				Last = Q;
				const FText N = LanUi::Num(V, Decimals, bSign);
				T->SetText(Format.IsEmpty() ? N : FText::Format(Format, N));
			}
			return true;
		}, From);
}

void ULanHostWidget::AnimateBar(const FLanBar& InBar, FName Key, float Pct01, float DelaySec)
{
	Track(Key, FMath::Clamp(Pct01, 0.f, 1.f), CountDur, DelaySec, &LanMotion::EaseOutQuad,
		[F = TWeakObjectPtr<UHorizontalBoxSlot>(InBar.Fill), R = TWeakObjectPtr<UHorizontalBoxSlot>(InBar.Rest)](float V) -> bool
		{
			if (!F.IsValid() || !R.IsValid())
			{
				return false;
			}
			FLanBar B;
			B.Fill = F.Get();
			B.Rest = R.Get();
			B.Set(V);
			return true;
		});
}

void ULanHostWidget::AddLoop(FName Key, TFunction<bool(float)> Fn)
{
	if (LanMotion::ReduceMotion())
	{
		return;
	}
	Anims.RemoveAll([Key](const FAnim& A) { return A.Key == Key; });
	Anims.Add({ Key, [Time = 0.f, Fn = MoveTemp(Fn)](float Dt) mutable -> bool
	{
		Time += Dt;
		return Fn(Time);
	} });
}

void ULanHostWidget::BounceButton(UButton* Button, float Peak)
{
	for (ULanClickRelay* R : Relays)
	{
		if (R && R->MotionTarget.Get() == Button)
		{
			R->Bounce(Peak);
			return;
		}
	}
}

void ULanHostWidget::HoverStyle(UButton* Button, float LiftPx, float TiltDeg, float HoverScale)
{
	for (ULanClickRelay* R : Relays)
	{
		if (R && R->MotionTarget.Get() == Button)
		{
			R->LiftPx = LiftPx;
			R->TiltDeg = TiltDeg;
			R->HoverScale = HoverScale;
			return;
		}
	}
}

UTextBlock* ULanHostWidget::Txt(const FText& Text, int32 Size, const FLinearColor& Color, bool bDisplay, ETextJustify::Type Just, bool bWrap)
{
	UTextBlock* T = W<UTextBlock>();
	T->SetText(Text);
	T->SetFont(LanUi::Font(bDisplay, Size));
	T->SetColorAndOpacity(FSlateColor(Color));
	T->SetJustification(Just);
	T->SetAutoWrapText(bWrap);
	return T;
}

UTextBlock* ULanHostWidget::InkTxt(const FText& Text, int32 Size, bool bDisplay, ETextJustify::Type Just, bool bWrap)
{
	return Txt(Text, Size, LanUi::Ink(), bDisplay, Just, bWrap);
}

UBorder* ULanHostWidget::Panel(UWidget* Content, const FLinearColor& Fill, float Radius, float OutlineWidth, FMargin Pad)
{
	UBorder* B = W<UBorder>();
	B->SetBrush(LanUi::Box(Fill, Radius, OutlineWidth));
	B->SetPadding(Pad);
	if (Content)
	{
		B->SetContent(Content);
	}
	return B;
}

UBorder* ULanHostWidget::Backdrop(UWidget* Content, const FLinearColor& Color)
{
	UBorder* B = W<UBorder>();
	B->SetBrush(FSlateColorBrush(Color));
	if (Color.A <= 0.f)
	{
		B->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	if (Content)
	{
		B->SetContent(Content);
	}
	return B;
}

USizeBox* ULanHostWidget::Sized(UWidget* Content, float Width, float Height)
{
	USizeBox* S = W<USizeBox>();
	if (Width > 0.f)
	{
		S->SetWidthOverride(Width);
	}
	if (Height > 0.f)
	{
		S->SetHeightOverride(Height);
	}
	if (Content)
	{
		S->SetContent(Content);
	}
	return S;
}

UWidget* ULanHostWidget::Spacer(float Width, float Height)
{
	USpacer* S = W<USpacer>();
	S->SetSize(FVector2D(Width, Height));
	return S;
}

UButton* ULanHostWidget::Button(const FText& Label, TFunction<void()> OnClick, const FLinearColor& Fill, int32 FontSize, FName Sound)
{
	return ClickPanel(InkTxt(Label, FontSize, true, ETextJustify::Center), Fill, MoveTemp(OnClick), Sound, FMargin(24.f, 10.f));
}

UButton* ULanHostWidget::ClickPanel(UWidget* Content, const FLinearColor& Fill, TFunction<void()> OnClick, FName Sound, FMargin Pad)
{
	UButton* B = W<UButton>();
	B->SetStyle(LanUi::ButtonStyle(Fill));
	if (UButtonSlot* S = Cast<UButtonSlot>(B->AddChild(Content)))
	{
		S->SetPadding(Pad);
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Fill);
	}
	ULanClickRelay* R = NewObject<ULanClickRelay>(this);
	R->OnClick = [this, Sound, Fn = MoveTemp(OnClick)]()
	{
		Feedback(Sound);
		if (Fn)
		{
			Fn();
		}
	};
	R->MotionTarget = B;
	R->Scale.X = 1.f;
	R->Lift.X = 0.f;
	R->Lift.Target = 0.f;
	Relays.Add(R);
	B->OnClicked.AddDynamic(R, &ULanClickRelay::HandleClick);
	B->OnHovered.AddDynamic(R, &ULanClickRelay::HandleHover);
	B->OnUnhovered.AddDynamic(R, &ULanClickRelay::HandleUnhover);
	B->OnPressed.AddDynamic(R, &ULanClickRelay::HandlePress);
	B->OnReleased.AddDynamic(R, &ULanClickRelay::HandleRelease);
	return B;
}

USlider* ULanHostWidget::Slider(float Value, TFunction<void(float)> OnChange)
{
	USlider* S = W<USlider>();
	S->SetValue(Value);
	S->SetStepSize(0.05f);
	// The Settings panel is cream, so a cream track was invisible (only the handle showed): use translucent ink.
	S->SetSliderBarColor(FLinearColor(LanUi::Ink().R, LanUi::Ink().G, LanUi::Ink().B, 0.35f));
	S->SetSliderHandleColor(LanUi::Key());
	ULanClickRelay* R = NewObject<ULanClickRelay>(this);
	R->OnFloat = [this, Fn = MoveTemp(OnChange)](float V)
	{
		Feedback(FName("ui.slider"));
		if (Fn)
		{
			Fn(V);
		}
	};
	Relays.Add(R);
	S->OnValueChanged.AddDynamic(R, &ULanClickRelay::HandleFloat);
	return S;
}

FLanBar ULanHostWidget::Bar(const FLinearColor& Fill, float Height)
{
	FLanBar B;
	UHorizontalBox* Row = W<UHorizontalBox>();
	UBorder* FillBox = W<UBorder>();
	FillBox->SetBrush(LanUi::Box(Fill, FMath::Max(2.f, Height * 0.5f - 3.f), 0.f));
	B.Fill = AddH(Row, FillBox, FMargin(0.f), true, VAlign_Fill);
	B.Rest = AddH(Row, W<USpacer>(), FMargin(0.f), true, VAlign_Fill);
	UBorder* Track = Panel(Row, LanUi::Tint(LanUi::Cream(), LanUi::Ink(), 0.2f), Height * 0.5f, 3.f, FMargin(3.f));
	B.Root = Sized(Track, 0.f, Height);
	B.Set(0.f);
	return B;
}

UWidget* ULanHostWidget::Pips(int32 Filled, int32 Total, const FLinearColor& On, float PipSize, float PipGap)
{
	UHorizontalBox* Row = W<UHorizontalBox>();
	for (int32 i = 0; i < Total; ++i)
	{
		UBorder* P = W<UBorder>();
		P->SetBrush(LanUi::Box(i < Filled ? On : LanUi::Tint(LanUi::Cream(), LanUi::Ink(), 0.15f), 4.f, 2.f));
		AddH(Row, Sized(P, PipSize, PipSize), FMargin(PipGap, 0.f));
	}
	return Row;
}

UWidget* ULanHostWidget::Row2(UWidget* Left, UWidget* Right)
{
	UHorizontalBox* Row = W<UHorizontalBox>();
	AddH(Row, Left, FMargin(0.f, 0.f, 12.f, 0.f), true);
	AddH(Row, Right);
	return Row;
}

void ULanHostWidget::SetEnabledLook(UWidget* Widget, bool bEnabled)
{
	if (Widget)
	{
		Widget->SetIsEnabled(bEnabled);
	}
}

UVerticalBoxSlot* ULanHostWidget::AddV(UVerticalBox* Box, UWidget* Child, FMargin Pad, bool bFill, EHorizontalAlignment H)
{
	UVerticalBoxSlot* S = Box->AddChildToVerticalBox(Child);
	S->SetPadding(Pad);
	S->SetHorizontalAlignment(H);
	if (bFill)
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	return S;
}

UHorizontalBoxSlot* ULanHostWidget::AddH(UHorizontalBox* Box, UWidget* Child, FMargin Pad, bool bFill, EVerticalAlignment V)
{
	UHorizontalBoxSlot* S = Box->AddChildToHorizontalBox(Child);
	S->SetPadding(Pad);
	S->SetVerticalAlignment(V);
	if (bFill)
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	return S;
}

UOverlaySlot* ULanHostWidget::AddO(UOverlay* Box, UWidget* Child, EHorizontalAlignment H, EVerticalAlignment V, FMargin Pad)
{
	UOverlaySlot* S = Box->AddChildToOverlay(Child);
	S->SetHorizontalAlignment(H);
	S->SetVerticalAlignment(V);
	S->SetPadding(Pad);
	return S;
}

// ---------------------------------------------------------------------------------------------
// ULanScreenBase
// ---------------------------------------------------------------------------------------------
void ULanScreenBase::SetView(ILanRunView* InView)
{
	Unsubscribe();
	View = InView;
	if (View)
	{
		ChangedHandle = View->OnChanged().AddUObject(this, &ULanScreenBase::MarkDirty);
	}
	MarkDirty();
}

void ULanScreenBase::Unsubscribe()
{
	if (View && ChangedHandle.IsValid())
	{
		View->OnChanged().Remove(ChangedHandle);
	}
	ChangedHandle.Reset();
}

void ULanScreenBase::NativeConstruct()
{
	Super::NativeConstruct();
	MarkDirty();
	StartIntro();
}

void ULanScreenBase::StartIntro()
{
	// Whole screen fades in; IntroBody (centred content) also slides up and scales 0.96 -> 1. Backdrop stays put.
	Play(FName("screen"), 0.f, 1.f, 0.25f, 0.f, &LanMotion::EaseOutCubic, [this](float A) -> bool
	{
		SetRenderOpacity(A);
		LanMotion::SetXform(IntroBody.Get(), IntroOffset * (1.f - A), 0.96f + 0.04f * A, 0.f);
		return true;
	});
}

void ULanScreenBase::Dismiss()
{
	Unsubscribe();
	View = nullptr; // stop refreshing while fading out
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (LanMotion::Dur(0.15f) <= 0.f)
	{
		RemoveFromParent();
		return;
	}
	Play(FName("screen"), GetRenderOpacity(), 0.f, 0.15f, 0.f, &LanMotion::EaseOutQuad, [this](float A) -> bool
	{
		SetRenderOpacity(A);
		if (A <= 0.f)
		{
			RemoveFromParent();
			return false;
		}
		return true;
	});
}

void ULanScreenBase::NativeDestruct()
{
	Unsubscribe();
	Super::NativeDestruct();
}

void ULanScreenBase::BeginDestroy()
{
	Unsubscribe();
	Super::BeginDestroy();
}

void ULanScreenBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bDirty && View)
	{
		bDirty = false;
		Refresh();
	}
}

UWidget* ULanScreenBase::ScreenFrame(UWidget* Inner, float BackdropAlpha, bool bMenuButton, bool bFitDown)
{
	UOverlay* O = W<UOverlay>();
	AddO(O, Backdrop(nullptr, LanUi::WithAlpha(LanUi::Ink(), BackdropAlpha)), HAlign_Fill, VAlign_Fill, Bleed()); // sibling, so the intro can move the content only; full-bleed
	if (bFitDown)
	{
		UScaleBox* Fit = W<UScaleBox>();
		Fit->SetStretch(EStretch::ScaleToFit);
		Fit->SetStretchDirection(EStretchDirection::DownOnly);
		Fit->SetContent(Inner);
		Fit->SetVisibility(ESlateVisibility::SelfHitTestInvisible); // empty margins stay click-through; Inner keeps its own hit-testing
		Inner = Fit;
		AddO(O, Inner, HAlign_Fill, VAlign_Fill);
	}
	else
	{
		AddO(O, Inner, HAlign_Center, VAlign_Center);
	}
	IntroBody = Inner;
	if (bMenuButton)
	{
		AddO(O, Button(LanUi::T(TEXT("ui.common.menu")), [this]() { Navigate(ELanUiScreen::Settings); }, LanUi::Cream(), 18),
			HAlign_Right, VAlign_Top, FMargin(0.f, 24.f, 24.f, 0.f));
	}
	return O;
}
