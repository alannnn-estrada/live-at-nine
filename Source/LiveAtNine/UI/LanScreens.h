// Menu / flow screens: Title, Contract, Brief, Recon HUD, Debrief, Ending, Pause+Settings, Credits.
// (Edit screen: LanEditScreen.h, Broadcast overlay: LanBroadcastOverlay.h.)
#pragma once

#include "CoreMinimal.h"
#include "Core/LanText.h"
#include "UI/LanScreenBase.h"
#include "LanScreens.generated.h"

/** Settings plumbing, agnostic of ULanSettings. Any unset callback is ignored (slider shows 1.0). */
struct FLanSettingsBinding
{
	/** Bus: 0 master, 1 music, 2 sfx. Value 0..1. */
	TFunction<float(int32 Bus)> GetVolume;
	TFunction<void(int32 Bus, float Value)> SetVolume;
	TFunction<bool()> GetFullscreen;
	TFunction<void(bool bFullscreen)> SetFullscreen;
	/** Optional: persist the language (LanText::SetLanguage is already called by the screen). */
	TFunction<void(ELanLanguage Language)> OnLanguageChanged;
};

UCLASS()
class ULanTitleScreen : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
};

/** Dolores offers 3 contracts (ULanUiSettings::Contracts). The hidden 4th is never listed. */
UCLASS()
class ULanContractScreen : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
};

UCLASS()
class ULanBriefScreen : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
	virtual void Refresh() override { Rebuild(); }
};

UCLASS()
class ULanReconHud : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
	/** Rebuilds; once the clip quota is filmed, ends recon (ILanRunView::EndRecon). Skip button also calls EndRecon. */
	virtual void Refresh() override;
	virtual bool PassThroughClicks() const override { return true; }

private:
	int32 CountClips() const;
};

UCLASS()
class ULanDebriefScreen : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
	virtual void Refresh() override { Rebuild(); }

private:
	UWidget* StatRow(ELanUiStat Stat, const FLanStats& Now, const FLanStats& Delta);

	/** The stamp impact (ui.stamp feedback) fires once per screen, not on every Rebuild(). */
	bool bStampImpact = false;
};

UCLASS()
class ULanEndingScreen : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
	virtual void Refresh() override { Rebuild(); }
};

UCLASS()
class ULanPauseSettings : public ULanScreenBase
{
	GENERATED_BODY()

public:
	FLanSettingsBinding Binding;
	/** Restart button only makes sense inside a run (set by the manager before showing). */
	bool bShowRestart = false;

protected:
	virtual UWidget* BuildContent() override;

private:
	UWidget* VolumeRow(const TCHAR* LabelKey, int32 Bus);
	UWidget* ToggleRow(const FText& Label, UWidget* A, UWidget* B);
	void SetLanguage(ELanLanguage Language);
};

UCLASS()
class ULanCreditsScreen : public ULanScreenBase
{
	GENERATED_BODY()

protected:
	virtual UWidget* BuildContent() override;
};
