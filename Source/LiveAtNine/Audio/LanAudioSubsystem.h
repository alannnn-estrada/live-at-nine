// SFX: imported SoundWaves (/Game/_Game/Audio/Sfx/SW_<name>) first, procedural synth (16-bit mono PCM) as fallback.
// Self-wires to ULanRunSubsystem / ULanUiManager delegates.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/LanTypes.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "LanAudioSubsystem.generated.h"

UENUM(BlueprintType)
enum class ELanSfx : uint8
{
	UiClick,
	Place,
	Shutter,
	Whoosh,
	TickerBeep,
	Strike,
	Cheer,
	Boo,
	JingleTitle,
	StingerWin,
	StingerLose,
	// Appended (asset-first; synth is a short beep fallback)
	SlotSnap,
	Meow,
	Splash,
	Applause,
	UfoHum,
	Stamp,
	RecordBeep,
	Bell,
	Pop
};

namespace LanAudio
{
	constexpr int32 SampleRate = 44100;
	constexpr int32 NumSfx = static_cast<int32>(ELanSfx::Pop) + 1;
	constexpr int32 NumMeowVariants = 3;

	/** Asset base name (without the SW_ prefix) in /Game/_Game/Audio/Sfx/. Variant picks meow_1..3 for Meow, ignored otherwise. */
	LIVEATNINE_API const TCHAR* AssetName(ELanSfx Sfx, int32 Variant = 0);

	/** Pure synth (no engine audio needed): 16-bit mono PCM at SampleRate. Deterministic. */
	LIVEATNINE_API TArray<int16> Synthesize(ELanSfx Sfx);
}

UCLASS()
class LIVEATNINE_API ULanAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlaySfx(ELanSfx Sfx);

private:
	bool bEnabled = false;
	/** Synthesized once per effect. A procedural wave is consumed while playing, so each play queues the cached PCM into a fresh wave. */
	TMap<ELanSfx, TArray<int16>> PcmCache;
	/** Imported SoundWaves by asset name; a null entry means "tried, missing" (synth fallback). */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<USoundWave>> Waves;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> CrowdBed;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> RainBed;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicBed;
	float LastMeowCatness = -1.f;
	double LastMeowTime = -1000.0;

	USoundWave* LoadWave(FName Name, bool bLoop = false);
	UAudioComponent* StartBed(FName Name, float Volume);
	void StartBeds(float Fear);
	void StopBeds();
	void OnStats(const FLanStats& S);
};
