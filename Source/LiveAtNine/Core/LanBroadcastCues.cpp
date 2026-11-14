#include "Core/LanBroadcastCues.h"

#include "Math/RandomStream.h"

namespace
{
	FLanCue Make(const float At, const ELanCueKind Kind)
	{
		FLanCue C;
		C.At = At;
		C.Kind = Kind;
		return C;
	}

	FLanCue Speaker(const float At, const ELanStageSpeaker Who, const bool bTalking)
	{
		FLanCue C = Make(At, ELanCueKind::SetSpeaker);
		C.Speaker = Who;
		C.bFlag = bTalking;
		return C;
	}

	FLanCue Speak(const float At, const FName Key, const ELanStageSpeaker Who, const float Seconds)
	{
		FLanCue C = Make(At, ELanCueKind::Speak);
		C.Key = Key;
		C.Speaker = Who;
		C.Seconds = Seconds;
		return C;
	}

	FLanCue Street(const float At, const int32 Passerby)
	{
		FLanCue C = Make(At, ELanCueKind::CutStreet);
		C.Index = Passerby;
		return C;
	}

	FLanCue Studio(const float At, const bool bExpert)
	{
		FLanCue C = Make(At, ELanCueKind::CutStudio);
		C.bFlag = bExpert;
		return C;
	}

	FName Key(const TCHAR* Prefix, const int32 N, const TCHAR* Suffix = TEXT(""))
	{
		return FName(*FString::Printf(TEXT("%s%d%s"), Prefix, N, Suffix));
	}

	enum : int32 { SaltExpert = 11, SaltAsk = 23, SaltStreet = 37, SaltOutro = 53 };

	/** Configured seconds are the minimum; a known clip length (> 0) plus Pad stretches the slot. No clip -> configured seconds. */
	float Fit(const float Configured, const FLanVoiceLen& VoiceLen, const FName Line, const float Pad)
	{
		const float Len = VoiceLen ? VoiceLen(Line) : 0.f;
		return Len > 0.f ? FMath::Max(Configured, Len + Pad) : Configured;
	}
}

bool LanBroadcastCues::IsExpertBeat(const FName EventId) { return EventId == FName(TEXT("expert")); }
bool LanBroadcastCues::IsCrowdBeat(const FName EventId) { return EventId == FName(TEXT("crowd")); }

int32 LanBroadcastCues::PickNoRepeat(const int32 Seed, const int32 Day, const int32 Salt, const int32 Range, const int32 Slot)
{
	if (Range <= 1) { return 1; }
	TArray<int32> Order;
	for (int32 i = 1; i <= Range; ++i) { Order.Add(i); }
	FRandomStream Rng(static_cast<int32>(HashCombineFast(HashCombineFast(static_cast<uint32>(Seed), static_cast<uint32>(Day)), static_cast<uint32>(Salt))));
	for (int32 i = Range - 1; i > 0; --i) { Order.Swap(i, Rng.RandRange(0, i)); }
	return Order[((Slot % Range) + Range) % Range];
}

FLanCueScript LanBroadcastCues::Open(const int32 Day, const float Seconds, const FLanVoiceLen& VoiceLen)
{
	FLanCueScript S;
	const FName Line = Key(TEXT("studio.open."), FMath::Clamp(Day, 1, 7));
	const float Len = Fit(Seconds, VoiceLen, Line, LineAir);
	S.Cues.Add(Studio(0.f, false));
	S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Anchor, true));
	S.Cues.Add(Speak(0.f, Line, ELanStageSpeaker::Anchor, Len));
	S.Cues.Add(Speaker(Len, ELanStageSpeaker::None, false));
	S.Duration = Len;
	return S;
}

FLanCueScript LanBroadcastCues::StreetIntro(const float Seconds, const int32 Day, const FLanVoiceLen& VoiceLen)
{
	FLanCueScript S;
	const float Len = Day > 0 ? Fit(Seconds, VoiceLen, Key(TEXT("reporter."), FMath::Clamp(Day, 1, 7), TEXT(".intro")), LineAir) : Seconds;
	S.Cues.Add(Street(0.f, -1));
	S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Reporter, true));
	S.Cues.Add(Speaker(Len, ELanStageSpeaker::None, false));
	S.Cues.Add(Make(Len, ELanCueKind::CutCity));
	S.Duration = Len;
	return S;
}

