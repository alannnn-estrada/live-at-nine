// Automation tests LiveAtNine.Run.*  (run: Automation RunTests LiveAtNine.Run)
// Hermetic: tables come from FLanTables::MakeDefault() (same numbers as Content/_Game/Data); only DataFiles reads the CSVs.
// Scripted play drives the public API only; the world is faked by a listener that reports every beat as finished.
#include "Misc/AutomationTest.h"
#include "Core/LanRunSubsystem.h"
#include "Core/RatingCalculator.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

#define LAN_RUN_TEST(Class, Path) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "LiveAtNine.Run." Path, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool Class::RunTest(const FString& Parameters)

// Equality for enums / FName (TestEqual has no overload for them).
#define LAN_EQ(What, A, B) TestTrue(What, (A) == (B))

namespace
{
	/** Subsystem + counters + a fake world. Not copyable (listeners capture this).
	 *  UGameInstanceSubsystem::GetGameInstance() CastChecked-requires a UGameInstance Outer;
	 *  keep that owner alive for the harness lifetime (GetTransientPackage Outer Ensures). */
	struct FHarness
	{
		TStrongObjectPtr<UGameInstance> GameInstance;
		TStrongObjectPtr<ULanRunSubsystem> Obj;
		TArray<EDayPhase> Phases;
		int32 Beats = 0;
		int32 DayResults = 0;
		int32 Clips = 0;
		int32 EndedCount = 0;
		int32 Changed = 0;
		FName Ended;
		bool bAutoBeats = true;
		TFunction<void(EDayPhase)> OnPhaseHook;

		explicit FHarness(const FLanTables& Tables)
		{
			GameInstance.Reset(NewObject<UGameInstance>());
			Obj.Reset(NewObject<ULanRunSubsystem>(GameInstance.Get()));
			Obj->InitForTest(Tables);
			Obj->OnPhaseChanged.AddLambda([this](EDayPhase P)
			{
				Phases.Add(P);
				if (OnPhaseHook) { OnPhaseHook(P); }
			});
			Obj->OnChanged().AddLambda([this]() { ++Changed; });
			Obj->OnBroadcastBeat.AddLambda([this](int32 I, const FLanEventRow&, ETone)
			{
				++Beats;
				if (bAutoBeats) { Obj->NotifyBeatFinished(I); }
			});
			Obj->OnDayResult.AddLambda([this](const FBroadcastResult&) { ++DayResults; });
			Obj->OnClipFilmed.AddLambda([this](FName) { ++Clips; });
			Obj->OnRunEnded.AddLambda([this](FName E) { ++EndedCount; Ended = E; });
		}
		FHarness(const FHarness&) = delete;
		ULanRunSubsystem* operator->() const { return Obj.Get(); }
		/** Contract surface used by UI; prefer this for ILanRunView methods. */
		ILanRunView* View() const { return Obj.Get(); }
	};

	FLanTables WithQuota(int32 Quota)
	{
		FLanTables T = FLanTables::MakeDefault();
		for (FLanDayRow& D : T.Days) { D.Quota = Quota; }
		return T;
	}

	void PlaceFirstThree(FHarness& H)
	{
		const TArray<FName> Hand = H->GetHand();
		H->PlaceCard(0, Hand[0]); H->PlaceCard(1, Hand[1]); H->PlaceCard(2, Hand[2]);
	}

	/** Brief -> Recon (film rain) -> Edit (first legal triple, all Fear) -> Broadcast -> Debrief. False if it got stuck. */
	bool PlayDay(FHarness& H, bool bFilm = true)
	{
		H->BeginRecon();
		if (bFilm) { H->FilmClip("rain"); }
		H->EndRecon();
		TArray<FName> Cards = H->GetHand();
		Cards.Append(H->GetSpice());
		for (const FName& A : Cards) for (const FName& B : Cards) for (const FName& C : Cards)
		{
			if (A == B || A == C || B == C) { continue; }
			H->PlaceCard(0, A); H->PlaceCard(1, B); H->PlaceCard(2, C);
			if (H->CanGoLive())
			{
				H->GoLive();
				return H->GetPhase() == EDayPhase::Debrief;
			}
		}
		return false;
	}

