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

const TCHAR* LanAudio::AssetName(ELanSfx Sfx, int32 Variant)
{
	switch (Sfx)
	{
	case ELanSfx::UiClick:     return TEXT("ui_click");
	case ELanSfx::Place:       return TEXT("card_place");
	case ELanSfx::Shutter:     return TEXT("shutter");
	case ELanSfx::Whoosh:      return TEXT("whoosh");
	case ELanSfx::TickerBeep:  return TEXT("ticker_beep");
	case ELanSfx::Strike:      return TEXT("strike");
	case ELanSfx::Cheer:       return TEXT("cheer");
	case ELanSfx::Boo:         return TEXT("boo");
	case ELanSfx::JingleTitle: return TEXT("jingle_title");
	case ELanSfx::StingerWin:  return TEXT("stinger_win");
	case ELanSfx::StingerLose: return TEXT("stinger_lose");
	case ELanSfx::SlotSnap:    return TEXT("slot_snap");
	case ELanSfx::Meow:
		switch (FMath::Clamp(Variant, 0, NumMeowVariants - 1)) { case 1: return TEXT("meow_2"); case 2: return TEXT("meow_3"); default: return TEXT("meow_1"); }
	case ELanSfx::Splash:      return TEXT("splash");
	case ELanSfx::Applause:    return TEXT("applause");
	case ELanSfx::UfoHum:      return TEXT("ufo_hum");
	case ELanSfx::Stamp:       return TEXT("stamp");
	case ELanSfx::RecordBeep:  return TEXT("record_beep");
	case ELanSfx::Bell:        return TEXT("bell");
	case ELanSfx::Pop:         return TEXT("pop");
	}
	return TEXT("");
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
	// Fallbacks for asset-first sounds: short beeps.
	case ELanSfx::SlotSnap:   Mix(Buf, Note(EWave::Square, 0.f, 0.06f, 700.f, 500.f, 1.f, 0.002f, 0.03f, 0.f, 0.02f), Rng); Peak = 0.3f; break;
	case ELanSfx::Meow:       Mix(Buf, Note(EWave::Tri, 0.f, 0.35f, 600.f, 380.f, 1.f, 0.05f, 0.1f, 0.6f, 0.15f), Rng); Peak = 0.4f; break;
	case ELanSfx::Splash:     Mix(Buf, Note(EWave::Noise, 0.f, 0.3f, 0.f, 0.f, 1.f, 0.01f, 0.1f, 0.3f, 0.15f, 0.3f), Rng); Peak = 0.4f; break;
	case ELanSfx::Applause:   Mix(Buf, Note(EWave::Noise, 0.f, 1.0f, 0.f, 0.f, 1.f, 0.1f, 0.2f, 0.7f, 0.4f, 0.5f), Rng); Peak = 0.35f; break;
	case ELanSfx::UfoHum:     Mix(Buf, Note(EWave::Sine, 0.f, 0.6f, 110.f, 130.f, 1.f, 0.1f, 0.1f, 0.8f, 0.2f), Rng); Peak = 0.35f; break;
	case ELanSfx::Stamp:      Mix(Buf, Note(EWave::Sine, 0.f, 0.12f, 160.f, 70.f, 1.f, 0.002f, 0.08f, 0.1f, 0.03f), Rng); Peak = 0.5f; break;
	case ELanSfx::RecordBeep: Mix(Buf, Note(EWave::Square, 0.f, 0.15f, 880.f, 880.f, 1.f, 0.003f, 0.02f, 0.6f, 0.04f), Rng); Peak = 0.3f; break;
	case ELanSfx::Bell:       Mix(Buf, Note(EWave::Sine, 0.f, 0.6f, 1318.5f, 1318.5f, 1.f, 0.002f, 0.4f, 0.1f, 0.2f), Rng); Peak = 0.4f; break;
	case ELanSfx::Pop:        Mix(Buf, Note(EWave::Sine, 0.f, 0.06f, 500.f, 900.f, 1.f, 0.002f, 0.04f, 0.f, 0.015f), Rng); Peak = 0.35f; break;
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
		Run->OnClipFilmed.AddWeakLambda(this, [this](FName) { PlaySfx(ELanSfx::Shutter); PlaySfx(ELanSfx::Pop); });
		Run->OnBroadcastBeat.AddWeakLambda(this, [this](int32, const FLanEventRow&, ETone) { PlaySfx(ELanSfx::TickerBeep); });
		Run->OnPhaseChanged.AddWeakLambda(this, [this, Run](EDayPhase P)
		{
			StopBeds();
			if (P == EDayPhase::Broadcast) { PlaySfx(ELanSfx::Whoosh); }
			if (P == EDayPhase::Recon) { PlaySfx(ELanSfx::RecordBeep); StartBeds(Run->GetStats().Fear); }
			// Music beds (AI-generated loops): tension while editing, upbeat news bed on air.
			if (P == EDayPhase::Edit) { MusicBed = StartBed(TEXT("bed_tension"), 0.35f * ULanSettings::Get()->MusicVolume); }
			if (P == EDayPhase::Broadcast) { MusicBed = StartBed(TEXT("bed_broadcast"), 0.35f * ULanSettings::Get()->MusicVolume); }
		});
		Run->OnStatsChanged.AddWeakLambda(this, [this](const FLanStats& S) { OnStats(S); });
		// OnDayResult fires in EnterDebrief right before the Debrief phase; bPassedQuota is already set.
		Run->OnDayResult.AddWeakLambda(this, [this](const FBroadcastResult& R)
		{
			PlaySfx(ELanSfx::Stamp);
			PlaySfx(ELanSfx::Bell);
			PlaySfx(R.bPassedQuota ? ELanSfx::StingerWin : ELanSfx::StingerLose);
			if (R.bPassedQuota) { PlaySfx(ELanSfx::Applause); }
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
			if (Key == Place) { PlaySfx(ELanSfx::SlotSnap); }
		});
	}
}

