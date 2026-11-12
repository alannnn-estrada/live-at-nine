#include "UI/LanEditScreen.h"

#include "Blueprint/DragDropOperation.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateNoResource.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WrapBox.h"
#include "InputCoreTypes.h"
#include "UObject/Package.h"

using namespace LanUi;

// ---------------------------------------------------------------------------------------------
// Card face (shared by cards and slots)
// ---------------------------------------------------------------------------------------------
UWidget* ULanHostWidget::CardFace(const FLanEventRow& Row, bool bFull)
{
	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, InkTxt(Row.Name, bFull ? 20 : 18, true, ETextJustify::Center, true), FMargin(0.f, 0.f, 0.f, 6.f));
	if (bFull)
	{
		UWidget* Icon = nullptr;
		if (!Row.Icon.IsNull())
		{
			UImage* Img = W<UImage>();
			Img->SetBrushFromSoftTexture(Row.Icon, false);
			Icon = Img;
		}
		else
		{
			Icon = Panel(nullptr, Ground(), 12.f, 3.f, FMargin(0.f)); // placeholder until icons exist
		}
		AddV(V, Sized(Icon, 96.f, 96.f), FMargin(0.f, 0.f, 0.f, 8.f), false, HAlign_Center);
	}
	AddV(V, Row2(InkTxt(T(TEXT("ui.card.power")), 14), Pips(Row.Intensity, 5, Accent())), FMargin(0.f, 2.f));
	AddV(V, Row2(InkTxt(T(TEXT("ui.card.truth")), 14), Pips(Row.Truth, 3, Ink())), FMargin(0.f, 2.f));
	if (bFull && !Row.FactLine.IsEmpty())
	{
		AddV(V, InkTxt(Row.FactLine, 13, false, ETextJustify::Center, true), FMargin(0.f, 6.f, 0.f, 0.f));
	}
	return V;
}

// ---------------------------------------------------------------------------------------------
// ULanCardWidget
// ---------------------------------------------------------------------------------------------
void ULanCardWidget::Setup(FName InId, const FLanEventRow& InRow, bool bInInteractive, bool bInUsed)
{
	EventId = InId;
	Row = InRow;
	bInteractive = bInInteractive;
	bUsed = bInUsed;
	Rebuild();
}

void ULanCardWidget::SetSelected(bool bInSelected)
{
	if (bSelected != bInSelected)
	{
		bSelected = bInSelected;
		ApplyFrame();
	}
}

void ULanCardWidget::ApplyFrame()
{
	if (Frame)
	{
		const FLinearColor& Sel = Shadow();
		Frame->SetBrush(Box(Cream(), 14.f, bSelected ? 7.f : 4.f, bSelected ? &Sel : nullptr));
	}
}

UWidget* ULanCardWidget::BuildContent()
{
	Frame = Panel(Sized(CardFace(Row, true), 150.f), Cream(), 14.f, 4.f, FMargin(10.f));
	ApplyFrame();
	SetRenderOpacity(bUsed ? 0.5f : 1.f);
	return Frame;
}

FReply ULanCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bInteractive || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}
	if (OnPressed)
	{
		OnPressed(this);
	}
	return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
}

void ULanCardWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	ULanCardWidget* Ghost = CreateWidget<ULanCardWidget>(this, ULanCardWidget::StaticClass());
	Ghost->Setup(EventId, Row, false, false);
	UDragDropOperation* Op = NewObject<UDragDropOperation>(GetTransientPackage());
	Op->DefaultDragVisual = Ghost;
	Op->Payload = this;
	Op->Pivot = EDragPivot::MouseDown;
	OutOperation = Op;
	Feedback(FName("ui.drag"));
}

// ---------------------------------------------------------------------------------------------
// ULanSlotWidget
// ---------------------------------------------------------------------------------------------
void ULanSlotWidget::SetEvent(const FLanEventRow* InRow)
{
	const bool bNowFilled = InRow != nullptr;
	if (bNowFilled == bFilled && (!bNowFilled || Row.Id == InRow->Id))
	{
		return;
	}
	bFilled = bNowFilled;
	if (InRow)
	{
		Row = *InRow;
	}
	Rebuild();
}

void ULanSlotWidget::SetHint(bool bInHint)
{
	if (bHint != bInHint)
	{
		bHint = bInHint;
		ApplyFrame();
	}
}

