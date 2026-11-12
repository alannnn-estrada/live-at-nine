// Palette, brushes, fonts and text helpers for the code-built UI (docs/ART.md sections 1-2).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Core/LanTypes.h"
#if __has_include("Core/LanEventRow.h")
#include "Core/LanEventRow.h"
#endif
#include "LanUiStyle.generated.h"

/** Which run stat a contract tracks (UI-side mirror of FLanStats members). */
UENUM(BlueprintType)
enum class ELanUiStat : uint8
{
	Fear,
	Trust,
	Catness,
	Buzz
};

/** Contract card + progress target. Data-driven: edit in Project Settings > Live At Nine UI. */
USTRUCT()
struct FLanUiContract
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, Category = "Contract")
	FName Id;

	UPROPERTY(EditAnywhere, Config, Category = "Contract")
	ELanUiStat Stat = ELanUiStat::Buzz;

	UPROPERTY(EditAnywhere, Config, Category = "Contract")
	float Target = 70.f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Live At Nine UI"))
class ULanUiSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	ULanUiSettings();

	/** Bungee (titles). UFont or UFontFace asset. Missing asset => engine Roboto. */
	UPROPERTY(EditAnywhere, Config, Category = "Fonts", meta = (AllowedClasses = "/Script/Engine.Font,/Script/Engine.FontFace"))
	TSoftObjectPtr<UObject> DisplayFont;

	/** Nunito (body). */
	UPROPERTY(EditAnywhere, Config, Category = "Fonts", meta = (AllowedClasses = "/Script/Engine.Font,/Script/Engine.FontFace"))
	TSoftObjectPtr<UObject> BodyFont;

	/** The 3 selectable contracts (the hidden 4th, Honest Hour, is deliberately not listed). */
	UPROPERTY(EditAnywhere, Config, Category = "Contracts")
	TArray<FLanUiContract> Contracts;

	/** Max clips shown in the Recon HUD counter. */
	UPROPERTY(EditAnywhere, Config, Category = "Recon")
	int32 MaxClips = 3;

	/**
	 * Soft failsafe: if Broadcast stays up this long without finishing, the overlay calls
	 * ILanRunView::SkipBroadcast (accessibility / hang recovery). Skip button uses the same API.
	 */
	UPROPERTY(EditAnywhere, Config, Category = "Broadcast", meta = (ClampMin = "10.0"))
	float BroadcastFailsafeSec = 90.f;

	static const ULanUiSettings* Get() { return GetDefault<ULanUiSettings>(); }
};

namespace LanUi
{
	// ---- text ---------------------------------------------------------------
	/** LanText::T(FName(Key)). Every UI string goes through here. */
	FText T(const TCHAR* Key);
	FText T(const FString& Key);
	/** False when the key is unknown (LanText returns "[key]"). */
	bool HasText(const FString& Key);
	FText Num(float Value, int32 MaxFractionDigits = 0, bool bAlwaysSign = false);
	FText ToneName(ETone Tone);
	/** Compact chip label: `ui.tone.<x>.short` if present, else the full name. */
	FText ToneShortName(ETone Tone);
	FText StatName(ELanUiStat Stat);
	FText SegmentName(int32 Segment);
	float StatValue(const FLanStats& Stats, ELanUiStat Stat);

	// ---- palette (ART.md section 1) -----------------------------------------
	const FLinearColor& Ink();     // #1B1F3B outline, navy panels, text
	const FLinearColor& Key();     // #FFE3B0
	const FLinearColor& Shadow();  // #7C8CFF
	const FLinearColor& Accent();  // #FF5A3C rating / live ONLY
	const FLinearColor& Pink();    // #FF8FB8
	const FLinearColor& Cream();   // #FFF6E5 cards
	const FLinearColor& Ground();  // #A8D5BA
	const FLinearColor& Glow();    // #FFF27A
	/** Linear blend A -> B. */
	FLinearColor Tint(const FLinearColor& A, const FLinearColor& B, float Alpha);
	FLinearColor WithAlpha(const FLinearColor& C, float Alpha);
	FLinearColor ToneColor(ETone Tone);
	FLinearColor SegmentColor(int32 Segment);

	// ---- brushes / fonts / styles --------------------------------------------
	/** Rounded box with thick outline (FSlateRoundedBoxBrush). */
	FSlateBrush Box(const FLinearColor& Fill, float Radius = 14.f, float OutlineWidth = 3.f, const FLinearColor* Outline = nullptr /* null = Ink */);
	/** Bungee (bDisplay) or Nunito, loaded by soft path from ULanUiSettings; falls back to Roboto. */
	FSlateFontInfo Font(bool bDisplay, int32 Size);
	/** Normal / hovered / pressed / disabled brushes derived from one fill colour. */
	FButtonStyle ButtonStyle(const FLinearColor& Fill, float Radius = 12.f, float OutlineWidth = 3.f);
}
