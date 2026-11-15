// Automation tests LiveAtNine.Rating.*  (run: Automation RunTests LiveAtNine.Rating)
// Every expected number is computed by hand in the comments, from FLanTables::MakeDefault():
//   Normalizer 26, weights F 0.40 / S 0.30 / T 0.30, Fear >= 60 and Trust <= 30 modifiers,
//   affinity (Fear, Cute, Outrage, Humor): Families (0.2, 1.5, 0.5, 1.2), Skeptics (0.5, 0.8, 0.6, 1.0), Thrill (1.5, 0.4, 1.3, 1.0)
//   events used (I = intensity, T = truth, tags): rain 1/3 weather, traffic 1/3 crowd, cat 1/2 cat, blackout 2/2 tech,
//   flood 2/3 weather, hurricane 4/1 weather, fishrain 4/0 weather+animal, zoompop 2/1 product, ufo 5/0 tech.
#include "Misc/AutomationTest.h"
#include "Core/RatingCalculator.h"

#if WITH_DEV_AUTOMATION_TESTS

#define LAN_RATING_TEST(Class, Path) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "LiveAtNine.Rating." Path, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool Class::RunTest(const FString& Parameters)

namespace
{
	constexpr float Tol = 0.001f;

	FBroadcastInput MakeInput(FName A, ETone TA, FName B = NAME_None, ETone TB = ETone::Fear, FName C = NAME_None, ETone TC = ETone::Fear)
	{
		FBroadcastInput In;
		const FName Ids[3] = { A, B, C };
		const ETone Tones[3] = { TA, TB, TC };
		for (int32 i = 0; i < 3; ++i)
		{
			In.Beats[i].EventId = Ids[i];
			In.Beats[i].Tone = Tones[i];
		}
		In.Seed = 1;
		return In;
	}

	FLanTables NoNoise()
	{
		FLanTables T = FLanTables::MakeDefault();
		T.NoiseMax = 0.f;
		return T;
	}
}

// (1) One beat: hurricane (I4, T1, weather) + Cute, slots 2/3 empty, default stats, no cat history.
//   Families: 4 * 1.5 = 6.0            -> 100*6/26    = 23.0769
//   Skeptics: 4 * 0.8 * (0.4+0.2*1) = 1.92 -> 100*1.92/26 = 7.3846
//   Thrill:   4 * 0.4 = 1.6            -> 100*1.6/26  = 6.1538
//   Rating = 0.4*23.0769 + 0.3*7.3846 + 0.3*6.1538 = 345.6/26 = 13.2923 ; BeatRating[0] = same, others 0
LAN_RATING_TEST(FLanRatingOneBeat, "OneBeat")
{
	const FBroadcastResult R = URatingCalculator::Preview(MakeInput("hurricane", ETone::Cute), FLanTables::MakeDefault());
	TestEqual("Families", R.SegmentRating[LanSegment::Families], 600.f / 26.f, Tol);
	TestEqual("Skeptics", R.SegmentRating[LanSegment::Skeptics], 192.f / 26.f, Tol);
	TestEqual("Thrill", R.SegmentRating[LanSegment::Thrill], 160.f / 26.f, Tol);
	TestEqual("Rating", R.Rating, 345.6f / 26.f, Tol);
	TestEqual("Beat0", R.BeatRating[0], 345.6f / 26.f, Tol);
	TestEqual("Beat1", R.BeatRating[1], 0.f, Tol);
	TestFalse("bPassedQuota is left to the run state", R.bPassedQuota);
	return true;
}

