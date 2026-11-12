// Procedural SFX: 16-bit mono PCM synthesized in code (no imported audio). Self-wires to ULanRunSubsystem / ULanUiManager delegates.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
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
	StingerLose
};

namespace LanAudio
{
	constexpr int32 SampleRate = 44100;
	constexpr int32 NumSfx = static_cast<int32>(ELanSfx::StingerLose) + 1;

	/** Pure synth (no engine audio needed): 16-bit mono PCM at SampleRate. Deterministic. */
	LIVEATNINE_API TArray<int16> Synthesize(ELanSfx Sfx);
}

UCLASS()
class LIVEATNINE_API ULanAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlaySfx(ELanSfx Sfx);

private:
	bool bEnabled = false;
	/** Synthesized once per effect. A procedural wave is consumed while playing, so each play queues the cached PCM into a fresh wave. */
	TMap<ELanSfx, TArray<int16>> PcmCache;
};
