// Automation tests LiveAtNine.Broadcast.*  (run: Automation RunTests LiveAtNine.Broadcast)
// T54: the newscast cue selection is a pure function; no editor world needed.
#include "Misc/AutomationTest.h"
#include "Core/LanBroadcastCues.h"

#if WITH_DEV_AUTOMATION_TESTS

#define LAN_BC_TEST(Class, Path) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "LiveAtNine.Broadcast." Path, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool Class::RunTest(const FString& Parameters)

namespace
{
	TArray<FName> SpokenKeys(const FLanCueScript& S, const ELanStageSpeaker Who)
	{
		TArray<FName> Out;
		for (const FLanCue& C : S.Cues)
		{
			if (C.Kind == ELanCueKind::Speak && C.Speaker == Who) { Out.Add(C.Key); }
		}
		return Out;
	}

	bool Sorted(const FLanCueScript& S)
	{
		for (int32 i = 1; i < S.Cues.Num(); ++i)
		{
			if (S.Cues[i].At < S.Cues[i - 1].At) { return false; }
		}
		return true;
	}
}

LAN_BC_TEST(FLanBcPickNoRepeat, "PickNoRepeat")
{
	for (int32 Range : { 6, 12 })
	{
		TSet<int32> Seen;
		for (int32 Slot = 0; Slot < Range; ++Slot)
		{
			const int32 P = LanBroadcastCues::PickNoRepeat(1234, 3, 7, Range, Slot);
			TestTrue("in range", P >= 1 && P <= Range);
			Seen.Add(P);
		}
		TestEqual("every slot distinct", Seen.Num(), Range);
	}
	TestEqual("deterministic", LanBroadcastCues::PickNoRepeat(99, 2, 5, 12, 4), LanBroadcastCues::PickNoRepeat(99, 2, 5, 12, 4));
	TestEqual("range 1", LanBroadcastCues::PickNoRepeat(99, 2, 5, 1, 0), 1);
	return true;
}

LAN_BC_TEST(FLanBcOpen, "Open")
{
	const FLanCueScript S = LanBroadcastCues::Open(3, 6.f);
	TestEqual("duration", S.Duration, 6.f);
	TestTrue("first cut is the studio, no expert", S.Cues[0].Kind == ELanCueKind::CutStudio && !S.Cues[0].bFlag);
	const TArray<FName> Lines = SpokenKeys(S, ELanStageSpeaker::Anchor);
	TestEqual("one anchor line", Lines.Num(), 1);
	TestTrue("key for day 3", Lines.Num() == 1 && Lines[0] == FName(TEXT("studio.open.3")));
	TestTrue("day clamps low", SpokenKeys(LanBroadcastCues::Open(0, 6.f), ELanStageSpeaker::Anchor)[0] == FName(TEXT("studio.open.1")));
	TestTrue("day clamps high", SpokenKeys(LanBroadcastCues::Open(9, 6.f), ELanStageSpeaker::Anchor)[0] == FName(TEXT("studio.open.7")));
	TestTrue("sorted", Sorted(S));
	return true;
}

LAN_BC_TEST(FLanBcStreetIntro, "StreetIntro")
{
	const FLanCueScript S = LanBroadcastCues::StreetIntro(8.f);
	TestTrue("street cut without passer-by first", S.Cues[0].Kind == ELanCueKind::CutStreet && S.Cues[0].Index == -1);
	TestTrue("ends back on the city", S.Cues.Last().Kind == ELanCueKind::CutCity && S.Cues.Last().At == 8.f);
	TestEqual("no extra voice line (PresentIntro speaks it)", SpokenKeys(S, ELanStageSpeaker::Reporter).Num(), 0);
	return true;
}

