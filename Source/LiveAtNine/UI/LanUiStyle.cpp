#include "UI/LanUiStyle.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Core/LanText.h"
#include "HAL/PlatformTime.h"
#include "Misc/PackageName.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"

ULanUiSettings::ULanUiSettings()
{
	CategoryName = TEXT("Game");
	DisplayFont = TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Game/_Game/UI/Fonts/Bungee-Regular")));
	BodyFont = TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Game/_Game/UI/Fonts/Nunito-Regular")));

	auto Add = [this](const TCHAR* Id, ELanUiStat Stat, float Target)
	{
		FLanUiContract& C = Contracts.AddDefaulted_GetRef();
		C.Id = FName(Id);
		C.Stat = Stat;
		C.Target = Target;
	};
	Add(TEXT("zoompop"), ELanUiStat::Buzz, 70.f);        // ZoomPop Mania
	Add(TEXT("cats"), ELanUiStat::Catness, 80.f);        // Cat Invasion
	Add(TEXT("panic"), ELanUiStat::Fear, 80.f);          // Total Panic
}

namespace LanUi
{
	FText T(const TCHAR* Key) { return LanText::T(FName(Key)); }
	FText T(const FString& Key) { return LanText::T(FName(*Key)); }

	bool HasText(const FString& Key)
	{
		return !LanText::T(FName(*Key)).ToString().StartsWith(TEXT("["));
	}

	FText Num(float Value, int32 MaxFractionDigits, bool bAlwaysSign)
	{
		FNumberFormattingOptions Opt;
		Opt.SetMaximumFractionalDigits(MaxFractionDigits);
		Opt.SetAlwaysSign(bAlwaysSign);
		return FText::AsNumber(Value, &Opt);
	}

	FText ToneName(ETone Tone)
	{
		switch (Tone)
		{
		case ETone::Fear: return T(TEXT("ui.tone.fear"));
		case ETone::Cute: return T(TEXT("ui.tone.cute"));
		case ETone::Outrage: return T(TEXT("ui.tone.outrage"));
		default: return T(TEXT("ui.tone.humor"));
		}
	}

	FText ToneShortName(ETone Tone)
	{
		static const TCHAR* Short[] = { TEXT("ui.tone.fear.short"), TEXT("ui.tone.cute.short"), TEXT("ui.tone.outrage.short"), TEXT("ui.tone.humor.short") };
		const int32 Idx = FMath::Clamp(static_cast<int32>(Tone), 0, 3);
		return HasText(Short[Idx]) ? T(Short[Idx]) : ToneName(Tone); // falls back until content adds the keys
	}

	FText StatName(ELanUiStat Stat)
	{
		switch (Stat)
		{
		case ELanUiStat::Fear: return T(TEXT("ui.stat.fear"));
		case ELanUiStat::Trust: return T(TEXT("ui.stat.trust"));
		case ELanUiStat::Catness: return T(TEXT("ui.stat.catness"));
		default: return T(TEXT("ui.stat.buzz"));
		}
	}

	FText SegmentName(int32 Segment)
	{
		switch (Segment)
		{
		case 0: return T(TEXT("ui.seg.families"));
		case 1: return T(TEXT("ui.seg.skeptics"));
		default: return T(TEXT("ui.seg.thrill"));
		}
	}

	float StatValue(const FLanStats& S, ELanUiStat Stat)
	{
		switch (Stat)
		{
		case ELanUiStat::Fear: return S.Fear;
		case ELanUiStat::Trust: return S.Trust;
		case ELanUiStat::Catness: return S.Catness;
		default: return S.Buzz;
		}
	}

	static FLinearColor Hex(const TCHAR* H) { return FLinearColor::FromSRGBColor(FColor::FromHex(H)); }
	const FLinearColor& Ink() { static const FLinearColor C = Hex(TEXT("1B1F3B")); return C; }
	const FLinearColor& Key() { static const FLinearColor C = Hex(TEXT("FFE3B0")); return C; }
	const FLinearColor& Shadow() { static const FLinearColor C = Hex(TEXT("7C8CFF")); return C; }
	const FLinearColor& Accent() { static const FLinearColor C = Hex(TEXT("FF5A3C")); return C; }
	const FLinearColor& Pink() { static const FLinearColor C = Hex(TEXT("FF8FB8")); return C; }
	const FLinearColor& Cream() { static const FLinearColor C = Hex(TEXT("FFF6E5")); return C; }
	const FLinearColor& Ground() { static const FLinearColor C = Hex(TEXT("A8D5BA")); return C; }
	const FLinearColor& Glow() { static const FLinearColor C = Hex(TEXT("FFF27A")); return C; }