	/** Plays until an ending (max 10 days). Returns the ending id. */
	FName RunWeek(const FLanTables& T, FName Contract, int32 Seed)
	{
		FHarness H(T);
		H->StartRunSeeded(Contract, Seed);
		for (int32 Guard = 0; Guard < 10 && H->GetPhase() != EDayPhase::Ending; ++Guard)
		{
			if (!PlayDay(H)) { break; }
			H->NextDay();
		}
		return H->GetEndingId();
	}

	void SetThreshold(FLanTables& T, FName Id, float V)
	{
		for (FLanContractDef& C : T.Contracts) { if (C.Id == Id) { C.Threshold = V; } }
	}
}

// (1) Full 7-day run through the public API: phases in order every day, 21 beats, 7 results, one ending.
LAN_RUN_TEST(FLanRunFullWeek, "FullWeek")
{
	FHarness H(WithQuota(1));
	H->StartRunSeeded("cats", 42);
	LAN_EQ("starts in Brief", H->GetPhase(), EDayPhase::Brief);
	TestEqual("3 pink slips", H->GetStrikes(), 3);
	TestEqual("start Trust from tables", H->GetStats().Trust, 70.f, 0.001f);

	for (int32 Day = 1; Day <= 7; ++Day)
	{
		TestEqual("day index", H->GetDayIndex(), Day);
		TestEqual("quota from tables", H->GetQuota(), 1);
		H.Phases.Reset();
		if (!TestTrue(*FString::Printf(TEXT("day %d played"), Day), PlayDay(H))) { return false; }
		const TArray<EDayPhase> Expected = { EDayPhase::Recon, EDayPhase::Edit, EDayPhase::Broadcast, EDayPhase::Debrief };
		TestTrue(*FString::Printf(TEXT("day %d phase order"), Day), H.Phases == Expected);
		TestTrue("day passed", H->GetLastResult().bPassedQuota);
		TestTrue("rating > 0", H->GetLastResult().Rating > 0.f);
		H->NextDay();
	}
	LAN_EQ("ends after day 7", H->GetPhase(), EDayPhase::Ending);
	TestEqual("beats", H.Beats, 21);
	TestEqual("day results", H.DayResults, 7);
	TestEqual("clips", H.Clips, 7);
	TestEqual("one OnRunEnded", H.EndedCount, 1);
	LAN_EQ("same id", H.Ended, H->GetEndingId());
	TestEqual("no strikes lost", H->GetStrikes(), 3);
	TestTrue("perfect week", H->IsPerfectWeek());
	const TSet<FName> Valid = { FName(TEXT("hero")), FName(TEXT("mogul")), FName(TEXT("disappointed")), FName(TEXT("honest")) };
	TestTrue("legal ending", Valid.Contains(H->GetEndingId()));
	return true;
}

// (2) Strikes: a day under quota costs one pink slip; 0 left => `pinkslip` ending after the debrief.
LAN_RUN_TEST(FLanRunStrikes, "Strikes")
{
	FHarness H(WithQuota(1000));
	H->StartRunSeeded("zoompop", 7);
	for (int32 Day = 1; Day <= 3; ++Day)
	{
		TestTrue("day played", PlayDay(H));
		TestFalse("under quota", H->GetLastResult().bPassedQuota);
		TestEqual("strikes left", H->GetStrikes(), 3 - Day);
		H->NextDay();
	}
	LAN_EQ("fired: Ending", H->GetPhase(), EDayPhase::Ending);
	LAN_EQ("pinkslip", H->GetEndingId(), FName(TEXT("pinkslip")));
	TestEqual("stopped on day 3", H->GetDayIndex(), 3);
	TestFalse("not perfect", H->IsPerfectWeek());
	return true;
}

