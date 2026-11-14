#include "UI/LanEditScreen.h"

#include "Blueprint/DragDropOperation.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateNoResource.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WrapBox.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Rendering/SlateRenderer.h"
#include "UObject/Package.h"

using namespace LanUi;

// ---------------------------------------------------------------------------------------------
// Event glyphs: rounded boxes on a 96x96 canvas, ART.md palette only (no textures).
// ---------------------------------------------------------------------------------------------
UWidget* ULanHostWidget::EventIcon(FName Id)
{
	UCanvasPanel* C = W<UCanvasPanel>();

	// Radius < 0 => pill/circle. Angle rotates around the shape centre.
	auto S = [this, C](float X, float Y, float Wd, float Ht, const FLinearColor& Fill, float R = -1.f, float Angle = 0.f, float Outline = 2.f)
	{
		UBorder* B = W<UBorder>();
		B->SetBrush(Box(Fill, R < 0.f ? FMath::Min(Wd, Ht) * 0.5f : R, Outline));
		if (Angle != 0.f)
		{
			B->SetRenderTransformAngle(Angle);
		}
		if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(C->AddChild(B)))
		{
			Slot->SetAutoSize(false);
			Slot->SetPosition(FVector2D(X, Y));
			Slot->SetSize(FVector2D(Wd, Ht));
		}
	};

	auto Cat = [&S](float Cx, float Cy, float K, const FLinearColor& Fur)
	{
		S(Cx - 18.f * K - 7.f * K, Cy - 22.f * K, 14.f * K, 14.f * K, Fur, 3.f * K, 45.f);
		S(Cx + 18.f * K - 7.f * K, Cy - 22.f * K, 14.f * K, 14.f * K, Fur, 3.f * K, 45.f);
		S(Cx - 23.f * K, Cy - 20.f * K, 46.f * K, 40.f * K, Fur);
		S(Cx - 12.f * K, Cy - 6.f * K, 6.f * K, 6.f * K, Ink(), -1.f, 0.f, 0.f);
		S(Cx + 6.f * K, Cy - 6.f * K, 6.f * K, 6.f * K, Ink(), -1.f, 0.f, 0.f);
		S(Cx - 3.f * K, Cy + 3.f * K, 6.f * K, 5.f * K, Pink(), -1.f, 0.f, 0.f);
	};

	auto Cloud = [&S](float Y)
	{
		S(12.f, Y + 14.f, 72.f, 24.f, Cream(), 12.f);
		S(22.f, Y, 30.f, 30.f, Cream());
		S(42.f, Y - 6.f, 36.f, 36.f, Cream());
		S(20.f, Y + 18.f, 58.f, 16.f, Cream(), 0.f, 0.f, 0.f); // hides the seams between the lumps
	};

	auto Person = [&S](float Cx, float Top, float K, const FLinearColor& Col)
	{
		S(Cx - 8.f * K, Top, 16.f * K, 16.f * K, Key());
		S(Cx - 12.f * K, Top + 18.f * K, 24.f * K, 30.f * K, Col, 8.f * K);
	};

	const FString Name = Id.ToString();
	if (Name == TEXT("cat"))
	{
		Cat(48.f, 52.f, 1.1f, Key());
	}
	else if (Name == TEXT("catparade"))
	{
		Cat(24.f, 62.f, 0.55f, Key());
		Cat(72.f, 62.f, 0.55f, Pink());
		Cat(48.f, 46.f, 0.7f, Cream());
	}
	else if (Name == TEXT("giantcat"))
	{
		Cat(48.f, 58.f, 1.45f, Key());
		S(60.f, 6.f, 26.f, 14.f, Shadow(), 7.f); // tiny city block it is about to stomp
	}
	else if (Name == TEXT("rain"))
	{
		Cloud(10.f);
		S(24.f, 58.f, 7.f, 16.f, Shadow(), 3.f, 15.f);
		S(44.f, 66.f, 7.f, 16.f, Shadow(), 3.f, 15.f);
		S(64.f, 58.f, 7.f, 16.f, Shadow(), 3.f, 15.f);
	}
	else if (Name == TEXT("fishrain"))
	{
		Cloud(6.f);
		for (int32 i = 0; i < 2; ++i)
		{
			const float X = 20.f + 34.f * i;
			const float Y = 58.f + 12.f * i;
			S(X, Y, 28.f, 16.f, Pink());
			S(X + 22.f, Y + 1.f, 14.f, 14.f, Pink(), 3.f, 45.f);
			S(X + 5.f, Y + 5.f, 4.f, 4.f, Ink(), -1.f, 0.f, 0.f);
		}
	}
	else if (Name == TEXT("traffic"))
	{
		S(22.f, 28.f, 52.f, 30.f, Cream(), 12.f);
		S(8.f, 44.f, 80.f, 26.f, Pink(), 10.f);
		S(28.f, 34.f, 16.f, 12.f, Shadow(), 3.f, 0.f, 0.f);
		S(50.f, 34.f, 16.f, 12.f, Shadow(), 3.f, 0.f, 0.f);
		S(18.f, 62.f, 20.f, 20.f, Ink());
		S(58.f, 62.f, 20.f, 20.f, Ink());
		S(81.f, 50.f, 7.f, 8.f, Glow(), 3.f, 0.f, 0.f);
	}
	else if (Name == TEXT("crowd"))
	{
		Person(24.f, 24.f, 0.9f, Shadow());
		Person(72.f, 24.f, 0.9f, Pink());
		Person(48.f, 14.f, 1.1f, Cream());
	}
	else if (Name == TEXT("blackout"))
	{
		S(26.f, 8.f, 44.f, 44.f, Tint(Glow(), Ink(), 0.8f));
		S(36.f, 48.f, 24.f, 20.f, Cream(), 5.f);
		S(40.f, 70.f, 16.f, 8.f, Ink(), 4.f);
		S(6.f, 40.f, 84.f, 7.f, Key(), 3.f, -40.f); // "off" slash
	}
	else if (Name == TEXT("flood"))
	{
		S(36.f, 14.f, 24.f, 20.f, Cream(), 3.f);
		S(32.f, 6.f, 32.f, 12.f, Pink(), 4.f);
		S(6.f, 40.f, 84.f, 18.f, Shadow(), 9.f);
		S(14.f, 62.f, 74.f, 18.f, Tint(Shadow(), Cream(), 0.35f), 9.f);
		S(6.f, 80.f, 84.f, 10.f, Shadow(), 5.f);
	}
	else if (Name == TEXT("hurricane"))
	{
		S(8.f, 8.f, 80.f, 80.f, Shadow());
		S(20.f, 20.f, 56.f, 56.f, Cream());
		S(30.f, 30.f, 36.f, 36.f, Shadow());
		S(40.f, 40.f, 16.f, 16.f, Cream());
	}
	else if (Name == TEXT("sinkhole"))
	{
		S(6.f, 52.f, 84.f, 12.f, Cream(), 6.f); // street
		S(16.f, 40.f, 64.f, 36.f, Tint(Ground(), Ink(), 0.35f));
		S(26.f, 46.f, 44.f, 24.f, Ink());
		S(36.f, 14.f, 24.f, 18.f, Pink(), 5.f); // car on the edge
	}
	else if (Name == TEXT("flying"))
	{
		S(10.f, 14.f, 28.f, 20.f, Pink(), 5.f, -20.f);
		S(54.f, 10.f, 26.f, 26.f, Key(), 5.f, 25.f);
		S(16.f, 52.f, 22.f, 30.f, Cream(), 5.f, 15.f);
		S(52.f, 50.f, 32.f, 18.f, Shadow(), 5.f, -30.f);
		S(38.f, 36.f, 20.f, 20.f, Glow(), 5.f, 45.f);
	}
	else if (Name == TEXT("ufo"))
	{
		// beam first so the saucer overlaps it
		S(34.f, 50.f, 28.f, 38.f, Tint(Glow(), Ground(), 0.4f), 6.f, 0.f, 0.f);
		S(30.f, 6.f, 36.f, 34.f, Cream());
		S(8.f, 26.f, 80.f, 28.f, Shadow());
		S(22.f, 36.f, 8.f, 8.f, Glow(), -1.f, 0.f, 0.f);
		S(44.f, 36.f, 8.f, 8.f, Glow(), -1.f, 0.f, 0.f);
		S(66.f, 36.f, 8.f, 8.f, Glow(), -1.f, 0.f, 0.f);
	}
	else if (Name == TEXT("pigeons"))
	{
		S(14.f, 34.f, 50.f, 34.f, Shadow());
		S(52.f, 20.f, 26.f, 26.f, Shadow());
		S(76.f, 30.f, 12.f, 6.f, Key(), 3.f);
		S(63.f, 28.f, 5.f, 5.f, Ink(), -1.f, 0.f, 0.f);
		S(4.f, 40.f, 24.f, 12.f, Cream(), 6.f, 20.f); // tail
		S(30.f, 68.f, 4.f, 14.f, Key(), 2.f, 0.f, 0.f);
		S(44.f, 68.f, 4.f, 14.f, Key(), 2.f, 0.f, 0.f);
	}
	else if (Name == TEXT("zoompop"))
	{
		S(30.f, 20.f, 36.f, 62.f, Pink(), 8.f);
		S(30.f, 14.f, 36.f, 12.f, Key(), 5.f);
		S(36.f, 38.f, 24.f, 24.f, Cream(), 6.f, 0.f, 0.f);
		S(8.f, 8.f, 14.f, 14.f, Glow(), 3.f, 45.f); // pop sparks
		S(76.f, 14.f, 12.f, 12.f, Glow(), 3.f, 45.f);
		S(78.f, 62.f, 10.f, 10.f, Glow(), 3.f, 45.f);
	}
	else if (Name == TEXT("expert"))
	{
		S(8.f, 10.f, 52.f, 28.f, Cream(), 10.f); // speech bubble
		S(18.f, 18.f, 32.f, 4.f, Ink(), 2.f, 0.f, 0.f);
		S(18.f, 26.f, 22.f, 4.f, Ink(), 2.f, 0.f, 0.f);
		S(54.f, 42.f, 28.f, 28.f, Key());
		S(58.f, 52.f, 8.f, 8.f, Cream(), -1.f, 0.f, 1.5f); // glasses
		S(70.f, 52.f, 8.f, 8.f, Cream(), -1.f, 0.f, 1.5f);
		S(48.f, 70.f, 40.f, 20.f, Shadow(), 10.f);
	}
	else
	{
		// generic fallback: four-point star
		S(24.f, 24.f, 48.f, 48.f, Glow(), 6.f);
		S(24.f, 24.f, 48.f, 48.f, Key(), 6.f, 45.f);
	}

	return Sized(Panel(C, Ground(), 12.f, 3.f, FMargin(0.f)), 96.f, 96.f);
}

