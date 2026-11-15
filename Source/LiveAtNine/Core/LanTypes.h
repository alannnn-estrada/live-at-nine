// Shared gameplay types (CONTRACTS "Shared types", "BroadcastInput / Result"). Owner: gameplay.
#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "LanTypes.generated.h"

UENUM(BlueprintType)
enum class EDayPhase : uint8
{
	Brief,
	Recon,
	Edit,
	Broadcast,
	Debrief,
	Ending
};

UENUM(BlueprintType)
enum class ETone : uint8
{
	Fear,
	Cute,
	Outrage,
	Humor
};

UENUM(BlueprintType)
enum class EEventPattern : uint8
{
	Fall,
	Swirl,
	Rise,
	March,
	Stomp,
	Beam,
	Flicker,
	Pop
};

UENUM(BlueprintType)
enum class ELanLanguage : uint8
{
	English,
	Spanish
};

/** Number of tones / segments / beats (fixed by the design). */
namespace LanConst
{
	constexpr int32 NumTones = 4;
	constexpr int32 NumSegments = 3;
	constexpr int32 NumBeats = 3;
}

/** Segment indices into FBroadcastResult::SegmentRating and FLanTables::Segments. */
namespace LanSegment
{
	constexpr int32 Families = 0;
	constexpr int32 Skeptics = 1;
	constexpr int32 Thrill = 2;
}

/** Data identifiers the rules refer to (identifiers, not tunables). */
namespace LanIds
{
	inline const FName CatTag(TEXT("cat"));
	inline const FName ZoomPopEvent(TEXT("zoompop"));
}

/** The four city stats, each 0..100. Defaults = GAME_DESIGN start values (runtime start values come from Tuning.csv). */
USTRUCT(BlueprintType)
struct FLanStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float Fear = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float Trust = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float Catness = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float Buzz = 0.f;

	void Clamp()
	{
		Fear = FMath::Clamp(Fear, 0.f, 100.f);
		Trust = FMath::Clamp(Trust, 0.f, 100.f);
		Catness = FMath::Clamp(Catness, 0.f, 100.f);
		Buzz = FMath::Clamp(Buzz, 0.f, 100.f);
	}
};

USTRUCT(BlueprintType)
struct FBeatPick
{
	GENERATED_BODY()

	/** NAME_None = empty slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beat") FName EventId = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beat") ETone Tone = ETone::Fear;
};

// FBroadcastInput / FBroadcastResult are plain C++ structs (fixed C arrays, native delegates only; no Blueprint use).
struct FBroadcastInput
{
	FBeatPick Beats[LanConst::NumBeats];
	FLanStats Stats;
	int32 CatBeatsSoFar = 0; // cat beats aired in earlier days of the run (cat decay)
	int32 DayIndex = 1;      // 1-based
	int32 Seed = 0;          // noise seed (reproducible per day)
};

struct FBroadcastResult
{
	float Rating = 0.f;                              // 0..100
	float SegmentRating[LanConst::NumSegments] = {}; // 0..100, index = LanSegment::*
	float BeatRating[LanConst::NumBeats] = {};       // weighted contribution of each beat to Rating (sums to ~Rating)
	FLanStats Delta;                                 // stat change from this broadcast (before daily drift); Delta defaults are 0 below
	bool bPassedQuota = false;                       // NOT set by URatingCalculator: run state sets it from the day's quota
	// Why each segment scored what it did (Debrief lines): the tone it liked most / least among the filled beats.
	bool bToneKnown[LanConst::NumSegments] = {};
	ETone BestTone[LanConst::NumSegments] = {};
	ETone WorstTone[LanConst::NumSegments] = {};
	bool bSpun = false;                              // average Truth below the neutral line: Trust fell, skeptics notice

	FBroadcastResult() { Delta.Fear = Delta.Trust = Delta.Catness = Delta.Buzz = 0.f; }
};

/** One aired day, kept for the front-page ending: the strongest beat (headline) and how the day went. */
struct FLanDayRecord
{
	int32 Day = 0;           // 1-based
	FName EventId = NAME_None; // the beat that earned the most rating
	ETone Tone = ETone::Fear;
	int32 Beat = 0;          // slot index of that beat (headline seed)
	float Rating = 0.f;
	bool bPassed = false;
};