// (3) Contract check at the end of the last day + ending selection (GAME_DESIGN 12), thresholds bent through the tables.
LAN_RUN_TEST(FLanRunContracts, "Contracts")
{
	FLanTables T = WithQuota(1);
	T.HeroTrustMin = 0.f;
	SetThreshold(T, "zoompop", 0.f);
	LAN_EQ("met + trusted => hero", RunWeek(T, "zoompop", 3), FName(TEXT("hero")));
	T.HeroTrustMin = 101.f;
	LAN_EQ("met + untrusted => mogul", RunWeek(T, "zoompop", 3), FName(TEXT("mogul")));

	T = WithQuota(1);
	SetThreshold(T, "panic", 101.f);
	SetThreshold(T, "honest", 101.f);
	LAN_EQ("failed => disappointed", RunWeek(T, "panic", 3), FName(TEXT("disappointed")));
	SetThreshold(T, "honest", 0.f);
	LAN_EQ("failed but Trust target reached => honest", RunWeek(T, "panic", 3), FName(TEXT("honest")));
	LAN_EQ("honest contract met => honest", RunWeek(T, "honest", 3), FName(TEXT("honest")));

	// D1 thresholds and stats
	const FLanTables D = FLanTables::MakeDefault();
	TestEqual("zoompop target", D.FindContract("zoompop")->Threshold, 70.f);
	TestEqual("cats target", D.FindContract("cats")->Threshold, 80.f);
	TestEqual("panic target", D.FindContract("panic")->Threshold, 80.f);
	TestEqual("honest target", D.FindContract("honest")->Threshold, 85.f);
	TestFalse("start state meets nothing", D.FindContract("panic")->IsMet(D.StartStats));
	return true;
}

// (4) Tone unlock by day (D2): Fear+Cute day 1, Humor day 2, Outrage day 3.
LAN_RUN_TEST(FLanRunToneUnlock, "ToneUnlock")
{
	FHarness H(WithQuota(1));
	H->StartRunSeeded("cats", 1);
	for (int32 Day = 1; Day <= 3; ++Day)
	{
		TestTrue("Fear", H->IsToneUnlocked(ETone::Fear));
		TestTrue("Cute", H->IsToneUnlocked(ETone::Cute));
		LAN_EQ("Humor unlock", H->IsToneUnlocked(ETone::Humor), Day >= 2);
		LAN_EQ("Outrage unlock", H->IsToneUnlocked(ETone::Outrage), Day >= 3);

		H->BeginRecon();
		H->EndRecon();
		PlaceFirstThree(H);
		H->SetTone(0, ETone::Humor);
		LAN_EQ("Humor only when unlocked", H->GetSlot(0).Tone, Day >= 2 ? ETone::Humor : ETone::Fear);
		H->SetTone(0, ETone::Outrage);
		LAN_EQ("Outrage only when unlocked", H->GetSlot(0).Tone, Day >= 3 ? ETone::Outrage : (Day >= 2 ? ETone::Humor : ETone::Fear));
		H->SetTone(0, ETone::Cute);
		LAN_EQ("Cute always", H->GetSlot(0).Tone, ETone::Cute);

		H->GoLive();
		LAN_EQ("debrief", H->GetPhase(), EDayPhase::Debrief);
		H->NextDay();
	}
	return true;
}