// (2) Escalation 1.25 / equal 1.0 / descending 0.8. Families segment, all Cute (aff 1.5), no shared tags, no truth factor.
//   up   : rain(1) blackout(2) hurricane(4): 1*1.5 + 2*1.5*1.25 + 4*1.5*1.25 = 1.5+3.75+7.5 = 12.75 -> 1275/26 = 49.0385
//   equal: rain(1) traffic(1) cat(1)       : 1.5 * 3 = 4.5                                  -> 450/26  = 17.3077
//   down : hurricane(4) blackout(2) traffic(1): 6 + 2*1.5*0.8 + 1*1.5*0.8 = 6+2.4+1.2 = 9.6 -> 960/26  = 36.9231
LAN_RATING_TEST(FLanRatingCombo, "Combo")
{
	const FLanTables T = FLanTables::MakeDefault();
	const FBroadcastResult Up = URatingCalculator::Preview(MakeInput("rain", ETone::Cute, "blackout", ETone::Cute, "hurricane", ETone::Cute), T);
	const FBroadcastResult Eq = URatingCalculator::Preview(MakeInput("rain", ETone::Cute, "traffic", ETone::Cute, "cat", ETone::Cute), T);
	const FBroadcastResult Down = URatingCalculator::Preview(MakeInput("hurricane", ETone::Cute, "blackout", ETone::Cute, "traffic", ETone::Cute), T);
	TestEqual("Up", Up.SegmentRating[LanSegment::Families], 1275.f / 26.f, Tol);
	TestEqual("Equal", Eq.SegmentRating[LanSegment::Families], 450.f / 26.f, Tol);
	TestEqual("Down", Down.SegmentRating[LanSegment::Families], 960.f / 26.f, Tol);
	return true;
}

// (3) Repeat of the same EventId: 0.5 for the 2nd and 3rd copy (wins over the 0.85 shared-tag rule).
//   rain x3 Cute, Families: 1.5 * (1 + 0.5 + 0.5) = 3.0 -> 300/26 = 11.5385  (combo equal = 1.0)
LAN_RATING_TEST(FLanRatingRepeat, "Repeat")
{
	const FBroadcastResult R = URatingCalculator::Preview(MakeInput("rain", ETone::Cute, "rain", ETone::Cute, "rain", ETone::Cute), FLanTables::MakeDefault());
	TestEqual("Families", R.SegmentRating[LanSegment::Families], 300.f / 26.f, Tol);
	return true;
}

// (4) Shared tag with the previous beat: 0.85. rain(1, weather) flood(2, weather) traffic(1, crowd), all Cute, Families:
//   beat1 1.5 ; beat2 2*1.5*1.25(up)*0.85(weather) = 3.1875 ; beat3 1*1.5*0.8(down)*1.0(crowd vs weather) = 1.2
//   total 5.8875 -> 588.75/26 = 22.6442
LAN_RATING_TEST(FLanRatingSharedTag, "SharedTag")
{
	const FBroadcastResult R = URatingCalculator::Preview(MakeInput("rain", ETone::Cute, "flood", ETone::Cute, "traffic", ETone::Cute), FLanTables::MakeDefault());
	TestEqual("Families", R.SegmentRating[LanSegment::Families], 588.75f / 26.f, Tol);
	return true;
}

// (5) Cat decay: I *= max(0.5, 0.85^CatBeatsSoFar). cat(1) + Cute, Families (1.5):
//   CatBeatsSoFar 0 : 1.0    * 1.5 = 1.5      -> 150/26    = 5.7692
//   CatBeatsSoFar 2 : 0.7225 * 1.5 = 1.08375  -> 108.375/26 = 4.1683
//   CatBeatsSoFar 10: 0.85^10 = 0.197 < 0.5 -> floor 0.5 * 1.5 = 0.75 -> 75/26 = 2.8846
LAN_RATING_TEST(FLanRatingCatDecay, "CatDecay")
{
	const FLanTables T = FLanTables::MakeDefault();
	FBroadcastInput In = MakeInput("cat", ETone::Cute);
	TestEqual("none", URatingCalculator::Preview(In, T).SegmentRating[LanSegment::Families], 150.f / 26.f, Tol);
	In.CatBeatsSoFar = 2;
	TestEqual("two", URatingCalculator::Preview(In, T).SegmentRating[LanSegment::Families], 108.375f / 26.f, Tol);
	In.CatBeatsSoFar = 10;
	TestEqual("floor", URatingCalculator::Preview(In, T).SegmentRating[LanSegment::Families], 75.f / 26.f, Tol);
	return true;
}

