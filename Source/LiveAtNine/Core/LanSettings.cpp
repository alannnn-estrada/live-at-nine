#include "Core/LanSettings.h"
#include "Core/LanText.h"
#include "Engine/Engine.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"

ULanSettings* ULanSettings::Get()
{
	if (GEngine)
	{
		if (ULanSettings* S = Cast<ULanSettings>(GEngine->GetGameUserSettings()))
		{
			return S;
		}
	}
	return GetMutableDefault<ULanSettings>();
}

void ULanSettings::ApplyAll()
{
	LanText::SetLanguage(Language);
	FApp::SetVolumeMultiplier(MasterVolume);
}

void ULanSettings::Save()
{
	if (GEngine && GEngine->GetGameUserSettings() == this)
	{
		SaveSettings();
	}
	else
	{
		SaveConfig(CPF_Config, *GGameUserSettingsIni);
	}
}

void ULanSettings::SetMasterVolume(float V) { MasterVolume = FMath::Clamp(V, 0.f, 1.f); ApplyAll(); Save(); }
void ULanSettings::SetMusicVolume(float V) { MusicVolume = FMath::Clamp(V, 0.f, 1.f); Save(); }
void ULanSettings::SetSfxVolume(float V) { SfxVolume = FMath::Clamp(V, 0.f, 1.f); Save(); }
void ULanSettings::SetLanguage(ELanLanguage L) { Language = L; ApplyAll(); Save(); }
