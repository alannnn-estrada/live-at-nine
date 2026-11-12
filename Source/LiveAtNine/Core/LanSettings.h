// Persisted player settings (GameUserSettings.ini). Volumes + language (D6). Resolution/fullscreen stay on the base class.
// Works with or without `GameUserSettingsClassName=/Script/LiveAtNine.LanSettings` in DefaultEngine.ini (see Get()).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "Core/LanTypes.h"
#include "LanSettings.generated.h"

UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class LIVEATNINE_API ULanSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	/** The engine's settings object if it is a ULanSettings, else the class default object (same ini section). */
	static ULanSettings* Get();

	UPROPERTY(Config, BlueprintReadWrite, Category = "Audio") float MasterVolume = 1.f;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Audio") float MusicVolume = 1.f;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Audio") float SfxVolume = 1.f;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Language") ELanLanguage Language = ELanLanguage::English;

	/** Clamps to 0..1, applies (master -> FApp volume multiplier; music/sfx are read by the audio code) and saves. */
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetMasterVolume(float V);
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetMusicVolume(float V);
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetSfxVolume(float V);
	/** Sets LanText's language and saves. */
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetLanguage(ELanLanguage L);

	/** Pushes the stored values into LanText / FApp (call once at startup). */
	void ApplyAll();
	void Save();
};
