// SFX: imported SoundWaves (/Game/_Game/Audio/Sfx/SW_<name>) first, procedural synth (16-bit mono PCM) as fallback.
// Self-wires to ULanRunSubsystem / ULanUiManager delegates.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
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

	/** Voice asset base name: "voice_<en|es>_<key with '.' -> '_'>" (e.g. reporter.3.intro -> voice_en_reporter_3_intro). Pure. */
	LIVEATNINE_API FName VoiceAssetName(FName TextKey, ELanLanguage Lang);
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

	/** Plays the voice line for a text key (asset-only, silent if missing). One voice at a time; ducks the music while it plays. */
	void PlayVoice(FName TextKey);

	/** Length in seconds of the voice clip for a text key (current language, English fallback, same lookup as PlayVoice); 0 = no clip. */
	float VoiceSeconds(FName TextKey);

private:
	/** Voice clip for a key: current language, then English. Null if missing. */
	USoundWave* LoadVoiceWave(FName TextKey);
	enum class EMusic : uint8 { Menu, Recon, Edit, Broadcast, Debrief };
	bool bEnabled = false;
	/** Synthesized once per effect. A procedural wave is consumed while playing, so each play queues the cached PCM into a fresh wave. */
	TMap<ELanSfx, TArray<int16>> PcmCache;
	/** Imported SoundWaves by asset name; a null entry means "tried, missing" (synth fallback). */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<USoundWave>> Waves;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> CrowdBed;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> RainBed;
	/** Music director: two slots, crossfaded. Music[MusicCur] is the live bed. */
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Music[2];
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> VoiceComp;
	int32 MusicCur = 0;
	FName MusicName;            // bed asset playing in Music[MusicCur]
	float MusicLevel = -1.f;    // last volume pushed to it
	float MusicFade = 0.2f;     // fade time of the next volume change
	EMusic Situation = EMusic::Menu;
	bool bIntroLow = false;     // Broadcast reporter intro: bed kept low
	double IntroEndTime = 0.0;  // when the intro ends (FPlatformTime::Seconds), 0 = none
	double VoiceEndTime = 0.0;  // music is ducked until then, 0 = not ducked
	FTSTicker::FDelegateHandle TickHandle;
	float LastMeowCatness = -1.f;
	double LastMeowTime = -1000.0;

	USoundWave* LoadWave(FName Name, bool bLoop = false);
	UAudioComponent* StartBed(FName Name, float Volume);
	void StartBeds(float Fear);
	void StopBeds();                 // ambience only (crowd / rain)
	void StopMusic();
	void SetMusic(EMusic NewSituation);
	void SyncMusic();                // idempotent: crossfades to / re-levels the bed the situation wants
	bool Tick(float DeltaTime);
	void OnStats(const FLanStats& S);
};
