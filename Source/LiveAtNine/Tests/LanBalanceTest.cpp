// Automation test LiveAtNine.Balance.Quotas  (run: Automation RunTests LiveAtNine.Balance)
// Pure C++, no editor: enumerates every legal 3-slot assignment per day with the shipped CSVs (Content/_Game/Data).
//
// Assumptions (state of the city on day d, "a typical run with modest drift"):
//   Fear = StartFear + 4 * (d-1), Trust = StartTrust, Catness = StartCatness, CatBeatsSoFar = d-1, noise 0.
//   Card pool of day d = every grounded event (all can be filmed) + the cumulative Days.csv NewCards (incl. jokers).
//   Tones = those with UnlockDay <= d. Slots are ordered; a card is used at most once per broadcast.
//   Complications (mirrors ULanRunSubsystem):
//     zoompop_required / finale multipliers; finale also needs FinaleMinTags distinct tags (CanGoLive).
//     rival_steals_clip: one filmed clip (grounded or today's NewCards) is removed from the pool, for every card the
//       rival may take; the day's reachable rating is the WORST of those.
//     locked_tone: one slot is fixed to one unlocked tone, for every (slot, tone) the run may roll; WORST of those.
//   The pool is every filmable card, so "best" is still an upper bound on a real 5-card hand; the asserts are:
//     reachable: worst-case best plan >= quota          not trivial: naive plan < quota on day >= 3
//   Naive plan = the first three non-joker cards unlocked (Days.csv order), default tone (Fear), as dealt.
#include "Misc/AutomationTest.h"
#include "Core/LanRunSubsystem.h"
#include "Core/RatingCalculator.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	float RateWithComplication(const FLanTables& T, const FLanDayRow& Row, const FBroadcastInput& In)
	{
		FBroadcastResult R = URatingCalculator::Preview(In, T);
		bool bHasZoomPop = false;
		for (const FBeatPick& Beat : In.Beats) { bHasZoomPop |= Beat.EventId == LanIds::ZoomPopEvent; }
		if (Row.ComplicationKind == TEXT("zoompop_required"))
		{
			LanRunMath::ApplyZoomPopBossMult(R, bHasZoomPop ? T.ZoomPopBossBonus : T.ZoomPopBossPenalty);
		}
		else if (Row.ComplicationKind == TEXT("finale"))
		{
			LanRunMath::ApplyFinaleRatingWeight(R, T.FinaleDeltaMult);
		}
		return R.Rating;
	}

	bool CanGoLive(const FLanTables& T, const FLanDayRow& Row, const FName (&Ids)[3])
	{
		if (Row.ComplicationKind != TEXT("finale")) { return true; }
		TSet<FName> Tags;
		for (const FName& Id : Ids) { Tags.Append(T.FindEvent(Id)->Tags); }
		return Tags.Num() >= FMath::RoundToInt(T.FinaleMinTags);
	}

	/** Best rating over every legal plan from Pool; LockedSlot (if != INDEX_NONE) is fixed to LockedTone. Optionally collects all ratings. */
	float BestPlan(const FLanTables& T, const FLanDayRow& Row, FBroadcastInput In, const TArray<FName>& Pool,
		const TArray<ETone>& Tones, int32 LockedSlot, ETone LockedTone, TArray<float>* OutAll)
	{
		TArray<ETone> Allowed[3];
		for (int32 i = 0; i < 3; ++i)
		{
			if (i == LockedSlot) { Allowed[i].Add(LockedTone); } else { Allowed[i] = Tones; }
		}

		float Best = -1.f;
		const int32 N = Pool.Num();
		for (int32 A = 0; A < N; ++A)
		for (int32 B = 0; B < N; ++B)
		for (int32 C = 0; C < N; ++C)
		{
			if (A == B || A == C || B == C) { continue; }
			const FName Ids[3] = { Pool[A], Pool[B], Pool[C] };
			if (!CanGoLive(T, Row, Ids)) { continue; }
			for (int32 i = 0; i < 3; ++i) { In.Beats[i].EventId = Ids[i]; }
			for (const ETone T0 : Allowed[0])
			for (const ETone T1 : Allowed[1])
			for (const ETone T2 : Allowed[2])
			{
				In.Beats[0].Tone = T0;
				In.Beats[1].Tone = T1;
				In.Beats[2].Tone = T2;
				const float Rating = RateWithComplication(T, Row, In);
				Best = FMath::Max(Best, Rating);
				if (OutAll) { OutAll->Add(Rating); }
			}
		}
		return Best;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanBalanceQuotas, "LiveAtNine.Balance.Quotas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLanBalanceQuotas::RunTest(const FString& Parameters)
{
	FLanTables T;
	TArray<FString> Errors;
	const bool bLoaded = T.LoadFromDataDir(FPaths::ProjectContentDir() / TEXT("_Game/Data"), &Errors);
	for (const FString& E : Errors) { AddError(E); }
	if (!TestTrue("CSV data loads", bLoaded)) { return false; }

	AddInfo(TEXT("day | quota | free best | median | p25 | assignments | share >= quota | worst-case best | naive | scenarios"));
	for (int32 Day = 1; Day <= T.Days.Num(); ++Day)
	{
		const FLanDayRow& Row = T.Days[Day - 1];

		// Pool: grounded events + cumulative NewCards. Naive hand: first three non-joker unlocked cards.
		TArray<FName> Pool, Naive;
		for (const TPair<FName, FLanEventRow>& P : T.Events)
		{
			if (P.Value.bGrounded) { Pool.AddUnique(P.Key); }
		}
		const TArray<FName> Filmable = [&]
		{
			TArray<FName> F = Pool;
			for (const FName& Id : Row.NewCards) { if (T.FindEvent(Id)) { F.AddUnique(Id); } }
			return F;
		}();
		for (int32 d = 0; d < Day; ++d)
		{
			for (const FName& Id : T.Days[d].NewCards)
			{
				if (!T.FindEvent(Id)) { continue; }
				Pool.AddUnique(Id);
				if (Id != LanIds::ZoomPopEvent && Id != FName(TEXT("expert"))) { Naive.AddUnique(Id); }
			}
		}
		Pool.Sort(FNameLexicalLess());

		TArray<ETone> Tones;
		for (int32 t = 0; t < LanConst::NumTones; ++t)
		{
			if (T.Tones[t].UnlockDay <= Day) { Tones.Add(static_cast<ETone>(t)); }
		}

		FBroadcastInput In;
		In.Stats = T.StartStats;
		In.Stats.Fear = FMath::Min(100.f, T.StartStats.Fear + 4.f * (Day - 1));
		In.CatBeatsSoFar = Day - 1;
		In.DayIndex = Day;

		// Unconstrained distribution (free tones, full pool)
		TArray<float> Ratings;
		BestPlan(T, Row, In, Pool, Tones, INDEX_NONE, ETone::Fear, &Ratings);
		if (!TestTrue(*FString::Printf(TEXT("day %d has legal assignments"), Day), Ratings.Num() > 0)) { continue; }
		Ratings.Sort();
		const int32 Count = Ratings.Num();
		const float Quota = static_cast<float>(Row.Quota);
		int32 Passing = 0;
		for (const float R : Ratings) { Passing += R >= Quota ? 1 : 0; }

		// Worst-case reachable rating over the day's complication scenarios
		float Worst = Ratings.Last();
		int32 Scenarios = 1;
		if (Row.ComplicationKind == TEXT("rival_steals_clip"))
		{
			Worst = TNumericLimits<float>::Max();
			Scenarios = 0;
			for (const FName& Stolen : Filmable)
			{
				TArray<FName> Left = Pool;
				Left.Remove(Stolen);
				const float Best = BestPlan(T, Row, In, Left, Tones, INDEX_NONE, ETone::Fear, nullptr);
				Worst = FMath::Min(Worst, Best);
				++Scenarios;
				if (Best < Quota) { AddInfo(FString::Printf(TEXT("day %d: stolen '%s' leaves best %.1f < quota %d"), Day, *Stolen.ToString(), Best, Row.Quota)); }
			}
		}
		else if (Row.ComplicationKind == TEXT("locked_tone"))
		{
			Worst = TNumericLimits<float>::Max();
			Scenarios = 0;
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				for (const ETone Tone : Tones)
				{
					const float Best = BestPlan(T, Row, In, Pool, Tones, Slot, Tone, nullptr);
					Worst = FMath::Min(Worst, Best);
					++Scenarios;
					if (Best < Quota) { AddInfo(FString::Printf(TEXT("day %d: slot %d locked to tone %d leaves best %.1f < quota %d"), Day, Slot, static_cast<int32>(Tone), Best, Row.Quota)); }
				}
			}
		}

		// Naive plan: first three non-joker unlocked cards, default tone
		float NaiveRating = -1.f;
		if (Naive.Num() >= 3)
		{
			FBroadcastInput NaiveIn = In;
			for (int32 i = 0; i < 3; ++i)
			{
				NaiveIn.Beats[i].EventId = Naive[i];
				NaiveIn.Beats[i].Tone = FBeatPick().Tone;
			}
			NaiveRating = RateWithComplication(T, Row, NaiveIn);
		}

		AddInfo(FString::Printf(TEXT("day %d | %d | %.1f | %.1f | %.1f | %d | %.0f%% | %.1f | %.1f | %d"),
			Day, Row.Quota, Ratings.Last(), Ratings[Count / 2], Ratings[Count / 4], Count, 100.f * Passing / Count, Worst, NaiveRating, Scenarios));
		TestTrue(*FString::Printf(TEXT("day %d: worst-case best rating (%.1f) reaches quota (%d)"), Day, Worst, Row.Quota), Worst >= Quota);
		if (Day >= 3)
		{
			TestTrue(*FString::Printf(TEXT("day %d: naive plan (%.1f) misses quota (%d)"), Day, NaiveRating, Row.Quota), NaiveRating < Quota);
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
