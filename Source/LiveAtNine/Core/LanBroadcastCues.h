// T54: pure, deterministic cue scripts for the newscast (CONTRACTS "Studio broadcast v1"). No UObject state, unit-tested.
// ALanGameMode only executes the scripts (timers -> ILanBroadcastStage / ULanUiManager::SpeakLine); it decides nothing.
#pragma once

#include "CoreMinimal.h"
#include "Core/LanBroadcastStage.h"

enum class ELanCueKind : uint8
{
	CutStudio,   // bFlag = expert on camera
	CutStreet,   // Index = passer-by 0..2, -1 = reporter only (the executor supplies the focus point)
	CutCity,
	SetSpeaker,  // Speaker, bFlag = talking
	Speak        // Key, Speaker, Seconds
};

struct FLanCue
{
	float At = 0.f;
	ELanCueKind Kind = ELanCueKind::CutCity;
	bool bFlag = false;
	int32 Index = -1;
	ELanStageSpeaker Speaker = ELanStageSpeaker::None;
	FName Key;
	float Seconds = 0.f;
};

struct FLanCueScript
{
	TArray<FLanCue> Cues;   // sorted by At (stable)
	float Duration = 0.f;   // time after which the step is over
};

/** Length in seconds of the voice clip for a text key (0 = no clip). Empty function = no clip lengths known (fixed pacing). */
using FLanVoiceLen = TFunction<float(FName)>;

namespace LanBroadcastCues
{
	/** Gaps (s) added after a clip so it is never cut: air after a spoken line, gap between question and answer, expert hold. */
	constexpr float LineAir = 0.4f;
	constexpr float AnswerGap = 0.3f;
	constexpr float ExpertAir = 0.5f;

	/** Special beats: event ids that get their own cuts. */
	LIVEATNINE_API bool IsExpertBeat(FName EventId);
	LIVEATNINE_API bool IsCrowdBeat(FName EventId);

	/** 1-based pick in 1..Range, deterministic from (Seed, Day, Salt); successive Slot values 0..Range-1 never repeat. */
	LIVEATNINE_API int32 PickNoRepeat(int32 Seed, int32 Day, int32 Salt, int32 Range, int32 Slot);

	/** Step 1: anchor opens the show. Day clamped to 1..7 for the key `studio.open.<day>`. */
	LIVEATNINE_API FLanCueScript Open(int32 Day, float Seconds, const FLanVoiceLen& VoiceLen = FLanVoiceLen());

	/**
	 * Step 2: reporter on the street. The intro line itself is spoken by ULanUiManager::PresentIntro (not repeated here).
	 * With VoiceLen and Day (>0) the step lasts at least the length of `reporter.<Day>.intro` + LineAir.
	 */
	LIVEATNINE_API FLanCueScript StreetIntro(float Seconds, int32 Day = 0, const FLanVoiceLen& VoiceLen = FLanVoiceLen());

	/**
	 * Step 3: extra cuts for a beat. `Ordinal` = how many beats of the same kind already played this broadcast (keeps picks distinct).
	 * Expert beat: studio close-up + `expert.<k>.line` (k in 1..6). Crowd beat: three interviews `reporter.ask.<n>` + `street.<m>`.
	 * Any other event: empty script (Duration 0).
	 * With VoiceLen no line is cut: expert = max(Hold, len + ExpertAir); each interview = max(Half, qlen + AnswerGap) + max(Half, alen + LineAir)
	 * (Half = InterviewSeconds / 2), Duration = their sum over the 3 passers-by.
	 */
	LIVEATNINE_API FLanCueScript Beat(FName EventId, int32 Seed, int32 Day, int32 Ordinal, float ExpertHoldSeconds, float InterviewSeconds,
		const FLanVoiceLen& VoiceLen = FLanVoiceLen());

	/** Index of the highest value; ties go to the LAST one. INDEX_NONE for an empty array. */
	LIVEATNINE_API int32 HighestIntensityIndex(const TArray<int32>& Intensities);

	/** Step 4: anchor sign-off. `studio.outro.<n>` then `event.<HighestEventId>.outro` (second line skipped when the id is none). */
	LIVEATNINE_API FLanCueScript Outro(int32 Seed, int32 Day, FName HighestEventId, float Seconds, const FLanVoiceLen& VoiceLen = FLanVoiceLen());
}