// ---------------------------------------------------------------------------------------------
// Card face (shared by cards and slots)
// ---------------------------------------------------------------------------------------------
namespace
{
	constexpr int32 DescFontSize = 14;
	constexpr int32 DescMaxLines = 3;
	constexpr float DescWidth = 150.f - 6.f; // card text width minus slack for wrap rounding
	constexpr int32 DescFallbackChars = 40;  // used when Slate is not up (headless tests)

	/** Greedy word wrap with measured widths. */
	int32 CountLines(const TArray<FString>& Words, int32 Count, const TSharedRef<FSlateFontMeasure>& M, const FSlateFontInfo& F)
	{
		int32 Lines = 1;
		FString Line;
		for (int32 i = 0; i < Count; ++i)
		{
			const FString Try = Line.IsEmpty() ? Words[i] : Line + TEXT(" ") + Words[i];
			if (!Line.IsEmpty() && M->Measure(Try, F).X > DescWidth)
			{
				++Lines;
				Line = Words[i];
			}
			else
			{
				Line = Try;
			}
		}
		return Lines;
	}

	/** Shortens Desc (word boundary + "...") so it wraps to <= DescMaxLines. Returns the 3-line box height. */
	float FitDescription(FString& Desc, const FSlateFontInfo& F)
	{
		TArray<FString> Words;
		Desc.ParseIntoArray(Words, TEXT(" "), true);
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
		{
			const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			int32 Keep = Words.Num();
			if (CountLines(Words, Keep, M, F) > DescMaxLines)
			{
				// Largest word prefix that still fits once "…" is appended to its last word.
				for (Keep = Words.Num() - 1; Keep > 1; --Keep)
				{
					TArray<FString> Cut(Words.GetData(), Keep);
					Cut.Last() += TEXT("…");
					if (CountLines(Cut, Keep, M, F) <= DescMaxLines)
					{
						break;
					}
				}
				Desc = FString::Join(TArray<FString>(Words.GetData(), FMath::Max(Keep, 1)), TEXT(" ")).TrimEnd() + TEXT("…");
			}
			return static_cast<float>(M->GetMaxCharacterHeight(F) * DescMaxLines) + 2.f;
		}
		if (Desc.Len() > DescFallbackChars)
		{
			const int32 Cut = Desc.Left(DescFallbackChars).Find(TEXT(" "), ESearchCase::IgnoreCase, ESearchDir::FromEnd);
			Desc = Desc.Left(Cut > 0 ? Cut : DescFallbackChars).TrimEnd() + TEXT("…");
		}
		return 84.f;
	}
}