// (5) Deterministic deck: same seed => same hands; different seeds => the deal differs. Hand rules.
LAN_RUN_TEST(FLanRunDeck, "DeterministicDeck")
{
	auto HandsFor = [](int32 Seed)
	{
		FHarness H(WithQuota(1));
		H->StartRunSeeded("cats", Seed);
		TArray<TArray<FName>> Hands;
		for (int32 Day = 1; Day <= 4; ++Day)
		{
			H->BeginRecon();
			H->EndRecon();
			Hands.Add(H->GetHand());
			PlaceFirstThree(H);
			H->GoLive();
			H->NextDay();
		}
		return Hands;
	};

	TestTrue("same seed, same deck", HandsFor(99) == HandsFor(99));
	bool bDiffer = false;
	for (int32 Seed = 1; Seed <= 6; ++Seed) { bDiffer |= HandsFor(Seed) != HandsFor(Seed + 100); }
	TestTrue("different seeds deal differently", bDiffer);

	// Clips lead the hand; grounded or today's NewCards may be filmed; size 3..5, unique ids, no spice on day 1.
	FHarness H(WithQuota(1));
	H->StartRunSeeded("cats", 5);
	H->BeginRecon();
	H->FilmClip("traffic");   // grounded (not in day 1's card list, still a legal clip)
	H->FilmClip("ufo");       // not grounded and not in day 1 NewCards: refused
	H->EndRecon();
	const TArray<FName> Hand = H->GetHand();
	LAN_EQ("first card is the clip", Hand[0], FName(TEXT("traffic")));
	TestEqual("only the grounded clip was filmed", H.Clips, 1);
	TestTrue("hand size 3..5", Hand.Num() >= 3 && Hand.Num() <= 5);
	TestEqual("unique", TSet<FName>(Hand).Num(), Hand.Num());
	TestEqual("no spice on day 1", H->GetSpice().Num(), 0);
	return true;
}

// (6) Edit rules: clear with NAME_None, moving instead of duplicating, only hand/spice cards, CanGoLive, wrong-phase intents,
//     skip path, stale beat reports.
LAN_RUN_TEST(FLanRunEditRules, "EditRules")
{
	FHarness H(WithQuota(1));
	H.bAutoBeats = false;
	H->StartRunSeeded("cats", 11);
	H->PlaceCard(0, "rain");
	LAN_EQ("no placing in Brief", H->GetSlot(0).EventId, FName(NAME_None));
	H->BeginRecon();
	H->FilmClip("rain");
	H->FilmClip("rain");
	TestEqual("a clip once", H.Clips, 1);
	H->EndRecon();
	const TArray<FName> Hand = H->GetHand();

	H->PlaceCard(0, Hand[0]);
	H->PlaceCard(1, Hand[1]);
	TestFalse("2 slots: not live", H->CanGoLive());
	H->PlaceCard(2, "zoompop"); // not in hand/spice today
	LAN_EQ("foreign card ignored", H->GetSlot(2).EventId, FName(NAME_None));
	H->PlaceCard(1, Hand[0]); // moves
	LAN_EQ("moved", H->GetSlot(1).EventId, Hand[0]);
	LAN_EQ("source slot cleared", H->GetSlot(0).EventId, FName(NAME_None));
	H->PlaceCard(1, NAME_None);
	LAN_EQ("cleared", H->GetSlot(1).EventId, FName(NAME_None));
	H->GoLive();
	LAN_EQ("GoLive refused when not ready", H->GetPhase(), EDayPhase::Edit);

	PlaceFirstThree(H);
	TestTrue("ready", H->CanGoLive());
	H->GoLive();
	LAN_EQ("Broadcast", H->GetPhase(), EDayPhase::Broadcast);
	TestEqual("first beat fired, waits for the world", H.Beats, 1);
	H->NotifyBeatFinished(2); // out of order: ignored
	TestEqual("still first", H.Beats, 1);
	H->NotifyBeatFinished(0);
	TestEqual("second beat", H.Beats, 2);
	H->NotifyBeatFinished(0); // stale: ignored
	TestEqual("still second", H.Beats, 2);
	H.View()->SkipBroadcast();
	LAN_EQ("skip -> Debrief", H.View()->GetPhase(), EDayPhase::Debrief);
	TestEqual("result published", H.DayResults, 1);
	H->NotifyBeatFinished(1);
	LAN_EQ("late report ignored", H.View()->GetPhase(), EDayPhase::Debrief);

	float ProgressValue = -1.f, ProgressTarget = -1.f;
	TestTrue("contract progress after debrief", H.View()->GetContractProgress(ProgressValue, ProgressTarget));
	TestEqual("cats target", ProgressTarget, 80.f, 0.001f);
	TestEqual("cats value is Catness", ProgressValue, H.View()->GetStats().Catness, 0.001f);

	const FLanStats S = H.View()->GetStats();
	TestTrue("stats in range", S.Fear >= 0.f && S.Fear <= 100.f && S.Trust >= 0.f && S.Trust <= 100.f
		&& S.Catness >= 0.f && S.Catness <= 100.f && S.Buzz >= 0.f && S.Buzz <= 100.f);
	return true;
}