// (6) Skeptics truth factor 0.4 + 0.2*T, only for Skeptics. Humor (Skeptics 1.0, Families 1.2):
//   rain (I1, T3): factor 1.0 -> Skeptics 1*1.0*1.0 = 1.0 -> 100/26 = 3.8462
//   fishrain (I4, T0): factor 0.4 -> Skeptics 4*1.0*0.4 = 1.6 -> 160/26 = 6.1538 ; Families unaffected 4*1.2 = 4.8 -> 480/26 = 18.4615
LAN_RATING_TEST(FLanRatingTruth, "TruthFactor")
{
	const FLanTables T = FLanTables::MakeDefault();
	const FBroadcastResult Rain = URatingCalculator::Preview(MakeInput("rain", ETone::Humor), T);
	const FBroadcastResult Fish = URatingCalculator::Preview(MakeInput("fishrain", ETone::Humor), T);
	TestEqual("Skeptics truth 3", Rain.SegmentRating[LanSegment::Skeptics], 100.f / 26.f, Tol);
	TestEqual("Skeptics truth 0", Fish.SegmentRating[LanSegment::Skeptics], 160.f / 26.f, Tol);
	TestEqual("Families ignores truth", Fish.SegmentRating[LanSegment::Families], 480.f / 26.f, Tol);
	return true;
}

// (7) Clamp 0..100. Normalizer 1 makes every segment raw score >= 100 -> all clamp to 100, Rating = (0.4+0.3+0.3)*100 = 100.
//   No beats -> everything 0.
LAN_RATING_TEST(FLanRatingClamp, "Clamp")
{
	FLanTables T = NoNoise();
	T.Normalizer = 1.f;
	const FBroadcastResult Hi = URatingCalculator::Preview(MakeInput("ufo", ETone::Fear, "hurricane", ETone::Fear, "flying", ETone::Fear), T);
	TestEqual("Rating high", Hi.Rating, 100.f, Tol);
	for (int32 s = 0; s < LanConst::NumSegments; ++s)
	{
		TestEqual("Segment high", Hi.SegmentRating[s], 100.f, Tol);
	}
	const FBroadcastResult Lo = URatingCalculator::Preview(FBroadcastInput(), FLanTables::MakeDefault());
	TestEqual("Rating empty", Lo.Rating, 0.f, Tol);
	return true;
}

// (8) Determinism: same Seed -> identical result; different Seeds -> not all identical; noise stays within +-8 % of 13.2923.
LAN_RATING_TEST(FLanRatingDeterminism, "Determinism")
{
	const FLanTables T = FLanTables::MakeDefault();
	FBroadcastInput In = MakeInput("hurricane", ETone::Cute);
	In.Seed = 12345;
	const FBroadcastResult A = URatingCalculator::Evaluate(In, T);
	const FBroadcastResult B = URatingCalculator::Evaluate(In, T);
	TestEqual("same seed rating", A.Rating, B.Rating, 0.f);
	TestEqual("same seed segment", A.SegmentRating[0], B.SegmentRating[0], 0.f);

	const float Base = 345.6f / 26.f;
	TSet<int32> Distinct;
	for (int32 Seed = 1; Seed <= 8; ++Seed)
	{
		In.Seed = Seed;
		const float Rating = URatingCalculator::Evaluate(In, T).Rating;
		Distinct.Add(FMath::RoundToInt(Rating * 10000.f));
		TestTrue("within noise range", Rating >= Base * 0.92f - Tol && Rating <= Base * 1.08f + Tol);
	}
	TestTrue("different seeds give different ratings", Distinct.Num() > 1);
	return true;
}

// (9) Preview == Evaluate when noise is 0 (and Preview ignores the seed / noise of the tables).
LAN_RATING_TEST(FLanRatingPreview, "PreviewEqualsEvaluate")
{
	const FBroadcastInput In = MakeInput("hurricane", ETone::Cute, "flood", ETone::Fear, "zoompop", ETone::Humor);
	const FBroadcastResult E = URatingCalculator::Evaluate(In, NoNoise());
	const FBroadcastResult P = URatingCalculator::Preview(In, NoNoise());
	TestEqual("Rating", E.Rating, P.Rating, 0.f);
	for (int32 s = 0; s < LanConst::NumSegments; ++s) { TestEqual("Segment", E.SegmentRating[s], P.SegmentRating[s], 0.f); }
	for (int32 i = 0; i < LanConst::NumBeats; ++i) { TestEqual("Beat", E.BeatRating[i], P.BeatRating[i], 0.f); }
	TestEqual("Delta Fear", E.Delta.Fear, P.Delta.Fear, 0.f);
	// noisy tables: Preview still equals the noise-free Evaluate
	const FBroadcastResult PNoisy = URatingCalculator::Preview(In, FLanTables::MakeDefault());
	TestEqual("Preview ignores noise", PNoisy.Rating, E.Rating, 0.f);
	return true;
}