LAN_BC_TEST(FLanBcBeats, "Beats")
{
	TestEqual("plain event: nothing", LanBroadcastCues::Beat(FName(TEXT("traffic")), 1, 1, 0, 7.f, 3.5f).Cues.Num(), 0);

	const FLanCueScript E = LanBroadcastCues::Beat(FName(TEXT("expert")), 42, 4, 0, 7.f, 3.5f);
	TestEqual("expert hold", E.Duration, 7.f);
	TestTrue("expert close-up", E.Cues[0].Kind == ELanCueKind::CutStudio && E.Cues[0].bFlag);
	const TArray<FName> ExpertLines = SpokenKeys(E, ELanStageSpeaker::Expert);
	TestEqual("one expert line", ExpertLines.Num(), 1);
	TestTrue("expert key shape", ExpertLines.Num() == 1 && ExpertLines[0].ToString().StartsWith(TEXT("expert.")) && ExpertLines[0].ToString().EndsWith(TEXT(".line")));
	TestTrue("expert returns to the city", E.Cues.Last().Kind == ELanCueKind::CutCity);
	TestTrue("expert deterministic", SpokenKeys(LanBroadcastCues::Beat(FName(TEXT("expert")), 42, 4, 0, 7.f, 3.5f), ELanStageSpeaker::Expert) == ExpertLines);

	const FLanCueScript C = LanBroadcastCues::Beat(FName(TEXT("crowd")), 42, 4, 0, 7.f, 3.5f);
	TestEqual("3 interviews", C.Duration, 10.5f);
	const TArray<FName> Asks = SpokenKeys(C, ELanStageSpeaker::Reporter);
	const TArray<FName> Answers = SpokenKeys(C, ELanStageSpeaker::Passerby);
	TestEqual("3 questions", Asks.Num(), 3);
	TestEqual("3 answers", Answers.Num(), 3);
	TestEqual("questions distinct", TSet<FName>(Asks).Num(), 3);
	TestEqual("answers distinct", TSet<FName>(Answers).Num(), 3);
	int32 Passersby = 0;
	for (const FLanCue& Cue : C.Cues) { if (Cue.Kind == ELanCueKind::CutStreet) { TestEqual("passer-by index", Cue.Index, Passersby++); } }
	TestEqual("3 street cuts", Passersby, 3);
	TestTrue("sorted", Sorted(C));
	TestTrue("crowd returns to the city", C.Cues.Last().Kind == ELanCueKind::CutCity);

	// A second crowd beat in the same broadcast never repeats the first one's picks.
	const FLanCueScript C2 = LanBroadcastCues::Beat(FName(TEXT("crowd")), 42, 4, 1, 7.f, 3.5f);
	for (const FName& K : SpokenKeys(C2, ELanStageSpeaker::Reporter)) { TestFalse("no repeated question", Asks.Contains(K)); }
	for (const FName& K : SpokenKeys(C2, ELanStageSpeaker::Passerby)) { TestFalse("no repeated answer", Answers.Contains(K)); }
	return true;
}

LAN_BC_TEST(FLanBcOutro, "Outro")
{
	TestEqual("empty -> none", LanBroadcastCues::HighestIntensityIndex({}), (int32)INDEX_NONE);
	TestEqual("highest wins", LanBroadcastCues::HighestIntensityIndex({ 2, 5, 3 }), 1);
	TestEqual("tie: last played", LanBroadcastCues::HighestIntensityIndex({ 4, 2, 4 }), 2);

	const FLanCueScript S = LanBroadcastCues::Outro(7, 2, FName(TEXT("rain")), 9.f);
	TestEqual("duration", S.Duration, 9.f);
	TestTrue("studio, no expert", S.Cues[0].Kind == ELanCueKind::CutStudio && !S.Cues[0].bFlag);
	const TArray<FName> Lines = SpokenKeys(S, ELanStageSpeaker::Anchor);
	TestEqual("two anchor lines", Lines.Num(), 2);
	TestTrue("sign-off first", Lines.Num() == 2 && Lines[0].ToString().StartsWith(TEXT("studio.outro.")));
	TestTrue("joke second", Lines.Num() == 2 && Lines[1] == FName(TEXT("event.rain.outro")));
	TestEqual("no id: sign-off only", SpokenKeys(LanBroadcastCues::Outro(7, 2, NAME_None, 9.f), ELanStageSpeaker::Anchor).Num(), 1);
	TestTrue("sorted", Sorted(S));
	return true;
}

#endif