// (7) Complications (GAME_DESIGN 9): rival steals a clip (day 5), locked tone (day 6).
LAN_RUN_TEST(FLanRunComplications, "Complications")
{
	FHarness H(WithQuota(1));
	H->StartRunSeeded("cats", 21);
	for (int32 Day = 1; Day <= 4; ++Day) { PlayDay(H); H->NextDay(); }

	// Day 5: rival
	TestEqual("day 5", H->GetDayIndex(), 5);
	H->BeginRecon();
	H->FilmClip("rain");
	H->FilmClip("traffic");
	H->EndRecon();
	const FName Stolen = H.View()->GetStolenClip();
	TestTrue("one clip stolen", Stolen == FName(TEXT("rain")) || Stolen == FName(TEXT("traffic")));
	TestFalse("stolen clip not in hand", H.View()->GetHand().Contains(Stolen));
	TestTrue("other clip kept", H.View()->GetHand().Contains(Stolen == FName(TEXT("rain")) ? FName(TEXT("traffic")) : FName(TEXT("rain"))));
	TestEqual("no locked tone on day 5", H.View()->GetLockedSlot(), static_cast<int32>(INDEX_NONE));
	PlaceFirstThree(H);
	H->GoLive();
	H->NextDay();

	// Day 6: locked tone
	H->BeginRecon();
	H->EndRecon();
	LAN_EQ("rival only on day 5", H.View()->GetStolenClip(), FName(NAME_None));
	const int32 Locked = H.View()->GetLockedSlot();
	TestTrue("a slot is locked", Locked >= 0 && Locked < 3);
	const ETone LockedTone = H.View()->GetSlot(Locked).Tone;
	TestTrue("locked tone is an unlocked tone", H.View()->IsToneUnlocked(LockedTone));
	for (int32 t = 0; t < LanConst::NumTones; ++t) { H.View()->SetTone(Locked, static_cast<ETone>(t)); }
	LAN_EQ("locked tone does not change", H.View()->GetSlot(Locked).Tone, LockedTone);
	const int32 Other = (Locked + 1) % 3;
	H.View()->SetTone(Other, ETone::Cute);
	LAN_EQ("other slots stay free", H.View()->GetSlot(Other).Tone, ETone::Cute);
	return true;
}

// (8) Finale: mandatory distinct tags (tunable). Day-4 ZoomPop boss: penalty if ignored, bonus if used (tunable).
LAN_RUN_TEST(FLanRunFinaleAndBoss, "FinaleAndBoss")
{
	// Finale needs FinaleMinTags distinct tags: impossible with 99, trivial with 1.
	for (const float MinTags : { 99.f, 1.f })
	{
		FLanTables T = WithQuota(1);
		T.FinaleMinTags = MinTags;
		FHarness H(T);
		H->StartRunSeeded("cats", 8);
		for (int32 Day = 1; Day <= 6; ++Day) { PlayDay(H); H->NextDay(); }
		TestEqual("day 7", H->GetDayIndex(), 7);
		H->BeginRecon();
		H->EndRecon();
		PlaceFirstThree(H);
		TestTrue(*FString::Printf(TEXT("finale rule, min tags %.0f"), MinTags), H->CanGoLive() == (MinTags <= 1.f));
	}

	// ZoomPop boss on day 4: rating of a fixed hand scales with the tunables.
	auto Day4Preview = [](float Bonus, float Penalty, bool bUseZoomPop)
	{
		FLanTables T = WithQuota(1);
		T.ZoomPopBossBonus = Bonus;
		T.ZoomPopBossPenalty = Penalty;
		FHarness H(T);
		H->StartRunSeeded("zoompop", 4);
		for (int32 Day = 1; Day <= 3; ++Day) { PlayDay(H, false); H->NextDay(); }
		H->BeginRecon();
		H->EndRecon();
		const TArray<FName> Hand = H->GetHand();
		H->PlaceCard(0, Hand[0]); H->PlaceCard(1, Hand[1]);
		H->PlaceCard(2, bUseZoomPop ? FName(TEXT("zoompop")) : Hand[2]);
		return H->GetPreview().Rating;
	};
	const float IgnoredBase = Day4Preview(1.f, 1.f, false);
	const float UsedBase = Day4Preview(1.f, 1.f, true);
	TestTrue("base ratings are positive", IgnoredBase > 0.f && UsedBase > 0.f);
	TestEqual("ignored: x penalty", Day4Preview(1.f, 0.5f, false), IgnoredBase * 0.5f, 0.001f);
	TestEqual("used: x bonus", Day4Preview(1.5f, 1.f, true), FMath::Min(100.f, UsedBase * 1.5f), 0.001f);
	return true;
}

