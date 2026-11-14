// All tunables as plain data. Row structs are the DataTable schemas (one per CSV in Content/_Game/Data);
// FLanTables is the plain C++ aggregate the rating maths reads. No UObject state.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/LanTypes.h"
#include "Core/LanEventRow.h"
#include "LanTables.generated.h"

/** Tones.csv. Row name = lowercase tone id (fear, cute, outrage, humor). Text columns hold text keys. */
USTRUCT(BlueprintType)
struct FLanToneRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) ETone Tone = ETone::Fear;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayName; // text key
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UnlockDay = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString ColorHex;
	/** Fear stat gain per unit of intensity when a beat uses this tone (GAME_DESIGN 10: Fear 1.5, Outrage 1.0, else 0.2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FearGain = 0.2f;
};

/** Segments.csv. Row name = segment id (families, skeptics, thrill). Index fixes the order of SegmentRating[]. */
USTRUCT(BlueprintType)
struct FLanSegmentRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Index = 0; // LanSegment::*
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayName; // text key
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AffFear = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AffCute = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AffOutrage = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AffHumor = 1.f;
	/** Skeptics: beat score is multiplied by TruthBase + TruthSlope * Truth. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTruthFactor = false;

	float Affinity(ETone Tone) const
	{
		switch (Tone)
		{
		case ETone::Fear: return AffFear;
		case ETone::Cute: return AffCute;
		case ETone::Outrage: return AffOutrage;
		default: return AffHumor;
		}
	}
};

/** Days.csv. Row name = day1..day7. */
USTRUCT(BlueprintType)
struct FLanDayRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Day = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Story;        // text key
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Quota = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Brief;        // text key
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Complication; // text key, empty = none
	/** none | zoompop_required | rival_steals_clip | locked_tone | finale (interpreted by the run state, T2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ComplicationKind;
	/** Event ids that enter the deck this day (GAME_DESIGN 9 "New"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> NewCards;
};

/** Tuning.csv: key/value scalar tunables. Row name = key (see FLanTables::BuildTuningSlots). */
USTRUCT(BlueprintType)
struct FLanTuningRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Value = 0.f;
};

/** City-state modifier on segment weights (GAME_DESIGN 6.3): applied while the stat is on the trigger side of Threshold. */
struct FLanCityModifier
{
	float Threshold = 0.f;
	float WeightDelta[LanConst::NumSegments] = {};
};

/** Contracts.csv (D1): DataTable row schema. Row name = contract id. */
USTRUCT(BlueprintType)
struct FLanContractRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Fear | Trust | Catness | Buzz */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Stat;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Threshold = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHidden = false;
};

/** Runtime contract def built from Contracts.csv / FLanContractRow. */
struct FLanContractDef
{
	FName Id;
	int32 Stat = 0;          // 0 Fear, 1 Trust, 2 Catness, 3 Buzz
	float Threshold = 0.f;
	bool bHidden = false;    // Honest Hour: not offered on the contract screen

	float Value(const FLanStats& S) const
	{
		switch (Stat)
		{
		case 0: return S.Fear;
		case 1: return S.Trust;
		case 2: return S.Catness;
		default: return S.Buzz;
		}
	}
	bool IsMet(const FLanStats& S) const { return Value(S) >= Threshold; }
};

struct FLanTables
{
	TMap<FName, FLanEventRow> Events;   // by Id
	TArray<FLanContractDef> Contracts;  // Contracts.csv (not required by Validate)
	TArray<FLanToneRow> Tones;          // index = (int32)ETone
	TArray<FLanSegmentRow> Segments;    // index = LanSegment::*
	TArray<FLanDayRow> Days;            // index = Day - 1

	// Rating maths (GAME_DESIGN 10). All zero until loaded: Validate() reports missing keys.
	float Normalizer = 0.f;
	float CatDecayBase = 0.f;
	float CatDecayMin = 0.f;
	float ComboUp = 0.f;
	float ComboEqual = 0.f;
	float ComboDown = 0.f;
	float RepeatSame = 0.f;
	float RepeatSharedTag = 0.f;
	float TruthBase = 0.f;
	float TruthSlope = 0.f;
	float NoiseMax = 0.f;               // fraction, 0.08 = +-8 %