	FLinearColor Tint(const FLinearColor& A, const FLinearColor& B, float Alpha) { return A + (B - A) * Alpha; }
	FLinearColor WithAlpha(const FLinearColor& C, float Alpha) { return FLinearColor(C.R, C.G, C.B, Alpha); }

	FLinearColor ToneColor(ETone Tone)
	{
		switch (Tone)
		{
		case ETone::Fear: return Accent();
		case ETone::Cute: return Pink();
		case ETone::Outrage: return Tint(Accent(), Key(), 0.45f); // tint of Accent 1
		default: return Glow();
		}
	}

	FLinearColor SegmentColor(int32 Segment)
	{
		switch (Segment)
		{
		case 0: return Pink();
		case 1: return Shadow();
		case 2: return Tint(Accent(), Key(), 0.45f);
		default: return Ground();
		}
	}

	FSlateBrush Box(const FLinearColor& Fill, float Radius, float OutlineWidth, const FLinearColor* Outline)
	{
		FSlateBrush Brush = FSlateRoundedBoxBrush(Fill, Radius, Outline ? *Outline : Ink(), OutlineWidth);
		// Without this the outline ignores RenderOpacity / tint alpha, so every fade (screens, used cards, dismissed panels) leaves a solid ghost border.
		Brush.OutlineSettings.bUseBrushTransparency = true;
		return Brush;
	}

	namespace
	{
		struct FFontSlot
		{
			TWeakObjectPtr<UObject> Obj;
			TSharedPtr<FStandaloneCompositeFont> Composite; // UFontFace is not an IFontProviderInterface: wrap it (else Slate shows the LastResort tofu font)
			double RetryAt = 0.0;
		};

		UObject* Resolve(const TSoftObjectPtr<UObject>& Soft, FFontSlot& Slot)
		{
			if (UObject* O = Slot.Obj.Get())
			{
				return O;
			}
			const double Now = FPlatformTime::Seconds();
			if (Soft.IsNull() || Now < Slot.RetryAt)
			{
				return nullptr;
			}
			Slot.RetryAt = Now + 5.0; // missing asset: re-check every 5 s only
			const FString Pkg = Soft.ToSoftObjectPath().GetLongPackageName();
			if (!FPackageName::DoesPackageExist(Pkg))
			{
				return nullptr;
			}
			// Accept both "/Game/x/Name" and "/Game/x/Name.Name".
			const FSoftObjectPath Full(Pkg + TEXT(".") + FPackageName::GetShortName(Pkg));
			Slot.Obj = Full.TryLoad();
			return Slot.Obj.Get();
		}
	}

	FSlateFontInfo Font(bool bDisplay, int32 Size)
	{
		static FFontSlot Display, Body;
		FFontSlot& Slot = bDisplay ? Display : Body;
		const ULanUiSettings* S = ULanUiSettings::Get();
		if (UObject* F = Resolve(bDisplay ? S->DisplayFont : S->BodyFont, Slot))
		{
			if (!Cast<UFontFace>(F))
			{
				return FSlateFontInfo(F, static_cast<float>(Size)); // a UFont asset works directly
			}
			if (!Slot.Composite.IsValid() || Slot.Composite->DefaultTypeface.Fonts.Num() == 0)
			{
				Slot.Composite = MakeShared<FStandaloneCompositeFont>();
				FTypefaceEntry& E = Slot.Composite->DefaultTypeface.Fonts.Emplace_GetRef(FName(TEXT("Default")));
				E.Font = FFontData(F);
			}
			return FSlateFontInfo(Slot.Composite, static_cast<float>(Size));
		}
		return FCoreStyle::GetDefaultFontStyle(bDisplay ? "Bold" : "Regular", Size);
	}

	FButtonStyle ButtonStyle(const FLinearColor& Fill, float Radius, float OutlineWidth)
	{
		FButtonStyle S;
		S.SetNormal(Box(Fill, Radius, OutlineWidth));
		S.SetHovered(Box(Tint(Fill, Key(), 0.45f), Radius, OutlineWidth));
		S.SetPressed(Box(Tint(Fill, Ink(), 0.2f), Radius, OutlineWidth));
		S.SetDisabled(Box(WithAlpha(Cream(), 0.4f), Radius, OutlineWidth, nullptr));
		S.SetNormalPadding(FMargin(0.f));
		S.SetPressedPadding(FMargin(0.f, 2.f, 0.f, -2.f));
		return S;
	}
}