void ULanSlotWidget::SetLocked(bool bInLocked)
{
	if (bLocked != bInLocked)
	{
		bLocked = bInLocked;
		ApplyFrame();
		if (LockLabel)
		{
			LockLabel->SetVisibility(bLocked ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void ULanSlotWidget::ApplyFrame()
{
	if (Frame)
	{
		// Locked uses Shadow outline (not Accent — reserved for rating/live per ART.md).
		const FLinearColor Outline = bLocked ? Shadow() : (bHover ? Key() : (bHint ? Shadow() : Cream()));
		const float Width = bLocked ? 6.f : ((bHover || bHint) ? 6.f : 4.f);
		Frame->SetBrush(Box(Tint(Ink(), Shadow(), 0.2f), 16.f, Width, &Outline));
	}
}

UWidget* ULanSlotWidget::BuildContent()
{
	static const TCHAR* LabelKeys[] = { TEXT("ui.edit.slot.open"), TEXT("ui.edit.slot.middle"), TEXT("ui.edit.slot.close") };

	UWidget* Inner = bFilled
		? static_cast<UWidget*>(Panel(Sized(CardFace(Row, false), 150.f), Cream(), 12.f, 3.f, FMargin(10.f)))
		: static_cast<UWidget*>(Txt(T(TEXT("ui.edit.drop")), 18, WithAlpha(Cream(), 0.65f), false, ETextJustify::Center, true));
	UOverlay* Center = W<UOverlay>();
	AddO(Center, Inner, HAlign_Center, VAlign_Center);

	Frame = Panel(Sized(Center, 190.f, 190.f), Ink(), 16.f, 4.f, FMargin(12.f));
	ApplyFrame();

	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, Txt(T(LabelKeys[FMath::Clamp(Index, 0, 2)]), 24, Cream(), true, ETextJustify::Center), FMargin(0.f, 0.f, 0.f, 6.f), false, HAlign_Center);
	AddV(V, Frame);
	LockLabel = Txt(T(TEXT("ui.edit.locked")), 16, Shadow(), true, ETextJustify::Center);
	LockLabel->SetVisibility(bLocked ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	AddV(V, LockLabel, FMargin(0.f, 6.f, 0.f, 0.f), false, HAlign_Center);
	return V;
}

FReply ULanSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (OnClicked && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnClicked(Index);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void ULanSlotWidget::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	bHover = true;
	ApplyFrame();
}

void ULanSlotWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	bHover = false;
	ApplyFrame();
}

bool ULanSlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	bHover = false;
	ApplyFrame();
	const ULanCardWidget* Card = InOperation ? Cast<ULanCardWidget>(InOperation->Payload) : nullptr;
	if (!Card || !OnDropped)
	{
		return false;
	}
	OnDropped(Index, Card->EventId);
	return true;
}

// ---------------------------------------------------------------------------------------------
// ULanEditScreen
// ---------------------------------------------------------------------------------------------
UWidget* ULanEditScreen::BuildContent()
{
	UVerticalBox* V = W<UVerticalBox>();

	// ---- top bar
	UHorizontalBox* Top = W<UHorizontalBox>();
	DayText = Txt(FText::GetEmpty(), 38, Cream(), true);
	QuotaText = Txt(FText::GetEmpty(), 26, Key(), true);
	StrikeHolder = W<UBorder>();
	StrikeHolder->SetBrush(FSlateNoResource());
	AddH(Top, DayText, FMargin(0.f), true);
	AddH(Top, QuotaText, FMargin(0.f, 0.f, 24.f, 0.f));
	AddH(Top, Txt(T(TEXT("ui.edit.slips")), 18, Cream()), FMargin(0.f, 0.f, 8.f, 0.f));
	AddH(Top, StrikeHolder, FMargin(0.f, 0.f, 24.f, 0.f));
	AddH(Top, Button(T(TEXT("ui.common.menu")), [this]() { Navigate(ELanUiScreen::Settings); }, Cream(), 18));
	AddV(V, Top, FMargin(0.f, 0.f, 0.f, 12.f));

	// ---- storyboard: 3 slots + 4 tone buttons each
	UHorizontalBox* Board = W<UHorizontalBox>();
	for (int32 s = 0; s < 3; ++s)
	{
		ULanSlotWidget* SW = CreateWidget<ULanSlotWidget>(this, ULanSlotWidget::StaticClass());
		SW->Index = s;
		SW->OnClicked = [this](int32 SlotIdx) { PlaceSelected(SlotIdx); };
		SW->OnDropped = [this](int32 SlotIdx, FName Id) { PlaceCard(SlotIdx, Id); };
		SW->OnFeedback.AddWeakLambda(this, [this](FName Sound) { Feedback(Sound); });
		SlotWidgets[s] = SW;

		UHorizontalBox* Tones = W<UHorizontalBox>();
		for (int32 t = 0; t < 4; ++t)
		{
			const ETone Tone = static_cast<ETone>(t);
			UButton* B = Button(ToneName(Tone), [this, s, Tone]()
			{
				if (View)
				{
					View->SetTone(s, Tone);
				}
			}, ToneColor(Tone), 16, FName("ui.tone"));
			ToneButtons[s * 4 + t] = B;
			AddH(Tones, B, FMargin(3.f, 0.f), true);
		}
		UVerticalBox* Col = W<UVerticalBox>();
		AddV(Col, SW, FMargin(0.f), false, HAlign_Center);
		AddV(Col, Sized(Tones, 300.f), FMargin(0.f, 10.f, 0.f, 0.f), false, HAlign_Center);
		AddH(Board, Col, FMargin(18.f, 0.f), false, VAlign_Top);
	}
	AddV(V, Board, FMargin(0.f, 0.f, 0.f, 14.f), false, HAlign_Center);

	// ---- live preview bar + Go live
	UHorizontalBox* Prev = W<UHorizontalBox>();
	for (int32 s = 0; s < 3; ++s)
	{
		UVerticalBox* Col = W<UVerticalBox>();
		AddV(Col, Txt(SegmentName(s), 16, Cream()));
		SegBars[s] = Bar(SegmentColor(s), 20.f);
		AddV(Col, SegBars[s].Root, FMargin(0.f, 4.f));
		SegText[s] = Txt(FText::GetEmpty(), 16, Cream(), true);
		AddV(Col, SegText[s]);
		AddH(Prev, Sized(Col, 230.f), FMargin(10.f, 0.f), false, VAlign_Top);
	}
	UVerticalBox* Total = W<UVerticalBox>();
	AddV(Total, Txt(T(TEXT("ui.edit.rating")), 14, Cream(), false, ETextJustify::Center), FMargin(0.f), false, HAlign_Center);
	TotalText = Txt(FText::GetEmpty(), 56, Accent(), true, ETextJustify::Center);
	AddV(Total, TotalText, FMargin(0.f), false, HAlign_Center);
	AddH(Prev, Total, FMargin(24.f, 0.f), true);
	GoLiveButton = Button(T(TEXT("ui.edit.golive")), [this]()
	{
		if (View)
		{
			View->GoLive();
		}
	}, Accent(), 30, FName("ui.golive"));
	AddH(Prev, GoLiveButton, FMargin(0.f));
	UVerticalBox* PrevBox = W<UVerticalBox>();
	AddV(PrevBox, Txt(T(TEXT("ui.edit.preview")), 14, Shadow()), FMargin(0.f, 0.f, 0.f, 4.f));
	AddV(PrevBox, Prev);
	AddV(V, Panel(PrevBox, Tint(Ink(), Shadow(), 0.18f), 16.f, 3.f, FMargin(16.f)), FMargin(0.f, 0.f, 0.f, 14.f));

	// ---- hand + spice
	HandBox = W<UWrapBox>();
	HandBox->SetInnerSlotPadding(FVector2D(12.f, 12.f));
	SpiceBox = W<UWrapBox>();
	SpiceBox->SetInnerSlotPadding(FVector2D(12.f, 12.f));
	UVerticalBox* HandCol = W<UVerticalBox>();
	AddV(HandCol, Txt(T(TEXT("ui.edit.hand")), 20, Key(), true), FMargin(0.f, 0.f, 0.f, 6.f));
	AddV(HandCol, HandBox);
	UVerticalBox* SpiceCol = W<UVerticalBox>();
	AddV(SpiceCol, Txt(T(TEXT("ui.edit.spice")), 20, Key(), true), FMargin(0.f, 0.f, 0.f, 6.f));
	AddV(SpiceCol, SpiceBox);
	UHorizontalBox* Cards = W<UHorizontalBox>();
	AddH(Cards, HandCol, FMargin(0.f, 0.f, 24.f, 0.f), true, VAlign_Top);
	AddH(Cards, Sized(SpiceCol, 400.f), FMargin(0.f), false, VAlign_Top);
	AddV(V, Cards);

	HandSignature.Reset(); // force a hand rebuild on next Refresh
	return ScreenFrame(Sized(V, 1500.f), 0.92f);
}

void ULanEditScreen::StyleToneButton(int32 SlotIdx, int32 ToneIdx, bool bSelected)
{
	if (UButton* B = ToneButtons[SlotIdx * 4 + ToneIdx])
	{
		const FLinearColor C = ToneColor(static_cast<ETone>(ToneIdx));
		B->SetStyle(ButtonStyle(bSelected ? C : Tint(C, Cream(), 0.6f), 12.f, bSelected ? 5.f : 2.f));
	}
}

void ULanEditScreen::RebuildHand(const TArray<FName>& Hand, const TArray<FName>& Spice)
{
	TSet<FName> Used;
	for (int32 s = 0; s < 3; ++s)
	{
		Used.Add(View->GetSlot(s).EventId);
	}
	auto AddCards = [this, &Used](UWrapBox* Box, const TArray<FName>& Ids)
	{
		Box->ClearChildren();
		for (const FName& Id : Ids)
		{
			ULanCardWidget* C = CreateWidget<ULanCardWidget>(this, ULanCardWidget::StaticClass());
			C->Setup(Id, View->GetEventRow(Id), true, Used.Contains(Id));
			C->OnPressed = [this](ULanCardWidget* Card) { OnCardPressed(Card); };
			C->OnFeedback.AddWeakLambda(this, [this](FName Sound) { Feedback(Sound); });
			Box->AddChildToWrapBox(C);
		}
	};
	AddCards(HandBox, Hand);
	AddCards(SpiceBox, Spice);
}

void ULanEditScreen::UpdateSelection()
{
	for (UWrapBox* Box : { HandBox.Get(), SpiceBox.Get() })
	{
		for (UWidget* Child : Box->GetAllChildren())
		{
			if (ULanCardWidget* C = Cast<ULanCardWidget>(Child))
			{
				C->SetSelected(!Selected.IsNone() && C->EventId == Selected);
			}
		}
	}
	for (ULanSlotWidget* S : SlotWidgets)
	{
		if (S)
		{
			S->SetHint(!Selected.IsNone());
		}
	}
}

void ULanEditScreen::OnCardPressed(ULanCardWidget* Card)
{
	Selected = (Selected == Card->EventId) ? NAME_None : Card->EventId;
	Feedback(FName("ui.select"));
	UpdateSelection();
}

void ULanEditScreen::PlaceSelected(int32 SlotIdx)
{
	if (!View)
	{
		return;
	}
	if (!Selected.IsNone())
	{
		PlaceCard(SlotIdx, Selected);
	}
	else if (!View->GetSlot(SlotIdx).EventId.IsNone())
	{
		PlaceCard(SlotIdx, NAME_None); // click a filled slot with nothing selected: take the card back
	}
}

void ULanEditScreen::PlaceCard(int32 SlotIdx, FName EventId)
{
	if (!View)
	{
		return;
	}
	View->PlaceCard(SlotIdx, EventId);
	Selected = NAME_None;
	Feedback(FName("ui.place"));
	MarkDirty();
	UpdateSelection();
}

void ULanEditScreen::Refresh()
{
	if (!View || !DayText)
	{
		return;
	}
	DayText->SetText(FText::Format(T(TEXT("ui.common.day")), Num(View->GetDayIndex())));
	QuotaText->SetText(FText::Format(T(TEXT("ui.edit.quota")), Num(View->GetQuota())));
	StrikeHolder->SetContent(Pips(View->GetStrikes(), 3, Accent()));

	// storyboard + tones (locked slot: tone buttons disabled; SetTone is also a no-op on the view)
	const int32 Locked = View->GetLockedSlot();
	FString Used;
	for (int32 s = 0; s < 3; ++s)
	{
		const FBeatPick Pick = View->GetSlot(s);
		const bool bFilled = !Pick.EventId.IsNone();
		const bool bSlotLocked = (s == Locked);
		if (bFilled)
		{
			const FLanEventRow Row = View->GetEventRow(Pick.EventId);
			SlotWidgets[s]->SetEvent(&Row);
			Used += Pick.EventId.ToString();
		}
		else
		{
			SlotWidgets[s]->SetEvent(nullptr);
		}
		SlotWidgets[s]->SetLocked(bSlotLocked);
		Used += TEXT("/");
		for (int32 t = 0; t < 4; ++t)
		{
			StyleToneButton(s, t, static_cast<int32>(Pick.Tone) == t);
			const bool bToneOk = View->IsToneUnlocked(static_cast<ETone>(t));
			SetEnabledLook(ToneButtons[s * 4 + t], bToneOk && !bSlotLocked);
		}
	}

	// live preview
	const FBroadcastResult Pv = View->GetPreview();
	for (int32 s = 0; s < 3; ++s)
	{
		SegBars[s].Set(Pv.SegmentRating[s] / 100.f);
		SegText[s]->SetText(Num(Pv.SegmentRating[s], 0));
	}
	TotalText->SetText(Num(Pv.Rating, 0));
	SetEnabledLook(GoLiveButton, View->CanGoLive());

	// hand: rebuild only when the card set or the "used" marks change
	const TArray<FName> Hand = View->GetHand();
	const TArray<FName> Spice = View->GetSpice();
	FString Sig = Used + TEXT("|");
	for (const FName& N : Hand) { Sig += N.ToString() + TEXT(","); }
	Sig += TEXT("|");
	for (const FName& N : Spice) { Sig += N.ToString() + TEXT(","); }
	if (Sig != HandSignature)
	{
		HandSignature = Sig;
		RebuildHand(Hand, Spice);
	}
	UpdateSelection();
}