	// Stat deltas
	float FearStatMult = 0.f;           // multiplier on the summed fear gain
	float TrustNeutralTruth = 0.f;      // avg truth that gives 0 trust change (1.5)
	float TrustPerTruth = 0.f;          // trust per point of avg truth above neutral (4)
	float CatBeatBase = 0.f;            // catness per cat beat per intensity (3)
	float CatCuteBonus = 0.f;           // extra catness per cat beat with Cute tone (8)
	float BuzzPerZoomPop = 0.f;         // buzz of a zoompop beat at BuzzRefRating (12)
	float BuzzRefRating = 0.f;          // (50)

	// Run
	FLanStats StartStats;
	float DriftRate = 0.f;              // fraction of the gap to StartStats closed per day (0.05)
	FLanCityModifier FearHigh;          // Fear >= Threshold
	FLanCityModifier TrustLow;          // Trust <= Threshold

	// Run state (T2)
	float HandSize = 0.f;               // cards in the hand (5)
	float MaxClips = 0.f;               // clips per Recon (3)
	float StartStrikes = 0.f;           // pink slips (3)
	float ZoomPopBossBonus = 0.f;       // day complication zoompop_required: Rating x this if a beat is ZoomPop (1.2)
	float ZoomPopBossPenalty = 0.f;     // ... Rating x this if ignored (0.7)
	float FinaleDeltaMult = 0.f;        // complication finale: Rating/segment/beat x this before quota (2); not deltas
	float FinaleMinTags = 0.f;          // complication finale: distinct tags needed across the 3 beats (3)
	float HeroTrustMin = 0.f;           // contract success + Trust >= this => hero, else mogul (50)
	float IntroSeconds = 8.f;           // reporter intro before broadcast beat 0 (optional key: 8 if absent)
	float StudioOpenSeconds = 6.f;      // T54: studio open before the street intro (optional key: 6 if absent)
	float StreetInterviewSeconds = 3.5f; // T54: one street interview (question + answer) in the crowd beat (optional key: 3.5)
	float ExpertHoldSeconds = 7.f;      // T54: expert close-up hold in the expert beat (optional key: 7)
	float StudioOutroSeconds = 9.f;     // T54: studio outro + joke after the last beat (optional key: 9 if absent)

	const FLanEventRow* FindEvent(FName Id) const { return Events.Find(Id); }
	const FLanContractDef* FindContract(FName Id) const { return Contracts.FindByPredicate([Id](const FLanContractDef& C) { return C.Id == Id; }); }

	/** Key -> member pointer for every Tuning.csv row. Shared by both loaders. */
	TArray<TPair<FName, float*>> BuildTuningSlots();

	/** Append one Contracts.csv / FLanContractRow. Shared by CSV and DataTable loaders. False on bad Stat. */
	bool AddContract(FName Id, const FString& StatName, float Threshold, bool bHidden, TArray<FString>* OutErrors = nullptr);

	/** Hard-wired GAME_DESIGN 6/10 numbers. FOR TESTS ONLY, never used at runtime. */
	static FLanTables MakeDefault();

	/** Builds tables from CSV text (same columns as the CSV files under Content/_Game/Data). Returns Validate(). */
	bool LoadFromCsvStrings(const FString& EventsCsv, const FString& TonesCsv, const FString& SegmentsCsv,
		const FString& DaysCsv, const FString& TuningCsv, TArray<FString>* OutErrors = nullptr,
		const FString& ContractsCsv = FString());

	/** Reads Events/Tones/Segments/Days/Tuning/Contracts.csv from a folder (e.g. Content/_Game/Data) and parses them. */
	bool LoadFromDataDir(const FString& Dir, TArray<FString>* OutErrors = nullptr);

	/** Builds tables from imported DataTables (row structs above). ContractsDT optional but required for contract parity. */
	bool LoadFromDataTables(const UDataTable* EventsDT, const UDataTable* TonesDT, const UDataTable* SegmentsDT,
		const UDataTable* DaysDT, const UDataTable* TuningDT, TArray<FString>* OutErrors = nullptr,
		const UDataTable* ContractsDT = nullptr);

	/** Checks completeness (4 tones, 3 segments, Normalizer > 0, at least one event...). */
	bool Validate(TArray<FString>* OutErrors = nullptr) const;
};
