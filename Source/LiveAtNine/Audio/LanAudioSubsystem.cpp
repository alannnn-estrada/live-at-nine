#include "Audio/LanAudioSubsystem.h"

#include "Core/LanRunSubsystem.h"
#include "Core/LanSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Sound/SoundWaveProcedural.h"
#include "UI/LanUiManager.h"

namespace
{
	enum class EWave : uint8 { Sine, Square, Saw, Tri, Noise };

	struct FVoice
	{
		EWave Wave = EWave::Sine;
		float Start = 0.f;  // s
		float Dur = 0.1f;   // s
		float F0 = 440.f;   // Hz, linear sweep F0 -> F1
		float F1 = 440.f;
		float Amp = 1.f;
		float A = 0.005f, D = 0.f, S = 1.f, R = 0.02f; // ADSR (R = tail of Dur)
		float Lp = 1.f;     // one-pole low-pass coefficient, 1 = off
	};

	float Env(float T, const FVoice& V)
	{
		float E = T < V.A ? T / V.A : (T < V.A + V.D ? FMath::Lerp(1.f, V.S, (T - V.A) / V.D) : V.S);
		const float TailLeft = V.Dur - T;
		return TailLeft < V.R ? E * FMath::Max(0.f, TailLeft / V.R) : E;
	}

	void Mix(TArray<float>& Buf, const FVoice& V, FRandomStream& Rng)
	{
		const int32 Start = FMath::RoundToInt(V.Start * LanAudio::SampleRate);
		const int32 N = FMath::RoundToInt(V.Dur * LanAudio::SampleRate);
		if (Buf.Num() < Start + N) { Buf.SetNumZeroed(Start + N); }
		float Phase = 0.f, Low = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			Phase = FMath::Fractional(Phase + FMath::Lerp(V.F0, V.F1, static_cast<float>(i) / N) / LanAudio::SampleRate);
			float s = 0.f;
			switch (V.Wave)
			{
			case EWave::Sine:   s = FMath::Sin(Phase * UE_TWO_PI); break;
			case EWave::Square: s = Phase < 0.5f ? 1.f : -1.f; break;
			case EWave::Saw:    s = 2.f * Phase - 1.f; break;
			case EWave::Tri:    s = 4.f * FMath::Abs(Phase - 0.5f) - 1.f; break;
			case EWave::Noise:  s = Rng.FRandRange(-1.f, 1.f); break;
			}
			Low += V.Lp * (s - Low);
			Buf[Start + i] += (V.Lp < 1.f ? Low : s) * V.Amp * Env(static_cast<float>(i) / LanAudio::SampleRate, V);
		}
	}

	FVoice Note(EWave W, float Start, float Dur, float F0, float F1, float Amp, float A, float D, float S, float R, float Lp = 1.f)
	{
		FVoice V;
		V.Wave = W; V.Start = Start; V.Dur = Dur; V.F0 = F0; V.F1 = F1; V.Amp = Amp; V.A = A; V.D = D; V.S = S; V.R = R; V.Lp = Lp;
		return V;
	}

	/** Arpeggio: one note per Freqs entry, Step apart, the last one held for LastDur. */
	void Arp(TArray<float>& Buf, FRandomStream& Rng, EWave W, const TArray<float>& Freqs, float Step, float LastDur, float Amp)
	{
		for (int32 i = 0; i < Freqs.Num(); ++i)
		{
			const bool bLast = i == Freqs.Num() - 1;
			Mix(Buf, Note(W, i * Step, bLast ? LastDur : Step * 1.5f, Freqs[i], Freqs[i], Amp, 0.005f, 0.05f, 0.6f, bLast ? 0.4f : 0.06f), Rng);
		}
	}
}