namespace
{
	constexpr float FullInnerW = 150.f;    // CardWidget content width
	constexpr float CompactInnerW = 142.f; // SlotWidget content width
	constexpr float CompactInnerH = 170.f; // slot 190 minus its 2x10 card padding
	constexpr float PipSz = 12.f;
	constexpr float PipGp = 1.5f;
	constexpr float LabelGap = 8.f;
	constexpr int32 StatFontMax = 15;
	constexpr int32 StatFontMin = 11;
	constexpr int32 TitleFontMin = 14;
	constexpr float WrapSlack = 6.f;
	constexpr float SoftCardRadius = 16.f; // EXP soft-newsroom: 12-18 px corners
	constexpr float SoftSlotRadius = 18.f;

	/** Cream nudged 5% toward navy so the pure-cream upper-edge highlight is visible. Palette blend, no new colour. */
	FLinearColor SoftFace() { return Tint(Cream(), Ink(), 0.05f); }

	TSharedPtr<FSlateFontMeasure> GetMeasure()
	{
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
		{
			return FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		}
		return nullptr;
	}

	/** Steps Base down (min TitleFontMin) until the widest word of Name fits InnerW (a word cannot wrap). */
	int32 FitTitleSize(const FString& Name, int32 Base, float InnerW)
	{
		const TSharedPtr<FSlateFontMeasure> M = GetMeasure();
		if (!M)
		{
			return Base;
		}
		TArray<FString> Words;
		Name.ParseIntoArray(Words, TEXT(" "), true);
		for (int32 Size = Base; Size > TitleFontMin; --Size)
		{
			const FSlateFontInfo F = Font(true, Size);
			float Widest = 0.f;
			for (const FString& Wd : Words)
			{
				Widest = FMath::Max(Widest, M->Measure(Wd, F).X);
			}
			if (Widest <= InnerW - WrapSlack)
			{
				return Size;
			}
		}
		return TitleFontMin;
	}

	float TextHeight(const TSharedPtr<FSlateFontMeasure>& M, bool bDisplay, int32 Size)
	{
		return M ? static_cast<float>(M->GetMaxCharacterHeight(Font(bDisplay, Size))) : Size * 1.4f;
	}

