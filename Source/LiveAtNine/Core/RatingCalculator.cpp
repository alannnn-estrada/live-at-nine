#include "Core/RatingCalculator.h"
#include "Math/RandomStream.h"

FBroadcastResult URatingCalculator::Evaluate(const FBroadcastInput& Input, const FLanTables& Tables)
{
	return Compute(Input, Tables, true);
}

FBroadcastResult URatingCalculator::Preview(const FBroadcastInput& Input, const FLanTables& Tables)
{
	return Compute(Input, Tables, false);
}

FBroadcastResult URatingCalculator::Compute(const FBroadcastInput& In, const FLanTables& T, bool bNoise)
{
	FBroadcastResult R;
	if (T.Segments.Num() != LanConst::NumSegments || T.Tones.Num() != LanConst::NumTones || T.Normalizer <= 0.f)
	{
		return R; // tables not loaded
	}

	// Segment weights + city modifiers (GAME_DESIGN 6.3)
	float W[LanConst::NumSegments];
	for (int32 s = 0; s < LanConst::NumSegments; ++s)
	{
		W[s] = T.Segments[s].Weight;
		if (In.Stats.Fear >= T.FearHigh.Threshold) { W[s] += T.FearHigh.WeightDelta[s]; }
		if (In.Stats.Trust <= T.TrustLow.Threshold) { W[s] += T.TrustLow.WeightDelta[s]; }
		W[s] = FMath::Max(0.f, W[s]);
	}

	const FLanEventRow* Ev[LanConst::NumBeats] = {};
	float I[LanConst::NumBeats] = {};
	float B[LanConst::NumBeats][LanConst::NumSegments] = {};
	float FearSum = 0.f, CatSum = 0.f, TruthSum = 0.f, BuzzSum = 0.f;
	int32 Filled = 0;

	for (int32 i = 0; i < LanConst::NumBeats; ++i)
	{
		const FBeatPick& Pick = In.Beats[i];
		Ev[i] = Pick.EventId.IsNone() ? nullptr : T.FindEvent(Pick.EventId);
		if (!Ev[i])
		{
			continue;
		}
		const FLanEventRow& E = *Ev[i];
		const bool bCat = E.Tags.Contains(LanIds::CatTag);

		// I_i, reduced for cats
		I[i] = static_cast<float>(E.Intensity);
		if (bCat)
		{
			I[i] *= FMath::Max(T.CatDecayMin, FMath::Pow(T.CatDecayBase, static_cast<float>(FMath::Max(0, In.CatBeatsSoFar))));
		}

		const bool bHasPrev = i > 0 && Ev[i - 1] != nullptr;

		// combo_i: escalation rewarded (compares the decayed intensities)
		float Combo = 1.f;
		if (bHasPrev)
		{
			if (FMath::IsNearlyEqual(I[i], I[i - 1], 1e-4f)) { Combo = T.ComboEqual; }
			else { Combo = I[i] > I[i - 1] ? T.ComboUp : T.ComboDown; }
		}

		// repeat_i: same EventId earlier in this broadcast, else shared tag with beat i-1
		float Repeat = 1.f;
		bool bSame = false;
		for (int32 j = 0; j < i; ++j)
		{
			bSame |= (In.Beats[j].EventId == Pick.EventId && Ev[j] != nullptr);
		}
		if (bSame)
		{
			Repeat = T.RepeatSame;
		}
		else if (bHasPrev)
		{
			for (const FName& Tag : E.Tags)
			{
				if (Ev[i - 1]->Tags.Contains(Tag)) { Repeat = T.RepeatSharedTag; break; }
			}
		}

		for (int32 s = 0; s < LanConst::NumSegments; ++s)
		{
			const FLanSegmentRow& Seg = T.Segments[s];
			const float TruthF = Seg.bTruthFactor ? T.TruthBase + T.TruthSlope * E.Truth : 1.f;
			B[i][s] = I[i] * Seg.Affinity(Pick.Tone) * TruthF * Combo * Repeat;
		}

		// stat delta ingredients
		FearSum += I[i] * T.Tones[static_cast<int32>(Pick.Tone)].FearGain;
		if (bCat) { CatSum += T.CatBeatBase * I[i] + (Pick.Tone == ETone::Cute ? T.CatCuteBonus : 0.f); }
		TruthSum += E.Truth;
		++Filled;
		if (Pick.EventId == LanIds::ZoomPopEvent) { BuzzSum += 1.f; }
	}

	// Seeded noise, once per broadcast
	float Noise = 1.f;
	if (bNoise && T.NoiseMax > 0.f)
	{
		FRandomStream Stream(In.Seed);
		const float Mag = Stream.FRandRange(0.f, T.NoiseMax);
		Noise = Stream.FRand() < 0.5f ? 1.f - Mag : 1.f + Mag;
	}

	// Segment ratings, beat ratings, total
	for (int32 s = 0; s < LanConst::NumSegments; ++s)
	{
		float Sum = 0.f;
		for (int32 i = 0; i < LanConst::NumBeats; ++i)
		{
			Sum += B[i][s];
			R.BeatRating[i] += W[s] * 100.f * B[i][s] / T.Normalizer;
		}
		R.SegmentRating[s] = FMath::Clamp(100.f * Sum / T.Normalizer * Noise, 0.f, 100.f);
		R.Rating += W[s] * R.SegmentRating[s];
	}
	R.Rating = FMath::Clamp(R.Rating, 0.f, 100.f);
	for (int32 i = 0; i < LanConst::NumBeats; ++i)
	{
		R.BeatRating[i] *= Noise;
	}

	// Debrief reasons: the tone each segment liked most / least among the aired beats (ties keep the earlier beat).
	for (int32 s = 0; s < LanConst::NumSegments; ++s)
	{
		float Best = -1.f;
		float Worst = 1e9f;
		for (int32 i = 0; i < LanConst::NumBeats; ++i)
		{
			if (!Ev[i])
			{
				continue;
			}
			const float Aff = T.Segments[s].Affinity(In.Beats[i].Tone);
			if (Aff > Best) { Best = Aff; R.BestTone[s] = In.Beats[i].Tone; }
			if (Aff < Worst) { Worst = Aff; R.WorstTone[s] = In.Beats[i].Tone; }
			R.bToneKnown[s] = true;
		}
	}

	// Stat deltas (before daily drift), clamped so Stats + Delta stays in 0..100
	const float AvgTruth = Filled > 0 ? TruthSum / Filled : T.TrustNeutralTruth;
	R.bSpun = Filled > 0 && AvgTruth < T.TrustNeutralTruth;
	const float RawFear = FearSum * T.FearStatMult;
	const float RawTrust = (AvgTruth - T.TrustNeutralTruth) * T.TrustPerTruth;
	const float RawCat = CatSum;
	const float RawBuzz = BuzzSum * T.BuzzPerZoomPop * R.Rating / FMath::Max(T.BuzzRefRating, KINDA_SMALL_NUMBER);
	R.Delta.Fear = FMath::Clamp(In.Stats.Fear + RawFear, 0.f, 100.f) - In.Stats.Fear;
	R.Delta.Trust = FMath::Clamp(In.Stats.Trust + RawTrust, 0.f, 100.f) - In.Stats.Trust;
	R.Delta.Catness = FMath::Clamp(In.Stats.Catness + RawCat, 0.f, 100.f) - In.Stats.Catness;
	R.Delta.Buzz = FMath::Clamp(In.Stats.Buzz + RawBuzz, 0.f, 100.f) - In.Stats.Buzz;
	return R;
}