FLanCueScript LanBroadcastCues::Beat(const FName EventId, const int32 Seed, const int32 Day, const int32 Ordinal,
	const float ExpertHoldSeconds, const float InterviewSeconds, const FLanVoiceLen& VoiceLen)
{
	FLanCueScript S;
	if (IsExpertBeat(EventId))
	{
		const int32 K = PickNoRepeat(Seed, Day, SaltExpert, 6, Ordinal);
		const FName Line = Key(TEXT("expert."), K, TEXT(".line"));
		const float Len = Fit(ExpertHoldSeconds, VoiceLen, Line, ExpertAir);
		S.Cues.Add(Studio(0.f, true));
		S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Expert, true));
		S.Cues.Add(Speak(0.f, Line, ELanStageSpeaker::Expert, Len));
		S.Duration = Len;
	}
	else if (IsCrowdBeat(EventId))
	{
		const float Half = InterviewSeconds * 0.5f;
		float T = 0.f;
		for (int32 i = 0; i < 3; ++i)
		{
			const int32 Slot = Ordinal * 3 + i;
			const FName Ask = Key(TEXT("reporter.ask."), PickNoRepeat(Seed, Day, SaltAsk, 6, Slot));
			const FName Answer = Key(TEXT("street."), PickNoRepeat(Seed, Day, SaltStreet, 12, Slot));
			const float AskLen = Fit(Half, VoiceLen, Ask, AnswerGap);   // question plays fully, short gap, then the answer
			const float AnswerLen = Fit(Half, VoiceLen, Answer, LineAir); // answer plays fully, air before the next shot
			S.Cues.Add(Street(T, i));
			S.Cues.Add(Speaker(T, ELanStageSpeaker::Reporter, true));
			S.Cues.Add(Speak(T, Ask, ELanStageSpeaker::Reporter, AskLen));
			S.Cues.Add(Speaker(T + AskLen, ELanStageSpeaker::Passerby, true));
			S.Cues.Add(Speak(T + AskLen, Answer, ELanStageSpeaker::Passerby, AnswerLen));
			T += AskLen + AnswerLen;
		}
		S.Duration = T;
	}
	else
	{
		return S;
	}
	S.Cues.Add(Speaker(S.Duration, ELanStageSpeaker::None, false));
	S.Cues.Add(Make(S.Duration, ELanCueKind::CutCity));
	return S;
}

int32 LanBroadcastCues::HighestIntensityIndex(const TArray<int32>& Intensities)
{
	int32 Best = INDEX_NONE;
	for (int32 i = 0; i < Intensities.Num(); ++i)
	{
		if (Best == INDEX_NONE || Intensities[i] >= Intensities[Best]) { Best = i; }
	}
	return Best;
}

FLanCueScript LanBroadcastCues::Outro(const int32 Seed, const int32 Day, const FName HighestEventId, const float Seconds, const FLanVoiceLen& VoiceLen)
{
	FLanCueScript S;
	const bool bJoke = !HighestEventId.IsNone();
	const float Half = bJoke ? Seconds * 0.5f : Seconds;
	const FName SignOff = Key(TEXT("studio.outro."), PickNoRepeat(Seed, Day, SaltOutro, 6, 0));
	const float SignOffLen = Fit(Half, VoiceLen, SignOff, LineAir);
	float End = SignOffLen;
	S.Cues.Add(Studio(0.f, false));
	S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Anchor, true));
	S.Cues.Add(Speak(0.f, SignOff, ELanStageSpeaker::Anchor, SignOffLen));
	if (bJoke)
	{
		const FName Joke(*FString::Printf(TEXT("event.%s.outro"), *HighestEventId.ToString()));
		const float JokeLen = Fit(Half, VoiceLen, Joke, LineAir);
		S.Cues.Add(Speak(SignOffLen, Joke, ELanStageSpeaker::Anchor, JokeLen));
		End += JokeLen;
	}
	S.Cues.Add(Speaker(End, ELanStageSpeaker::None, false));
	S.Duration = End;
	return S;
}