	/** Font size at which both stat labels fit in the label column; Width gets the shared column width. */
	int32 FitStatLabels(const FText& A, const FText& B, float InnerW, int32 NumPips, float& Width)
	{
		const float Budget = InnerW - NumPips * (PipSz + 2.f * PipGp) - LabelGap;
		const TSharedPtr<FSlateFontMeasure> M = GetMeasure();
		for (int32 Size = StatFontMax; Size >= StatFontMin; --Size)
		{
			Width = M ? FMath::Max(M->Measure(A.ToString(), Font(true, Size)).X, M->Measure(B.ToString(), Font(true, Size)).X)
			          : Size * 5.f * 0.85f;
			if (Width <= Budget || Size == StatFontMin)
			{
				Width += 2.f; // rounding slack, never let the text clip
				return Size;
			}
		}
		return StatFontMin;
	}
}

UWidget* ULanHostWidget::CardFace(const FLanEventRow& Row, bool bFull)
{
	const float InnerW = bFull ? FullInnerW : CompactInnerW;
	const TSharedPtr<FSlateFontMeasure> M = GetMeasure();

	// Stat labels: one shared, measured column width so label and pips can never overlap.
	const FText PowerLabel = T(TEXT("ui.card.power"));
	const FText TruthLabel = T(TEXT("ui.card.truth"));
	float LabelW = 0.f;
	const int32 StatSize = FitStatLabels(PowerLabel, TruthLabel, InnerW, 5, LabelW);
	const float StatRowH = FMath::Max(TextHeight(M, true, StatSize), PipSz) + 4.f;

	// Title: font stepped down per card until its widest word fits; box is exactly 2 lines tall.
	const int32 TitleSize = FitTitleSize(Row.Name.ToString(), bFull ? 20 : 16, InnerW);
	const float TitleH = TextHeight(M, true, TitleSize) * 2.f + 2.f;
	const float IconSz = bFull ? 96.f : 48.f;
	const float TitleGap = bFull ? 6.f : 4.f;
	const float IconGap = bFull ? 8.f : 4.f;

	// Compact view keeps POWER always; TRUTH only if the slot's inner height can hold it.
	const bool bShowTruth = bFull || (TitleH + TitleGap + IconSz + IconGap + 2.f * StatRowH <= CompactInnerH);

	UVerticalBox* V = W<UVerticalBox>();
	{
		UOverlay* TitleBox = W<UOverlay>();
		AddO(TitleBox, InkTxt(Row.Name, TitleSize, true, ETextJustify::Center, true), HAlign_Fill, VAlign_Center);
		USizeBox* TitleSized = Sized(TitleBox, 0.f, TitleH);
		TitleSized->SetClipping(EWidgetClipping::ClipToBounds);
		AddV(V, TitleSized, FMargin(0.f, 0.f, 0.f, TitleGap));
	}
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
			Icon = EventIcon(Row.Id);
		}
		if (bFull)
		{
			AddV(V, Sized(Icon, 96.f, 96.f), FMargin(0.f, 0.f, 0.f, 8.f), false, HAlign_Center);
		}
		else
		{
			// Compact (slotted) view: same icon scaled down so the slot (190x190) still fits name + icon + stats.
			UScaleBox* Scaled = W<UScaleBox>();
			Scaled->SetContent(Sized(Icon, 96.f, 96.f));
			AddV(V, Sized(Scaled, IconSz, IconSz), FMargin(0.f, 0.f, 0.f, IconGap), false, HAlign_Center);
		}
	}
	const auto StatRow = [&](const FText& Label, int32 Filled, int32 Total, const FLinearColor& On)
	{
		UHorizontalBox* R = W<UHorizontalBox>();
		AddH(R, Sized(InkTxt(Label, StatSize, true), LabelW), FMargin(0.f, 0.f, LabelGap, 0.f));
		AddH(R, W<USpacer>(), FMargin(0.f), true);
		AddH(R, Pips(Filled, Total, On, PipSz, PipGp));
		return R;
	};
	AddV(V, StatRow(PowerLabel, Row.Intensity, 5, Accent()), FMargin(0.f, 2.f));
	if (bShowTruth)
	{
		AddV(V, StatRow(TruthLabel, Row.Truth, 3, Ink()), FMargin(0.f, 2.f));
	}
	// Some rows only ship an anchor line; keep the card legible until a FactLine key is added.
	const FText Description = !Row.FactLine.IsEmpty() ? Row.FactLine : Row.AnchorLine;
	if (bFull && !Description.IsEmpty())
	{
		// Wrap never ellipsizes by line count: FitDescription cuts at a word boundary so it wraps to <= 3 lines,
		// and the box is exactly 3 lines tall (+ clip) so nothing can paint past the card border.
		FString Desc = Description.ToString();
		const float BoxH = FitDescription(Desc, Font(false, DescFontSize));
		UTextBlock* DescriptionText = InkTxt(FText::FromString(Desc), DescFontSize, false, ETextJustify::Center, true);
		USizeBox* DescBox = Sized(DescriptionText, 0.f, BoxH);
		DescBox->SetClipping(EWidgetClipping::ClipToBounds);
		AddV(V, DescBox, FMargin(0.f, 6.f, 0.f, 0.f));
	}
	return V;
}