// (9) The CSVs in Content/_Game/Data load without errors and agree with the hard-wired test defaults.
LAN_RUN_TEST(FLanRunDataFiles, "DataFiles")
{
	FLanTables T;
	TArray<FString> Errors;
	const bool bOk = T.LoadFromDataDir(FPaths::ProjectContentDir() / TEXT("_Game/Data"), &Errors);
	for (const FString& E : Errors) { AddError(E); }
	TestTrue("CSV data loads", bOk);

	const FLanTables D = FLanTables::MakeDefault();
	TestEqual("IntroSeconds from Tuning.csv", T.IntroSeconds, 8.f);
	TestEqual("IntroSeconds default", FLanTables::MakeDefault().IntroSeconds, 8.f);
	TestEqual("StudioOpenSeconds from Tuning.csv", T.StudioOpenSeconds, 6.f);
	TestEqual("StudioOutroSeconds from Tuning.csv", T.StudioOutroSeconds, 9.f);
	TestEqual("StreetInterviewSeconds from Tuning.csv", T.StreetInterviewSeconds, 3.5f);
	TestEqual("ExpertHoldSeconds from Tuning.csv", T.ExpertHoldSeconds, 7.f);
	TestEqual("StudioOpenSeconds default", FLanTables::MakeDefault().StudioOpenSeconds, 6.f);
	TestEqual("StudioOutroSeconds default", FLanTables::MakeDefault().StudioOutroSeconds, 9.f);
	TestEqual("7 days", T.Days.Num(), 7);
	TestEqual("4 contracts", T.Contracts.Num(), 4);
	for (int32 i = 0; i < 7 && i < T.Days.Num(); ++i)
	{
		TestEqual("quota", T.Days[i].Quota, D.Days[i].Quota);
		LAN_EQ("complication", T.Days[i].ComplicationKind, D.Days[i].ComplicationKind);
		TestTrue("new cards", T.Days[i].NewCards == D.Days[i].NewCards);
	}
	for (const FLanContractDef& C : D.Contracts)
	{
		const FLanContractDef* F = T.FindContract(C.Id);
		TestTrue("contract exists", F != nullptr);
		if (F)
		{
			TestEqual("stat", F->Stat, C.Stat);
			TestEqual("threshold", F->Threshold, C.Threshold);
			TestTrue("hidden", F->bHidden == C.bHidden);
		}
	}
	TestEqual("hand size", T.HandSize, D.HandSize);
	TestEqual("finale mult", T.FinaleDeltaMult, D.FinaleDeltaMult);
	return true;
}