TArray<int16> LanAudio::Synthesize(ELanSfx Sfx)
{
	FRandomStream Rng(1234);
	TArray<float> Buf;
	float Peak = 0.6f; // normalized peak of the effect (before the Sfx volume setting)

	switch (Sfx)
	{
	case ELanSfx::UiClick:
		Mix(Buf, Note(EWave::Square, 0.f, 0.06f, 1300.f, 900.f, 1.f, 0.002f, 0.03f, 0.f, 0.02f), Rng);
		Peak = 0.35f;
		break;
	case ELanSfx::Place:
		Mix(Buf, Note(EWave::Sine, 0.f, 0.14f, 320.f, 140.f, 1.f, 0.002f, 0.1f, 0.1f, 0.03f), Rng);
		Mix(Buf, Note(EWave::Noise, 0.f, 0.04f, 0.f, 0.f, 0.4f, 0.001f, 0.03f, 0.f, 0.01f, 0.3f), Rng);
		Peak = 0.5f;
		break;
	case ELanSfx::Shutter:
		Mix(Buf, Note(EWave::Noise, 0.f, 0.04f, 0.f, 0.f, 1.f, 0.001f, 0.03f, 0.f, 0.01f, 0.7f), Rng);
		Mix(Buf, Note(EWave::Noise, 0.07f, 0.06f, 0.f, 0.f, 0.8f, 0.001f, 0.04f, 0.f, 0.02f, 0.4f), Rng);
		Mix(Buf, Note(EWave::Square, 0.f, 0.02f, 2400.f, 1800.f, 0.3f, 0.001f, 0.015f, 0.f, 0.005f), Rng);
		break;
	case ELanSfx::Whoosh:
		Mix(Buf, Note(EWave::Noise, 0.f, 0.7f, 0.f, 0.f, 1.f, 0.3f, 0.f, 1.f, 0.35f, 0.12f), Rng);
		Peak = 0.5f;
		break;
	case ELanSfx::TickerBeep:
		Mix(Buf, Note(EWave::Square, 0.f, 0.08f, 1000.f, 1000.f, 1.f, 0.003f, 0.02f, 0.5f, 0.03f), Rng);
		Peak = 0.3f;
		break;
	case ELanSfx::Strike:
		Mix(Buf, Note(EWave::Square, 0.f, 0.5f, 150.f, 70.f, 1.f, 0.005f, 0.15f, 0.4f, 0.2f), Rng);
		Mix(Buf, Note(EWave::Noise, 0.f, 0.15f, 0.f, 0.f, 0.5f, 0.001f, 0.1f, 0.f, 0.05f, 0.25f), Rng);
		Peak = 0.55f;
		break;
	case ELanSfx::Cheer:
		Mix(Buf, Note(EWave::Noise, 0.f, 1.0f, 0.f, 0.f, 1.f, 0.25f, 0.2f, 0.7f, 0.5f, 0.4f), Rng);
		Mix(Buf, Note(EWave::Noise, 0.1f, 0.8f, 0.f, 0.f, 0.6f, 0.2f, 0.2f, 0.6f, 0.4f, 0.15f), Rng);
		Peak = 0.45f;
		break;
	case ELanSfx::Boo:
		Mix(Buf, Note(EWave::Saw, 0.f, 1.0f, 200.f, 140.f, 1.f, 0.15f, 0.2f, 0.7f, 0.4f, 0.08f), Rng);
		Mix(Buf, Note(EWave::Saw, 0.f, 1.0f, 206.f, 145.f, 0.8f, 0.15f, 0.2f, 0.7f, 0.4f, 0.08f), Rng);
		Peak = 0.5f;
		break;
	case ELanSfx::JingleTitle:
		Arp(Buf, Rng, EWave::Tri, { 523.25f, 659.25f, 783.99f, 1046.5f, 1318.5f }, 0.14f, 0.6f, 1.f);
		break;
	case ELanSfx::StingerWin:
		Arp(Buf, Rng, EWave::Tri, { 523.25f, 659.25f, 783.99f, 1046.5f }, 0.12f, 0.8f, 1.f);
		break;
	case ELanSfx::StingerLose:
		Arp(Buf, Rng, EWave::Saw, { 440.f, 349.23f, 293.66f, 220.f }, 0.2f, 0.7f, 1.f);
		Peak = 0.45f;
		break;
	}

	float Max = 0.f;
	for (float& S : Buf)
	{
		if (!FMath::IsFinite(S)) { S = 0.f; }
		Max = FMath::Max(Max, FMath::Abs(S));
	}
	const float Scale = Max > KINDA_SMALL_NUMBER ? Peak / Max : 0.f;
	TArray<int16> Pcm;
	Pcm.SetNumUninitialized(Buf.Num());
	for (int32 i = 0; i < Buf.Num(); ++i)
	{
		Pcm[i] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Buf[i] * Scale * 32767.f), -32767, 32767));
	}
	return Pcm;
}

void ULanAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningCommandlet() || !FApp::CanEverRenderAudio())
	{
		return;
	}
	bEnabled = true;

	if (ULanRunSubsystem* Run = Collection.InitializeDependency<ULanRunSubsystem>())
	{
		Run->OnClipFilmed.AddWeakLambda(this, [this](FName) { PlaySfx(ELanSfx::Shutter); });
		Run->OnBroadcastBeat.AddWeakLambda(this, [this](int32, const FLanEventRow&, ETone) { PlaySfx(ELanSfx::TickerBeep); });
		Run->OnPhaseChanged.AddWeakLambda(this, [this](EDayPhase P)
		{
			if (P == EDayPhase::Broadcast) { PlaySfx(ELanSfx::Whoosh); }
		});
		// OnDayResult fires in EnterDebrief right before the Debrief phase; bPassedQuota is already set.
		Run->OnDayResult.AddWeakLambda(this, [this](const FBroadcastResult& R)
		{
			PlaySfx(R.bPassedQuota ? ELanSfx::StingerWin : ELanSfx::StingerLose);
		});
	}
	if (ULanUiManager* Ui = Collection.InitializeDependency<ULanUiManager>())
	{
		// Every UI click carries a key (ui.click, ui.place, ...). Drag / slider / speed fire too often or have their own audio: skip.
		Ui->OnFeedback.AddWeakLambda(this, [this](FName Key)
		{
			static const FName Place(TEXT("ui.place")), Drag(TEXT("ui.drag")), Slider(TEXT("ui.slider"));
			if (Key == Drag || Key == Slider) { return; }
			PlaySfx(Key == Place ? ELanSfx::Place : ELanSfx::UiClick);
		});
	}
}

void ULanAudioSubsystem::PlaySfx(ELanSfx Sfx)
{
	UWorld* World = bEnabled ? GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	TArray<int16>* Found = PcmCache.Find(Sfx);
	const TArray<int16>& Pcm = Found ? *Found : PcmCache.Add(Sfx, LanAudio::Synthesize(Sfx));
	if (Pcm.IsEmpty())
	{
		return;
	}
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(LanAudio::SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = static_cast<float>(Pcm.Num()) / LanAudio::SampleRate;
	Wave->SoundGroup = SOUNDGROUP_Default;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * sizeof(int16));
	UGameplayStatics::PlaySound2D(World, Wave, ULanSettings::Get()->SfxVolume);
}