// ---------------------------------------------------------------------------------------------
// Soft surface (EXP soft-newsroom)
// ---------------------------------------------------------------------------------------------
UWidget* ULanSoftHostWidget::SoftSurface(UWidget* Content, const FLinearColor& Fill, float Radius, float OutlineWidth, FMargin Pad,
	const FLinearColor& Highlight, float ShadowAlpha, float ShadowDrop, UBorder*& OutFrame)
{
	UOverlay* O = W<UOverlay>();

	// Restrained shadow: same size as the frame, drawn ShadowDrop px lower via render transform (no layout change).
	UBorder* Under = W<UBorder>();
	Under->SetBrush(Box(WithAlpha(Ink(), ShadowAlpha), Radius, 0.f));
	Under->SetRenderTranslation(FVector2D(0.f, ShadowDrop));
	Under->SetVisibility(ESlateVisibility::HitTestInvisible);
	AddO(O, Under);

	OutFrame = Panel(Content, Fill, Radius, OutlineWidth, Pad);
	AddO(O, OutFrame);

	// Upper-edge highlight: a thin rounded bar tucked inside the frame's top padding, clear of the content.
	UBorder* Hi = W<UBorder>();
	Hi->SetBrush(Box(Highlight, 1.5f, 0.f));
	Hi->SetVisibility(ESlateVisibility::HitTestInvisible);
	USizeBox* HiBar = Sized(Hi, 0.f, 3.f);
	HiBar->SetVisibility(ESlateVisibility::HitTestInvisible);
	const float Inset = OutlineWidth + Radius * 0.45f;
	AddO(O, HiBar, HAlign_Fill, VAlign_Top, FMargin(Inset, OutlineWidth + 2.f, Inset, 0.f));
	return O;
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
	Hover.X = 0.f;
	Hover.Target = 0.f;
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
		Frame->SetBrush(Box(SoftFace(), SoftCardRadius, bSelected ? 4.f : 2.f, bSelected ? &Sel : nullptr));
	}
}

UWidget* ULanCardWidget::BuildContent()
{
	UBorder* F = nullptr;
	UWidget* Root = SoftSurface(Sized(CardFace(Row, true), 150.f), SoftFace(), SoftCardRadius, 2.f, FMargin(10.f),
		Cream(), 0.22f, 3.f, F);
	Frame = F;
	ApplyFrame();
	SetRenderOpacity(bUsed ? 0.5f : 1.f);
	Body = Root;
	ApplyMotion();
	return Root;
}

void ULanCardWidget::PlayPop(float DelaySec)
{
	PopDur = LanMotion::Dur(0.3f);
	if (PopDur <= 0.f)
	{
		return;
	}
	PopT = -DelaySec;
	bPopping = true;
	ApplyMotion(); // hidden until its turn
}

void ULanCardWidget::ApplyMotion()
{
	UWidget* B = Body.Get();
	if (!B)
	{
		return;
	}
	const float P = PopDur > 0.f ? FMath::Clamp(PopT / PopDur, 0.f, 1.f) : 1.f;
	const float Back = LanMotion::EaseOutBack(P, 1.4f);
	LanMotion::SetXform(B, FVector2D(0.f, (1.f - Back) * 48.f - 6.f * Hover.X), 0.92f + 0.08f * Back, 2.f * Hover.X);
	B->SetRenderOpacity(LanMotion::EaseOutQuad(P * 2.f));
}

void ULanCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	bool bMoved = false;
	if (bPopping)
	{
		PopT += InDeltaTime;
		bPopping = PopT < PopDur;
		bMoved = true;
	}
	if (bHoverMoving)
	{
		bHoverMoving = Hover.Step(InDeltaTime);
		bMoved = true;
	}
	if (bMoved)
	{
		ApplyMotion();
	}
}

void ULanCardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (bInteractive && !LanMotion::ReduceMotion())
	{
		Hover.Target = 1.f; // lift 6 px + 2 deg tilt
		bHoverMoving = true;
	}
}

void ULanCardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	Hover.Target = 0.f;
	bHoverMoving = true;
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
	if (bFilled)
	{
		StartSnap();
	}
}

void ULanSlotWidget::StartSnap()
{
	if (LanMotion::ReduceMotion())
	{
		return;
	}
	Snap.X = 1.12f;
	Snap.V = 0.f;
	Snap.Target = 1.f;
	Snap.Stiffness = 520.f;
	Snap.Damping = 17.f; // underdamped: one small overshoot
	bSnapMoving = true;
	FlashT = 0.f;
	ApplyMotion();
}

void ULanSlotWidget::ApplyMotion()
{
	LanMotion::SetXform(SnapBody.Get(), FVector2D::ZeroVector, Snap.X, 0.f);
	if (UWidget* F = Flash.Get())
	{
		F->SetRenderOpacity(FlashT >= FlashDur ? 0.f : 0.55f * (1.f - LanMotion::EaseOutQuad(FlashT / FlashDur)));
	}
}

void ULanSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	bool bMoved = false;
	if (bSnapMoving)
	{
		bSnapMoving = Snap.Step(InDeltaTime);
		bMoved = true;
	}
	if (FlashT < FlashDur)
	{
		FlashT += InDeltaTime;
		bMoved = true;
	}
	if (bMoved)
	{
		ApplyMotion();
	}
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
		const float Width = bLocked ? 4.f : ((bHover || bHint) ? 4.f : 2.f);
		Frame->SetBrush(Box(Tint(Ink(), Shadow(), 0.2f), SoftSlotRadius, Width, &Outline));
	}
}

UWidget* ULanSlotWidget::BuildContent()
{
	static const TCHAR* LabelKeys[] = { TEXT("ui.edit.slot.open"), TEXT("ui.edit.slot.middle"), TEXT("ui.edit.slot.close") };

	UWidget* Inner = bFilled
		? [&]() -> UWidget*
		{
			UBorder* Unused = nullptr;
			return SoftSurface(Sized(CardFace(Row, false), 142.f), SoftFace(), 14.f, 2.f, FMargin(10.f), Cream(), 0.22f, 3.f, Unused);
		}()
		: static_cast<UWidget*>(Txt(T(TEXT("ui.edit.drop")), 18, WithAlpha(Cream(), 0.65f), false, ETextJustify::Center, true));
	SnapBody = bFilled ? Inner : nullptr;
	UOverlay* Center = W<UOverlay>();
	AddO(Center, Inner, HAlign_Center, VAlign_Center);

	UBorder* F = nullptr;
	UWidget* FrameRoot = SoftSurface(Sized(Center, 190.f, 190.f), Ink(), SoftSlotRadius, 2.f, FMargin(12.f),
		WithAlpha(Cream(), 0.18f), 0.25f, 4.f, F);
	Frame = F;
	ApplyFrame();

	// Flash layer above the frame (palette cream, opacity driven by the snap animation, never hit-testable).
	UBorder* FlashLayer = W<UBorder>();
	FlashLayer->SetBrush(Box(Cream(), SoftSlotRadius, 0.f));
	FlashLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	Flash = FlashLayer;
	UOverlay* FrameStack = W<UOverlay>();
	AddO(FrameStack, FrameRoot);
	AddO(FrameStack, FlashLayer);
	ApplyMotion();

	UVerticalBox* V = W<UVerticalBox>();
	AddV(V, Txt(T(LabelKeys[FMath::Clamp(Index, 0, 2)]), 24, Cream(), true, ETextJustify::Center), FMargin(0.f, 0.f, 0.f, 6.f), false, HAlign_Center);
	AddV(V, FrameStack);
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
/** Min touch-target height in virtual px. The fit-down ScaleBox / DPI scale shrinks it: 56 stays >= 44 down to ~0.8 scale. */
constexpr float TouchMinPx = 56.f;

USizeBox* ULanEditScreen::TouchSized(UWidget* Content)
{
	USizeBox* S = Sized(Content, 0.f);
	S->SetMinDesiredHeight(TouchMinPx);
	return S;
}

UWidget* ULanEditScreen::ToneIcon(ETone Tone)
{
	UCanvasPanel* C = W<UCanvasPanel>();
	// R < 0 => circle/pill. Ink silhouettes + cream faces read on every chip fill.
	auto S = [this, C](float X, float Y, float Wd, float Ht, const FLinearColor& Fill, float R = -1.f, float Angle = 0.f, float Outline = 0.f)
	{
		UBorder* B = W<UBorder>();
		B->SetBrush(Box(Fill, R < 0.f ? FMath::Min(Wd, Ht) * 0.5f : R, Outline));
		if (Angle != 0.f)
		{
			B->SetRenderTransformAngle(Angle);
		}
		if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(C->AddChild(B)))
		{
			Slot->SetAutoSize(false);
			Slot->SetPosition(FVector2D(X, Y));
			Slot->SetSize(FVector2D(Wd, Ht));
		}
	};

	switch (Tone)
	{
	case ETone::Fear: // ghost: round head, flat body, scared "o" mouth
		S(3.f, 1.f, 16.f, 16.f, Cream(), -1.f, 0.f, 1.5f);
		S(3.f, 9.f, 16.f, 11.f, Cream(), 2.f, 0.f, 1.5f);
		S(5.f, 8.f, 12.f, 5.f, Cream()); // hides the head/body seam
		S(6.f, 7.f, 3.f, 4.f, Ink());
		S(13.f, 7.f, 3.f, 4.f, Ink());
		S(9.f, 13.f, 4.f, 5.f, Ink());
		break;
	case ETone::Cute: // heart silhouette
		S(2.f, 3.f, 10.f, 10.f, Ink());
		S(10.f, 3.f, 10.f, 10.f, Ink());
		S(5.f, 6.f, 12.f, 12.f, Ink(), 1.f, 45.f);
		break;
	case ETone::Outrage: // angry face: slanted brows, eyes, frown
		S(1.f, 1.f, 20.f, 20.f, Cream(), -1.f, 0.f, 1.5f);
		S(4.f, 6.f, 6.f, 2.5f, Ink(), 1.f, 25.f);
		S(12.f, 6.f, 6.f, 2.5f, Ink(), 1.f, -25.f);
		S(6.f, 9.f, 3.f, 3.f, Ink());
		S(13.f, 9.f, 3.f, 3.f, Ink());
		S(7.f, 15.f, 8.f, 2.5f, Ink(), -1.f);
		break;
	default: // humor: grinning face
		S(1.f, 1.f, 20.f, 20.f, Cream(), -1.f, 0.f, 1.5f);
		S(5.f, 6.f, 3.f, 4.f, Ink());
		S(14.f, 6.f, 3.f, 4.f, Ink());
		S(5.f, 12.f, 12.f, 6.f, Ink(), 4.f);
		S(8.f, 12.f, 6.f, 2.f, Cream(), 0.f); // teeth
		break;
	}
	return Sized(C, 22.f, 22.f);
}

