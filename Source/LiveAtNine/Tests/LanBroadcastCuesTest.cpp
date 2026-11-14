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

// Voice-length aware pacing: no spoken line is cut by the next cue, defaults keep the old numbers.
LAN_BC_TEST(FLanBcVoiceLen, "VoiceLen")
{
	// Fake clips: questions 6 s, answers 9 s, expert 12 s, everything else 5 s (studio open / intro / outro lines).
	const FLanVoiceLen Fake = [](const FName K)
	{
		const FString S = K.ToString();
		if (S.StartsWith(TEXT("reporter.ask."))) { return 6.f; }
		if (S.StartsWith(TEXT("street."))) { return 9.f; }
		if (S.StartsWith(TEXT("expert."))) { return 12.f; }
		return 5.f;
	};
	constexpr float Tol = 0.001f;

	// Defaults (no VoiceLen) reproduce the old numbers.
	TestEqual("default open", LanBroadcastCues::Open(3, 6.f).Duration, 6.f);
	TestEqual("default intro", LanBroadcastCues::StreetIntro(8.f).Duration, 8.f);
	TestEqual("default expert", LanBroadcastCues::Beat(FName(TEXT("expert")), 42, 4, 0, 7.f, 3.5f).Duration, 7.f);
	TestEqual("default crowd", LanBroadcastCues::Beat(FName(TEXT("crowd")), 42, 4, 0, 7.f, 3.5f).Duration, 10.5f);
	TestEqual("default outro", LanBroadcastCues::Outro(7, 2, FName(TEXT("rain")), 9.f).Duration, 9.f);
	TestEqual("empty VoiceLen = default", LanBroadcastCues::Beat(FName(TEXT("crowd")), 42, 4, 0, 7.f, 3.5f, FLanVoiceLen()).Duration, 10.5f);

	// Expert: max(hold, len + 0.5).
	const FLanCueScript E = LanBroadcastCues::Beat(FName(TEXT("expert")), 42, 4, 0, 7.f, 3.5f, Fake);
	TestNearlyEqual("expert = len + 0.5", E.Duration, 12.5f, Tol);
	TestNearlyEqual("expert caption", E.Cues[2].Seconds, 12.5f, Tol);
	TestEqual("short clip keeps the hold", LanBroadcastCues::Beat(FName(TEXT("expert")), 42, 4, 0, 7.f, 3.5f, [](FName) { return 2.f; }).Duration, 7.f);
	TestEqual("missing clip (0 s) keeps the hold", LanBroadcastCues::Beat(FName(TEXT("expert")), 42, 4, 0, 7.f, 3.5f, [](FName) { return 0.f; }).Duration, 7.f);

	// Crowd: per passer-by (6 + 0.3) + (9 + 0.4) = 15.7, three of them.
	const FLanCueScript C = LanBroadcastCues::Beat(FName(TEXT("crowd")), 42, 4, 0, 7.f, 3.5f, Fake);
	TestNearlyEqual("crowd total is the sum", C.Duration, 3.f * (6.3f + 9.4f), Tol);
	TestTrue("crowd sorted", Sorted(C));
	float PrevEnd = 0.f;
	int32 Spoken = 0;
	for (const FLanCue& Cue : C.Cues)
	{
		if (Cue.Kind != ELanCueKind::Speak) { continue; }
		++Spoken;
		TestTrue("line starts after the previous one ended", Cue.At >= PrevEnd - Tol);
		TestTrue("caption long enough for the clip", Cue.Seconds >= Fake(Cue.Key));
		PrevEnd = Cue.At + Cue.Seconds;
	}
	TestEqual("6 spoken lines", Spoken, 6);
	TestNearlyEqual("last line ends at the cut back", PrevEnd, C.Duration, Tol);
	TestNearlyEqual("final cut at duration", C.Cues.Last().At, C.Duration, Tol);
	// Speaker switches: reporter at the start of each interview, passer-by right when the question slot ends.
	int32 Interview = 0;
	for (const FLanCue& Cue : C.Cues)
	{
		if (Cue.Kind == ELanCueKind::SetSpeaker && Cue.Speaker == ELanStageSpeaker::Reporter) { TestNearlyEqual("reporter turn", Cue.At, Interview * 15.7f, Tol); ++Interview; }
		if (Cue.Kind == ELanCueKind::SetSpeaker && Cue.Speaker == ELanStageSpeaker::Passerby) { TestNearlyEqual("passer-by turn", Cue.At, (Interview - 1) * 15.7f + 6.3f, Tol); }
	}
	TestEqual("3 reporter turns", Interview, 3);

	// Studio open, street intro, outro.
	TestNearlyEqual("open short clip keeps the minimum", LanBroadcastCues::Open(3, 6.f, Fake).Duration, 6.f, Tol);
	TestNearlyEqual("open long clip", LanBroadcastCues::Open(3, 4.f, Fake).Duration, 5.4f, Tol);
	TestNearlyEqual("intro long clip", LanBroadcastCues::StreetIntro(4.f, 2, Fake).Duration, 5.4f, Tol);
	TestEqual("intro without day keeps seconds", LanBroadcastCues::StreetIntro(4.f, 0, Fake).Duration, 4.f);
	const FLanCueScript O = LanBroadcastCues::Outro(7, 2, FName(TEXT("rain")), 9.f, Fake); // halves 4.5 -> 5.4 each
	TestNearlyEqual("outro = two full lines", O.Duration, 10.8f, Tol);
	TestTrue("outro sorted", Sorted(O));
	TestNearlyEqual("joke starts after the sign-off", O.Cues[3].At, 5.4f, Tol);
	TestNearlyEqual("sign-off only", LanBroadcastCues::Outro(7, 2, NAME_None, 9.f, Fake).Duration, 9.f, Tol);
	return true;
}

#endif
