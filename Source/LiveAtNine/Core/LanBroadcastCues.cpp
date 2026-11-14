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

FLanCueScript LanBroadcastCues::Open(const int32 Day, const float Seconds)
{
	FLanCueScript S;
	S.Cues.Add(Studio(0.f, false));
	S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Anchor, true));
	S.Cues.Add(Speak(0.f, Key(TEXT("studio.open."), FMath::Clamp(Day, 1, 7)), ELanStageSpeaker::Anchor, Seconds));
	S.Cues.Add(Speaker(Seconds, ELanStageSpeaker::None, false));
	S.Duration = Seconds;
	return S;
}

FLanCueScript LanBroadcastCues::StreetIntro(const float Seconds)
{
	FLanCueScript S;
	S.Cues.Add(Street(0.f, -1));
	S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Reporter, true));
	S.Cues.Add(Speaker(Seconds, ELanStageSpeaker::None, false));
	S.Cues.Add(Make(Seconds, ELanCueKind::CutCity));
	S.Duration = Seconds;
	return S;
}

FLanCueScript LanBroadcastCues::Beat(const FName EventId, const int32 Seed, const int32 Day, const int32 Ordinal,
	const float ExpertHoldSeconds, const float InterviewSeconds)
{
	FLanCueScript S;
	if (IsExpertBeat(EventId))
	{
		const int32 K = PickNoRepeat(Seed, Day, SaltExpert, 6, Ordinal);
		S.Cues.Add(Studio(0.f, true));
		S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Expert, true));
		S.Cues.Add(Speak(0.f, Key(TEXT("expert."), K, TEXT(".line")), ELanStageSpeaker::Expert, ExpertHoldSeconds));
		S.Duration = ExpertHoldSeconds;
	}
	else if (IsCrowdBeat(EventId))
	{
		const float Half = InterviewSeconds * 0.5f;
		for (int32 i = 0; i < 3; ++i)
		{
			const float T = i * InterviewSeconds;
			const int32 Slot = Ordinal * 3 + i;
			S.Cues.Add(Street(T, i));
			S.Cues.Add(Speaker(T, ELanStageSpeaker::Reporter, true));
			S.Cues.Add(Speak(T, Key(TEXT("reporter.ask."), PickNoRepeat(Seed, Day, SaltAsk, 6, Slot)), ELanStageSpeaker::Reporter, Half));
			S.Cues.Add(Speaker(T + Half, ELanStageSpeaker::Passerby, true));
			S.Cues.Add(Speak(T + Half, Key(TEXT("street."), PickNoRepeat(Seed, Day, SaltStreet, 12, Slot)), ELanStageSpeaker::Passerby, Half));
		}
		S.Duration = 3.f * InterviewSeconds;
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

FLanCueScript LanBroadcastCues::Outro(const int32 Seed, const int32 Day, const FName HighestEventId, const float Seconds)
{
	FLanCueScript S;
	const bool bJoke = !HighestEventId.IsNone();
	const float Half = bJoke ? Seconds * 0.5f : Seconds;
	S.Cues.Add(Studio(0.f, false));
	S.Cues.Add(Speaker(0.f, ELanStageSpeaker::Anchor, true));
	S.Cues.Add(Speak(0.f, Key(TEXT("studio.outro."), PickNoRepeat(Seed, Day, SaltOutro, 6, 0)), ELanStageSpeaker::Anchor, Half));
	if (bJoke)
	{
		S.Cues.Add(Speak(Half, FName(*FString::Printf(TEXT("event.%s.outro"), *HighestEventId.ToString())), ELanStageSpeaker::Anchor, Half));
	}
	S.Cues.Add(Speaker(Seconds, ELanStageSpeaker::None, false));
	S.Duration = Seconds;
	return S;
}
