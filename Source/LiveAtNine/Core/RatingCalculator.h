// GAME_DESIGN section 10, exactly. Pure maths: no UObject state, every tunable read from FLanTables.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/LanTypes.h"
#include "Core/LanTables.h"
#include "RatingCalculator.generated.h"

UCLASS()
class URatingCalculator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Full broadcast result. Noise: one multiplier 1 +- RandomRange(0, NoiseMax) from FRandomStream(Input.Seed), applied
	 * once to Rating, SegmentRating and BeatRating (then clamped 0..100). Same Seed + same input = same result.
	 *
	 * Notes:
	 *  - An empty/unknown slot (EventId None or not in tables) scores 0; the next beat treats it as "no previous beat"
	 *    (combo 1.0, no shared-tag penalty).
	 *  - Cat decay uses Input.CatBeatsSoFar only (cat beats aired in earlier broadcasts of the run).
	 *  - BeatRating[i] = sum_s weight_s * 100 * B(i,s) / Normalizer (before clamping, so it sums to ~Rating).
	 *  - Delta is clamped so Stats + Delta stays in 0..100. Daily drift is NOT applied here (run state, DriftRate).
	 *  - bPassedQuota is NOT set here: the run state sets it from the day's quota. It stays false.
	 */
	static FBroadcastResult Evaluate(const FBroadcastInput& Input, const FLanTables& Tables);

	/** Same maths with noise = 0 (editor preview bar). */
	static FBroadcastResult Preview(const FBroadcastInput& Input, const FLanTables& Tables);

private:
	static FBroadcastResult Compute(const FBroadcastInput& Input, const FLanTables& Tables, bool bNoise);
};
