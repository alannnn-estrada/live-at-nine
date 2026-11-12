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
	Relays.Add(R);
	B->OnClicked.AddDynamic(R, &ULanClickRelay::HandleClick);
	return B;
}

USlider* ULanHostWidget::Slider(float Value, TFunction<void(float)> OnChange)
{
	USlider* S = W<USlider>();
	S->SetValue(Value);
	S->SetStepSize(0.05f);
	S->SetSliderBarColor(LanUi::Cream());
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

UWidget* ULanHostWidget::Pips(int32 Filled, int32 Total, const FLinearColor& On)
{
	UHorizontalBox* Row = W<UHorizontalBox>();
	for (int32 i = 0; i < Total; ++i)
	{
		UBorder* P = W<UBorder>();
		P->SetBrush(LanUi::Box(i < Filled ? On : LanUi::Tint(LanUi::Cream(), LanUi::Ink(), 0.15f), 4.f, 2.f));
		AddH(Row, Sized(P, 14.f, 14.f), FMargin(2.f, 0.f));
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
		Widget->SetRenderOpacity(bEnabled ? 1.f : 0.55f);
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

UWidget* ULanScreenBase::ScreenFrame(UWidget* Inner, float BackdropAlpha, bool bMenuButton)
{
	UOverlay* O = W<UOverlay>();
	AddO(O, Inner, HAlign_Center, VAlign_Center);
	if (bMenuButton)
	{
		AddO(O, Button(LanUi::T(TEXT("ui.common.menu")), [this]() { Navigate(ELanUiScreen::Settings); }, LanUi::Cream(), 18),
			HAlign_Right, VAlign_Top, FMargin(0.f, 24.f, 24.f, 0.f));
	}
	return Backdrop(O, LanUi::WithAlpha(LanUi::Ink(), BackdropAlpha));
}