// (10) Stat deltas. Beats hurricane(4, T1) Fear, blackout(2, T2) Outrage, rain(1, T3) Cute, Stats Fear 20 Trust 70:
//   Fear  = (4*1.5 + 2*1.0 + 1*0.2) * 0.8 = 8.2*0.8 = 6.56   (combo/repeat do not enter the stat maths)
//   Trust = (avg(1,2,3)=2 - 1.5) * 4 = 2.0 ; Catness = 0 ; Buzz = 0
//   Fear clamp: with Fear already 99, delta = 100 - 99 = 1.0
LAN_RATING_TEST(FLanRatingFearDelta, "FearDelta")
{
	const FLanTables T = NoNoise();
	FBroadcastInput In = MakeInput("hurricane", ETone::Fear, "blackout", ETone::Outrage, "rain", ETone::Cute);
	const FBroadcastResult R = URatingCalculator::Evaluate(In, T);
	TestEqual("Fear", R.Delta.Fear, 6.56f, Tol);
	TestEqual("Trust", R.Delta.Trust, 2.0f, Tol);
	TestEqual("Catness", R.Delta.Catness, 0.f, Tol);
	TestEqual("Buzz", R.Delta.Buzz, 0.f, Tol);
	In.Stats.Fear = 99.f;
	TestEqual("Fear clamped to 100", URatingCalculator::Evaluate(In, T).Delta.Fear, 1.0f, Tol);
	return true;
}

// (11) Catness and Buzz deltas.
//   cat(1) + Cute, CatBeatsSoFar 0: 3*1 + 8 = 11.
//   zoompop (I2, T1) + Humor alone: F 2*1.2 = 2.4 ; S 2*1.0*(0.4+0.2) = 1.2 ; T 2*1.0 = 2.0
//     Rating = (0.4*2.4 + 0.3*1.2 + 0.3*2.0) * 100/26 = 1.92*100/26 = 7.3846 ; Buzz = 12 * 7.3846/50 = 1.7723
LAN_RATING_TEST(FLanRatingCatBuzzDelta, "CatnessBuzzDelta")
{
	const FLanTables T = NoNoise();
	TestEqual("Catness", URatingCalculator::Evaluate(MakeInput("cat", ETone::Cute), T).Delta.Catness, 11.f, Tol);
	const FBroadcastResult Z = URatingCalculator::Evaluate(MakeInput("zoompop", ETone::Humor), T);
	TestEqual("Zoompop rating", Z.Rating, 192.f / 26.f, Tol);
	TestEqual("Buzz", Z.Delta.Buzz, 12.f * (192.f / 26.f) / 50.f, Tol);
	return true;
}

// (12) City modifier Fear >= 60: weights F 0.30 / S 0.30 / T 0.40. hurricane + Cute (case 1 raw scores 6.0, 1.92, 1.6):
//   Rating = (0.3*6.0 + 0.3*1.92 + 0.4*1.6) * 100/26 = 3.016*100/26 = 11.6
//   Trust <= 30 : weights F 0.40 / S 0.20 / T 0.40 -> (2.4 + 0.384 + 0.64) = 3.424 -> 13.1692
LAN_RATING_TEST(FLanRatingCityModifiers, "CityModifiers")
{
	const FLanTables T = FLanTables::MakeDefault();
	FBroadcastInput In = MakeInput("hurricane", ETone::Cute);
	In.Stats.Fear = 60.f;
	TestEqual("Fear high", URatingCalculator::Preview(In, T).Rating, 301.6f / 26.f, Tol);
	In.Stats.Fear = 20.f;
	In.Stats.Trust = 30.f;
	TestEqual("Trust low", URatingCalculator::Preview(In, T).Rating, 342.4f / 26.f, Tol);
	return true;
}