// (10) T2b: finale scales ratings (not deltas); ZoomPop scales ratings + Buzz delta; helpers are pure.
LAN_RUN_TEST(FLanRunFinaleScaling, "FinaleScaling")
{
	FBroadcastResult Base;
	Base.Rating = 40.f;
	Base.SegmentRating[0] = 30.f; Base.SegmentRating[1] = 40.f; Base.SegmentRating[2] = 50.f;
	Base.BeatRating[0] = 10.f; Base.BeatRating[1] = 12.f; Base.BeatRating[2] = 18.f;
	Base.Delta.Fear = 5.f; Base.Delta.Trust = -2.f; Base.Delta.Catness = 3.f; Base.Delta.Buzz = 8.f;

	FBroadcastResult Finale = Base;
	LanRunMath::ApplyFinaleRatingWeight(Finale, 2.f);
	TestEqual("finale Rating x2", Finale.Rating, 80.f, 0.001f);
	TestEqual("finale segment0", Finale.SegmentRating[0], 60.f, 0.001f);
	TestEqual("finale beat2", Finale.BeatRating[2], 36.f, 0.001f);
	TestEqual("finale Fear delta unchanged", Finale.Delta.Fear, Base.Delta.Fear, 0.001f);
	TestEqual("finale Buzz delta unchanged", Finale.Delta.Buzz, Base.Delta.Buzz, 0.001f);

	FBroadcastResult Boss = Base;
	LanRunMath::ApplyZoomPopBossMult(Boss, 0.5f);
	TestEqual("boss Rating x0.5", Boss.Rating, 20.f, 0.001f);
	TestEqual("boss segment1", Boss.SegmentRating[1], 20.f, 0.001f);
	TestEqual("boss beat0", Boss.BeatRating[0], 5.f, 0.001f);
	TestEqual("boss Buzz delta x0.5", Boss.Delta.Buzz, 4.f, 0.001f);
	TestEqual("boss Fear delta unchanged", Boss.Delta.Fear, Base.Delta.Fear, 0.001f);

	// Wired into ComputeResult: day-7 preview rating scales; deltas do not.
	auto Day7 = [](float Mult)
	{
		FLanTables T = WithQuota(1);
		T.FinaleDeltaMult = Mult;
		FHarness H(T);
		H->StartRunSeeded("cats", 8);
		for (int32 Day = 1; Day <= 6; ++Day) { PlayDay(H); H->NextDay(); }
		H->BeginRecon();
		H->EndRecon();
		PlaceFirstThree(H);
		return H->GetPreview();
	};
	const FBroadcastResult One = Day7(1.f);
	const FBroadcastResult Two = Day7(2.f);
	TestTrue("day7 base rating > 0", One.Rating > 0.f);
	TestEqual("day7 Rating x2", Two.Rating, FMath::Min(100.f, One.Rating * 2.f), 0.05f);
	TestEqual("day7 Fear delta not scaled", Two.Delta.Fear, One.Delta.Fear, 0.05f);
	TestTrue("day7 quota uses scaled rating", Two.bPassedQuota == (Two.Rating >= 1.f));
	return true;
}

