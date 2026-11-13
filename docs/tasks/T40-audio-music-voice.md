# T40 Music on every screen + voice playback + intro delay (agent: gameplay)
Owns: Source/LiveAtNine/Audio/*, Source/LiveAtNine/Core/*, Source/LiveAtNine/Tests/*, Content/_Game/Data/*. Read LanAudioSubsystem.cpp/.h first.

## Problem
Music beds only play during Edit and Broadcast. During Recon (where the user tests) only crowd/rain ambience plays and the title, brief and debrief are silent. The user expects background music AND the nature/crowd ambience together. Keep the soft-load convention `/Game/_Game/Audio/Music/SW_<name>` (the cook dirs already cover /Game/_Game/Audio).

## 1. Music director (continuous, crossfaded)
Replace the per-phase `MusicBed = StartBed(...)` logic with a small music director inside ULanAudioSubsystem:
- Beds by situation (asset base names; if an asset is missing fall back to the next in the list, never silence):
  - Title + Brief + before any run (menu): `bed_menu`, fallback `bed_broadcast`, volume 0.30
  - Recon: `bed_recon`, fallback `bed_tension`, volume 0.28 (the crowd/rain ambience from StartBeds keeps playing on top, at its current level)
  - Edit: `bed_tension` 0.35
  - Broadcast: `bed_news`, fallback `bed_broadcast` 0.35 (during the reporter intro keep it lower, 0.18, then raise to 0.35 on beat 0 over 1 s)
  - Debrief: `bed_menu` fallback `bed_broadcast`, 0.25 (stingers still play over it)
- Crossfade 0.8 s between beds (two UAudioComponents, FadeIn/FadeOut). If the wanted bed equals the current one (e.g. menu -> brief) do NOT restart it.
- Volume = base * ULanSettings::MusicVolume; follow the setting live (re-read on fade/tick; keep it simple).
- Title screen: the subsystem has no title phase. Start the menu bed in Initialize (after bEnabled) and keep it until the first phase change; the run subsystem fires OnPhaseChanged(Brief) when a run starts.
- StopBeds() must not kill the music on a phase change any more (only the ambience beds). Deinitialize stops everything.

## 2. Voice lines
- `ULanUiManager::OnVoiceLine` (FName TextKey) is added by the ui agent (T39: `DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanVoiceLine, FName)`, member `OnVoiceLine`). In Initialize you already use `Collection.InitializeDependency<ULanUiManager>()`; bind there: `Ui->OnVoiceLine.AddWeakLambda(this, [this](FName Key){ PlayVoice(Key); })`. It will not compile until the ui branch is merged: that is expected, main builds after merging both.
- `void PlayVoice(FName TextKey)`: asset name = `voice_<en|es>_<key with '.' replaced by '_'>` from the current language (`LanText::GetLanguage()`; Spanish falls back to the English asset if missing); path `/Game/_Game/Audio/Voice/SW_<name>` (extend LoadWave). Keys look like `reporter.3.intro`, `event.hurricane.anchor`, `anchor.generic.2`. Play 2D at `0.9 * ULanSettings::SfxVolume` (no separate voice setting exists; mention it in the report); keep ONE voice component and stop the previous voice when a new line starts (never overlap). Duck the music by ~40% while a voice plays (fade 0.2 s) and restore after (timer from the wave Duration).
- Expose `static FName LanAudio::VoiceAssetName(FName TextKey, ELanLanguage Lang)` (pure; unit-test it in Tests/LanAudioTest.cpp).

## 3. Intro delay in the GameMode
- Read `IntroSeconds` from Tuning (FLanTables; default 8 if missing; Tuning.csv already has `IntroSeconds,8`; update any CSV validation test that lists keys).
- In `ALanGameMode::HandleBroadcastBeat`: for `BeatIndex == 0` call `UiManager->PresentIntro(RunSubsystem->GetDayIndex())` (added by the ui agent) and start the EventPlayer/camera focus/`UiManager->PresentBeat(0, ...)` only after `IntroSeconds`, using a world timer (FTimerHandle member). During the intro the city stays in the wide recon view. Cancel the timer on phase change away from Broadcast, on SkipBroadcast and in Unwire; never start a beat after the phase left Broadcast. Beats >= 1 behave exactly as today.
- `ULanRunSubsystem::NotifyBeatFinished(0)` only comes from the EventPlayer, so the delayed start is safe.
- Existing tests must still pass (38 now). Add tests for VoiceAssetName and the tuning field.

## Report
Files changed, exact signatures, asset names you expect main to provide (bed_menu, bed_recon, bed_news + voice_* files), open questions. Do not run Unreal or builds.