// (13) CSV loader: a minimal set of tables parses and validates; missing Tuning keys are reported.
LAN_RATING_TEST(FLanRatingCsvLoad, "CsvLoad")
{
	const FString Events = TEXT("Id,Name,Intensity,Truth,Tags,Pattern,Mesh,Count,Radius,Speed,Duration,ShakeAmount,District,Sfx,bGrounded,FactLine,AnchorLine,Icon\n"
		"cat,event.cat.name,1,2,\"(cat)\",Pop,mesh.cat,1,0,1,6,0,Suburb,sfx.meow,true,event.cat.fact,event.cat.anchor,\n");
	const FString Tones = TEXT("Name,Tone,DisplayName,UnlockDay,ColorHex,FearGain\n"
		"fear,Fear,tone.fear.name,1,#FF5A3C,1.5\ncute,Cute,tone.cute.name,1,#FF8FB8,0.2\n"
		"outrage,Outrage,tone.outrage.name,3,#FF7A45,1.0\nhumor,Humor,tone.humor.name,2,#FFF27A,0.2\n");
	const FString Segments = TEXT("Name,Index,DisplayName,Weight,AffFear,AffCute,AffOutrage,AffHumor,bTruthFactor\n"
		"families,0,segment.families.name,0.4,0.2,1.5,0.5,1.2,false\nskeptics,1,segment.skeptics.name,0.3,0.5,0.8,0.6,1.0,true\n"
		"thrill,2,segment.thrill.name,0.3,1.5,0.4,1.3,1.0,false\n");
	const FString Days = TEXT("Name,Day,Story,Quota,Brief,Complication,ComplicationKind,NewCards\nday1,1,day.1.story,30,day.1.brief,,none,\"(rain,cat)\"\n");
	const FString Tuning = TEXT("Name,Value\nNormalizer,26\n");

	FLanTables T;
	TArray<FString> Errors;
	TestFalse("incomplete tuning is rejected", T.LoadFromCsvStrings(Events, Tones, Segments, Days, Tuning, &Errors));
	TestTrue("missing keys reported", Errors.Num() > 20);
	TestEqual("Normalizer loaded", T.Normalizer, 26.f, 0.f);
	TestEqual("Event Id from row name", T.Events.FindRef("cat").Id.ToString(), FString(TEXT("cat")));
	TestTrue("Tags parsed", T.Events.FindRef("cat").Tags.Contains("cat"));
	TestTrue("bGrounded parsed", T.Events.FindRef("cat").bGrounded);
	TestEqual("Tone unlock", T.Tones[(int32)ETone::Outrage].UnlockDay, 3);
	TestTrue("Truth flag", T.Segments[LanSegment::Skeptics].bTruthFactor);
	TestEqual("NewCards", T.Days[0].NewCards.Num(), 2);
	return true;
}

// (Debrief reasons) rain + Fear, hurricane + Cute, ufo + Humor.
//   Families affinity (Fear 0.2, Cute 1.5, Humor 1.2): best Cute, worst Fear.
//   Skeptics (Fear 0.5, Cute 0.8, Humor 1.0): best Humor, worst Fear.
//   Thrill (Fear 1.5, Cute 0.4, Humor 1.0): best Fear, worst Cute.
//   Truths 3, 1, 0 -> average 1.333 < neutral 1.5 -> bSpun. An empty broadcast knows no tones.
LAN_RATING_TEST(FLanRatingWhy, "WhyTones")
{
	const FBroadcastResult R = URatingCalculator::Preview(MakeInput("rain", ETone::Fear, "hurricane", ETone::Cute, "ufo", ETone::Humor), FLanTables::MakeDefault());
	TestTrue("known", R.bToneKnown[LanSegment::Families] && R.bToneKnown[LanSegment::Skeptics] && R.bToneKnown[LanSegment::Thrill]);
	TestTrue("Families best Cute", R.BestTone[LanSegment::Families] == ETone::Cute);
	TestTrue("Families worst Fear", R.WorstTone[LanSegment::Families] == ETone::Fear);
	TestTrue("Skeptics best Humor", R.BestTone[LanSegment::Skeptics] == ETone::Humor);
	TestTrue("Skeptics worst Fear", R.WorstTone[LanSegment::Skeptics] == ETone::Fear);
	TestTrue("Thrill best Fear", R.BestTone[LanSegment::Thrill] == ETone::Fear);
	TestTrue("Thrill worst Cute", R.WorstTone[LanSegment::Thrill] == ETone::Cute);
	TestTrue("spun", R.bSpun);
	const FBroadcastResult Empty = URatingCalculator::Preview(FBroadcastInput(), FLanTables::MakeDefault());
	TestFalse("nothing aired: no tone known", Empty.bToneKnown[LanSegment::Families]);
	TestFalse("nothing aired: not spun", Empty.bSpun);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