// (11) T2b: perfect week, no-op PlaceCard/SetTone, FilmClip validation, re-entrant SetPhase.
LAN_RUN_TEST(FLanRunReviewFixes, "ReviewFixes")
{
	// Perfect week: all days over quota => true; one miss => false.
	{
		FHarness H(WithQuota(1));
		H->StartRunSeeded("cats", 1);
		TestTrue("starts perfect", H->IsPerfectWeek());
		TestTrue("day1", PlayDay(H));
		TestTrue("still perfect after pass", H->IsPerfectWeek());
		H->NextDay();
	}
	{
		FHarness H(WithQuota(1000));
		H->StartRunSeeded("cats", 1);
		TestTrue("day under quota", PlayDay(H));
		TestFalse("perfect cleared on strike", H->IsPerfectWeek());
	}

	// FilmClip: wrong phase / unknown / over limit / not allowed => no state, no OnChanged / OnClipFilmed.
	{
		FHarness H(WithQuota(1));
		H->StartRunSeeded("cats", 2);
		H.Changed = 0;
		H->FilmClip("rain");
		TestEqual("FilmClip ignored in Brief", H.Clips, 0);
		TestEqual("no Changed in Brief", H.Changed, 0);

		H->BeginRecon();
		H.Changed = 0;
		H->FilmClip("no_such_event");
		TestEqual("unknown refused", H.Clips, 0);
		TestEqual("unknown no Changed", H.Changed, 0);

		H->FilmClip("hurricane"); // day 1 NewCards, not grounded
		TestEqual("today NewCards allowed", H.Clips, 1);
		TestTrue("Changed after valid clip", H.Changed > 0);

		H.Changed = 0;
		H->FilmClip("hurricane");
		TestEqual("duplicate refused", H.Clips, 1);
		TestEqual("duplicate no Changed", H.Changed, 0);

		H->FilmClip("rain");
		H->FilmClip("traffic");
		TestEqual("max 3 clips", H.Clips, 3);
		H.Changed = 0;
		H->FilmClip("crowd");
		TestEqual("over limit refused", H.Clips, 3);
		TestEqual("over limit no Changed", H.Changed, 0);
	}

	// No-op PlaceCard / SetTone: no OnChanged.
	{
		FHarness H(WithQuota(1));
		H->StartRunSeeded("cats", 3);
		H->BeginRecon();
		H->EndRecon();
		const TArray<FName> Hand = H->GetHand();
		H->PlaceCard(0, Hand[0]);
		H.Changed = 0;
		H->PlaceCard(0, Hand[0]);
		TestEqual("PlaceCard no-op silent", H.Changed, 0);
		H->SetTone(0, ETone::Cute);
		H.Changed = 0;
		H->SetTone(0, ETone::Cute);
		TestEqual("SetTone no-op silent", H.Changed, 0);
		H->PlaceCard(0, NAME_None);
		H.Changed = 0;
		H->PlaceCard(0, NAME_None);
		TestEqual("clear no-op silent", H.Changed, 0);
	}

	// Re-entrancy: listener advances Brief->Recon->Edit; only one trailing OnChanged, final phase Edit.
	{
		FHarness H(WithQuota(1));
		H->StartRunSeeded("cats", 4);
		H.OnPhaseHook = [&H](EDayPhase P)
		{
			if (P == EDayPhase::Recon) { H->EndRecon(); }
		};
		H.Phases.Reset();
		H.Changed = 0;
		H->BeginRecon();
		LAN_EQ("final phase Edit", H->GetPhase(), EDayPhase::Edit);
		TestTrue("saw Recon then Edit", H.Phases.Num() == 2
			&& H.Phases[0] == EDayPhase::Recon && H.Phases[1] == EDayPhase::Edit);
		TestEqual("one OnChanged after nested transition", H.Changed, 1);
	}
	return true;
}

// Local progress: each day starts saved; CONTINUE restores it; the ending and a missing file clear it.
LAN_RUN_TEST(FLanRunSave, "SaveContinue")
{
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Automation/LanSaveTest.txt");
	IFileManager::Get().Delete(*Path, false, true, true);
	ULanRunSubsystem::SaveFileOverride = Path;
	{
		FHarness H(FLanTables::MakeDefault());
		H->SetPersistForTest(true);
		TestFalse("no file: nothing to continue", H->HasSavedRun());
		H->StartRunSeeded(H->GetTables().Contracts[0].Id, 4242);
		TestTrue("day 1 saved", H->HasSavedRun());
		TestEqual("saved day", H->GetSavedDay(), 1);
		H->BeginRecon();
		H->EndRecon();
		// A second subsystem (a new session) loads what the first one saved.
		FHarness H2(FLanTables::MakeDefault());
		H2->SetPersistForTest(true);
		TestTrue("new session sees the save", H2->HasSavedRun());
		TestTrue("continue", H2->ContinueRun());
		TestEqual("day restored", H2->GetDayIndex(), 1);
		LAN_EQ("contract restored", H2->GetContractId(), H->GetContractId());
		LAN_EQ("starts at the brief", H2->GetPhase(), EDayPhase::Brief);
		// Leaving for the main menu keeps the save.
		H2->AbandonRun();
		TestTrue("save survives abandon", H2->HasSavedRun());
	}
	IFileManager::Get().Delete(*Path, false, true, true);
	ULanRunSubsystem::SaveFileOverride.Reset();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