UWidget* ULanEditScreen::BuildContent()
{
	for (int8& S : ToneWasSelected)
	{
		S = -1; // unknown: the first style pass must not bounce
	}
	HandIdsSignature.Reset(); // new hand widgets: pop them in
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
	AddH(Top, TouchSized(Button(T(TEXT("ui.common.menu")), [this]() { Navigate(ELanUiScreen::Settings); }, Cream(), 18)));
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
			// Chip: [pictogram][label], sizes to its content (tight padding) with a minimum width; never clips the text.
			UHorizontalBox* Content = W<UHorizontalBox>();
			AddH(Content, ToneIcon(Tone), FMargin(0.f, 0.f, 5.f, 0.f), false, VAlign_Center);
			AddH(Content, InkTxt(ToneShortName(Tone), 15, true, ETextJustify::Center), FMargin(0.f), false, VAlign_Center);
			UButton* B = ClickPanel(Content, ToneColor(Tone), [this, s, Tone]()
			{
				if (View)
				{
					View->SetTone(s, Tone);
				}
			}, FName("ui.tone"), FMargin(8.f, 8.f));
			ToneButtons[s * 4 + t] = B;
			USizeBox* Chip = TouchSized(B);
			Chip->SetMinDesiredWidth(62.f);
			AddH(Tones, Chip, FMargin(3.f, 0.f));
		}
		UVerticalBox* Col = W<UVerticalBox>();
		AddV(Col, SW, FMargin(0.f), false, HAlign_Center);
		AddV(Col, Tones, FMargin(0.f, 10.f, 0.f, 0.f), false, HAlign_Center);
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
	AddV(PrevBox, Txt(T(TEXT("ui.edit.preview")), 14, Cream()), FMargin(0.f, 0.f, 0.f, 4.f));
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
	SpiceHeader = Txt(T(TEXT("ui.edit.spice")), 20, Key(), true);
	SpiceHeader->SetVisibility(ESlateVisibility::Collapsed);
	AddV(SpiceCol, SpiceHeader, FMargin(0.f, 0.f, 0.f, 6.f));
	AddV(SpiceCol, SpiceBox);
	UHorizontalBox* Cards = W<UHorizontalBox>();
	AddH(Cards, HandCol, FMargin(0.f, 0.f, 24.f, 0.f), true, VAlign_Top);
	HandSignature.Reset(); // force a hand rebuild on next Refresh
	TutorialRoot = nullptr;
	if (Tutorial && Tutorial->bPending)
	{
		// In-flow, full-width strip between the preview bar and the cards (never an overlay, never in the spice column):
		// it takes its own height (text wraps, buttons side by side), so it cannot cover a card or the "Spice" label,
		// and the fit-down ScaleBox below shrinks the whole screen if the viewport is too short for it.
		AddV(V, BuildTutorial(), FMargin(0.f, 0.f, 0.f, 14.f));
	}
	AddH(Cards, Sized(SpiceCol, 400.f), FMargin(0.f), false, VAlign_Top);
	AddV(V, Cards);
	return ScreenFrame(Sized(V, 1500.f), 0.70f, false, true);
}

UWidget* ULanEditScreen::BuildTutorial()
{
	TutorialText = Txt(FText::GetEmpty(), 22, Cream(), false, ETextJustify::Left, true);
	TutorialPips = W<UBorder>();
	TutorialPips->SetBrush(FSlateNoResource());
	TutorialNextLabel = InkTxt(FText::GetEmpty(), 22, true, ETextJustify::Center);
	UButton* Next = ClickPanel(TutorialNextLabel, Key(), [this]() { AdvanceTutorial(); }, FName("ui.click"), FMargin(20.f, 8.f));
	UButton* Skip = Button(T(TEXT("ui.tutorial.skip")), [this]() { EndTutorial(); }, Cream(), 18);
	TutorialSkip = Skip;

	UVerticalBox* Left = W<UVerticalBox>(); // pips + text; the text wraps in the free width (<= 3 lines) and the box grows with it
	AddV(Left, TutorialPips, FMargin(0.f, 0.f, 0.f, 6.f));
	AddV(Left, TutorialText);
	// Buttons beside the text, >= TouchMinPx tall: "Skip tutorial" (and its Spanish text) auto-sizes, nothing runs past the panel.
	UHorizontalBox* Row = W<UHorizontalBox>();
	AddH(Row, Left, FMargin(0.f, 0.f, 20.f, 0.f), true, VAlign_Center);
	AddH(Row, TouchSized(Next), FMargin(0.f, 0.f, 12.f, 0.f), false, VAlign_Center);
	AddH(Row, TouchSized(Skip), FMargin(0.f), false, VAlign_Center);

	const FLinearColor& Outline = Cream();
	UBorder* P = Panel(Row, Tint(Ink(), Shadow(), 0.2f), 16.f, 4.f, FMargin(18.f, 12.f));
	P->SetBrush(Box(Tint(Ink(), Shadow(), 0.2f), 16.f, 4.f, &Outline));
	P->SetVisibility(ESlateVisibility::SelfHitTestInvisible); // panel body lets clicks through; the two buttons stay clickable
	UWidget* Box_ = P;
	TutorialRoot = W<UBorder>();
	TutorialRoot->SetBrush(FSlateNoResource());
	TutorialRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	TutorialRoot->SetContent(Box_);
	ApplyTutorialStep();
	return TutorialRoot;
}