void ULanAudioSubsystem::PlaySfx(ELanSfx Sfx)
{
	UWorld* World = bEnabled ? GetWorld() : nullptr;
	const float Volume = ULanSettings::Get()->SfxVolume;
	if (!World || Volume <= 0.f) // no separate mute toggle exists: SfxVolume 0 (or Master 0 via FApp) is mute
	{
		return;
	}
	const float Pitch = FMath::FRandRange(0.94f, 1.06f);
	const int32 Variant = Sfx == ELanSfx::Meow ? FMath::RandRange(0, LanAudio::NumMeowVariants - 1) : 0;
	if (USoundWave* Asset = LoadWave(LanAudio::AssetName(Sfx, Variant)))
	{
		UGameplayStatics::PlaySound2D(World, Asset, Volume, Pitch);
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
	UGameplayStatics::PlaySound2D(World, Wave, Volume, Pitch);
}

void ULanAudioSubsystem::Deinitialize()
{
	StopBeds();
	Super::Deinitialize();
}

USoundWave* ULanAudioSubsystem::LoadWave(FName Name, bool bLoop)
{
	if (TObjectPtr<USoundWave>* Found = Waves.Find(Name))
	{
		if (bLoop && *Found) { (*Found)->bLooping = true; }
		return *Found;
	}
	const FString N = Name.ToString();
	USoundWave* Wave = Cast<USoundWave>(FSoftObjectPath(FString::Printf(TEXT("/Game/_Game/Audio/%s/SW_%s.SW_%s"), N.StartsWith(TEXT("bed_")) ? TEXT("Music") : TEXT("Sfx"), *N, *N)).TryLoad());
	if (Wave && bLoop) { Wave->bLooping = true; } // assets are not flagged looping: set at runtime (main may also set it in the editor)
	Waves.Add(Name, Wave);
	return Wave;
}

UAudioComponent* ULanAudioSubsystem::StartBed(FName Name, float Volume)
{
	USoundWave* Wave = LoadWave(Name, true);
	UWorld* World = GetWorld();
	if (!Wave || !World || Volume <= 0.f) { return nullptr; }
	return UGameplayStatics::SpawnSound2D(World, Wave, Volume, 1.f, 0.f, nullptr, false, false);
}

void ULanAudioSubsystem::StartBeds(float Fear)
{
	if (!bEnabled) { return; }
	const float Sfx = ULanSettings::Get()->SfxVolume;
	CrowdBed = StartBed(TEXT("crowd_murmur"), 0.25f * Sfx);
	if (Fear >= 60.f) { RainBed = StartBed(TEXT("rain_loop"), 0.3f * Sfx); }
}

void ULanAudioSubsystem::StopBeds()
{
	for (TObjectPtr<UAudioComponent>* Bed : { &CrowdBed, &RainBed, &MusicBed })
	{
		if (*Bed) { (*Bed)->Stop(); (*Bed)->DestroyComponent(); *Bed = nullptr; }
	}
}

void ULanAudioSubsystem::OnStats(const FLanStats& S)
{
	// First sight or new run (stat reset): re-baseline without meowing.
	if (LastMeowCatness < 0.f || S.Catness < LastMeowCatness) { LastMeowCatness = S.Catness; return; }
	const double Now = FPlatformTime::Seconds();
	if (S.Catness - LastMeowCatness >= 10.f && Now - LastMeowTime >= 4.0)
	{
		LastMeowCatness = S.Catness;
		LastMeowTime = Now;
		PlaySfx(ELanSfx::Meow);
	}
}
