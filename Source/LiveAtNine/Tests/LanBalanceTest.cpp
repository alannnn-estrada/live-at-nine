// Automation test LiveAtNine.Balance.Quotas  (run: Automation RunTests LiveAtNine.Balance)
// Pure C++, no editor: enumerates every legal 3-slot assignment per day with the shipped CSVs (Content/_Game/Data)
// and logs best / median / 25th percentile rating next to the day's quota. Only sanity is asserted (best >= quota).
//
// Assumptions (state of the city on day d, "a typical run with modest drift"):
//   Fear = StartFear + 4 * (d-1), Trust = StartTrust, Catness = StartCatness, CatBeatsSoFar = d-1, noise 0.
//   Card pool of day d = every grounded event (all can be filmed) + the cumulative Days.csv NewCards (incl. jokers).
//   Tones = those with UnlockDay <= d. Slots are ordered; a card is used at most once per broadcast.
//   Complications: zoompop_required and finale multipliers are applied; finale also needs FinaleMinTags distinct tags.
//   Not modelled: rival_steals_clip (hand only) and locked_tone (one tone fixed): best/median are free-tone upper bounds.
#include "Misc/AutomationTest.h"
#include "Core/LanRunSubsystem.h"
#include "Core/RatingCalculator.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanBalanceQuotas, "LiveAtNine.Balance.Quotas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLanBalanceQuotas::RunTest(const FString& Parameters)
{
	FLanTables T;
	TArray<FString> Errors;
	const bool bLoaded = T.LoadFromDataDir(FPaths::ProjectContentDir() / TEXT("_Game/Data"), &Errors);
	for (const FString& E : Errors) { AddError(E); }
	if (!TestTrue("CSV data loads", bLoaded)) { return false; }

	AddInfo(TEXT("day | quota | best | median | p25 | assignments | share >= quota | quota/best"));
	for (int32 Day = 1; Day <= T.Days.Num(); ++Day)
	{
		const FLanDayRow& Row = T.Days[Day - 1];

		// Pool: grounded events + cumulative NewCards
		TArray<FName> Pool;
		for (const TPair<FName, FLanEventRow>& P : T.Events)
		{
			if (P.Value.bGrounded) { Pool.AddUnique(P.Key); }
		}
		for (int32 d = 0; d < Day; ++d)
		{
			for (const FName& Id : T.Days[d].NewCards)
			{
				if (T.FindEvent(Id)) { Pool.AddUnique(Id); }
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

		TArray<float> Ratings;
		const int32 N = Pool.Num();
		const int32 NT = Tones.Num();
		for (int32 A = 0; A < N; ++A)
		for (int32 B = 0; B < N; ++B)
		for (int32 C = 0; C < N; ++C)
		{
			if (A == B || A == C || B == C) { continue; }
			const FName Ids[3] = { Pool[A], Pool[B], Pool[C] };

			if (Row.ComplicationKind == TEXT("finale"))
			{
				TSet<FName> Tags;
				for (const FName& Id : Ids) { Tags.Append(T.FindEvent(Id)->Tags); }
				if (Tags.Num() < FMath::RoundToInt(T.FinaleMinTags)) { continue; }
			}
			const bool bHasZoomPop = Ids[0] == LanIds::ZoomPopEvent || Ids[1] == LanIds::ZoomPopEvent || Ids[2] == LanIds::ZoomPopEvent;

			for (int32 TA = 0; TA < NT; ++TA)
			for (int32 TB = 0; TB < NT; ++TB)
			for (int32 TC = 0; TC < NT; ++TC)
			{
				const int32 Ti[3] = { TA, TB, TC };
				for (int32 i = 0; i < 3; ++i)
				{
					In.Beats[i].EventId = Ids[i];
					In.Beats[i].Tone = Tones[Ti[i]];
				}
				FBroadcastResult R = URatingCalculator::Preview(In, T);
				if (Row.ComplicationKind == TEXT("zoompop_required"))
				{
					LanRunMath::ApplyZoomPopBossMult(R, bHasZoomPop ? T.ZoomPopBossBonus : T.ZoomPopBossPenalty);
				}
				else if (Row.ComplicationKind == TEXT("finale"))
				{
					LanRunMath::ApplyFinaleRatingWeight(R, T.FinaleDeltaMult);
				}
				Ratings.Add(R.Rating);
			}
		}

		if (!TestTrue(*FString::Printf(TEXT("day %d has legal assignments"), Day), Ratings.Num() > 0)) { continue; }
		Ratings.Sort();
		const int32 Count = Ratings.Num();
		const float Best = Ratings.Last();
		const float Quota = static_cast<float>(Row.Quota);
		int32 Passing = 0;
		for (const float R : Ratings) { Passing += R >= Quota ? 1 : 0; }

		AddInfo(FString::Printf(TEXT("day %d | quota %d | best %.1f | median %.1f | p25 %.1f | %d | %.0f%% | %.2f"),
			Day, Row.Quota, Best, Ratings[Count / 2], Ratings[Count / 4], Count, 100.f * Passing / Count, Quota / FMath::Max(Best, 0.01f)));
		TestTrue(*FString::Printf(TEXT("day %d: best rating (%.1f) reaches quota (%d)"), Day, Best, Row.Quota), Best >= Quota);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