void ULanEditScreen::ApplyTutorialStep()
{
	if (!Tutorial || !TutorialText)
	{
		return;
	}
	const int32 Step = FMath::Clamp(Tutorial->Step, 0, FLanTutorialState::NumSteps - 1);
	const bool bLast = Step == FLanTutorialState::NumSteps - 1;
	TutorialText->SetText(T(FString::Printf(TEXT("tutorial.%d"), Step + 1)));
	TutorialPips->SetContent(Pips(Step + 1, FLanTutorialState::NumSteps, Key()));
	TutorialNextLabel->SetText(T(bLast ? TEXT("ui.tutorial.done") : TEXT("ui.tutorial.next")));
	if (TutorialSkip)
	{
		TutorialSkip->SetVisibility(bLast ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
}

void ULanEditScreen::AdvanceTutorial()
{
	if (!Tutorial)
	{
		return;
	}
	if (Tutorial->Step + 1 >= FLanTutorialState::NumSteps)
	{
		EndTutorial();
		return;
	}
	++Tutorial->Step;
	ApplyTutorialStep();
}

void ULanEditScreen::EndTutorial()
{
	if (Tutorial)
	{
		Tutorial->bPending = false;
	}
	if (TutorialRoot)
	{
		TutorialRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void ULanEditScreen::StyleToneButton(int32 SlotIdx, int32 ToneIdx, bool bSelected)
{
	if (UButton* B = ToneButtons[SlotIdx * 4 + ToneIdx])
	{
		const FLinearColor C = ToneColor(static_cast<ETone>(ToneIdx));
		B->SetStyle(ButtonStyle(bSelected ? C : Tint(C, Cream(), 0.6f), 12.f, bSelected ? 5.f : 2.f));
		int8& Was = ToneWasSelected[SlotIdx * 4 + ToneIdx];
		if (bSelected && Was == 0)
		{
			BounceButton(B); // chip pops when it becomes the selected tone
		}
		Was = bSelected ? 1 : 0;
	}
}

void ULanEditScreen::RebuildHand(const TArray<FName>& Hand, const TArray<FName>& Spice, bool bPop)
{
	TSet<FName> Used;
	for (int32 s = 0; s < 3; ++s)
	{
		Used.Add(View->GetSlot(s).EventId);
	}
	int32 PopIndex = 0;
	auto AddCards = [this, &Used, bPop, &PopIndex](UWrapBox* Box, const TArray<FName>& Ids)
	{
		Box->ClearChildren();
		for (const FName& Id : Ids)
		{
			ULanCardWidget* C = CreateWidget<ULanCardWidget>(this, ULanCardWidget::StaticClass());
			C->Setup(Id, View->GetEventRow(Id), true, Used.Contains(Id));
			C->OnPressed = [this](ULanCardWidget* Card) { OnCardPressed(Card); };
			C->OnFeedback.AddWeakLambda(this, [this](FName Sound) { Feedback(Sound); });
			if (bPop)
			{
				C->PlayPop(0.04f * PopIndex++); // stagger 40 ms
			}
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
		const FName BarKey(*FString::Printf(TEXT("edit.bar.%d"), s));
		const FName NumKey(*FString::Printf(TEXT("edit.seg.%d"), s));
		AnimateBar(SegBars[s], BarKey, Pv.SegmentRating[s] / 100.f);
		CountText(SegText[s], NumKey, Pv.SegmentRating[s]);
	}
	CountText(TotalText, FName("edit.total"), Pv.Rating);
	SetEnabledLook(GoLiveButton, View->CanGoLive());

	// hand: rebuild only when the card set or the "used" marks change
	const TArray<FName> Hand = View->GetHand();
	const TArray<FName> Spice = View->GetSpice();
	if (SpiceHeader)
	{
		SpiceHeader->SetVisibility(Spice.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	FString Sig = Used + TEXT("|");
	for (const FName& N : Hand) { Sig += N.ToString() + TEXT(","); }
	Sig += TEXT("|");
	for (const FName& N : Spice) { Sig += N.ToString() + TEXT(","); }
	if (Sig != HandSignature)
	{
		HandSignature = Sig;
		FString Ids;
		for (const FName& N : Hand) { Ids += N.ToString() + TEXT(","); }
		Ids += TEXT("|");
		for (const FName& N : Spice) { Ids += N.ToString() + TEXT(","); }
		const bool bNewHand = Ids != HandIdsSignature; // placing a card only flips "used" marks: no re-pop
		HandIdsSignature = Ids;
		RebuildHand(Hand, Spice, bNewHand);
	}
	UpdateSelection();
}
