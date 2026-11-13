# T32 audio: play imported SFX assets, keep synth as fallback (agent: gameplay)
Owns: Source/*/Audio/*, Source/*/Tests/*, Source/*/Core/*.

Goal: better sound. 24 generated SoundWave assets now exist in `/Game/_Game/Audio/Sfx/` (names `SW_<name>`):
ui_click card_place slot_snap shutter whoosh ticker_beep strike cheer boo jingle_title stinger_win stinger_lose meow_1 meow_2 meow_3 splash rain_loop applause ufo_hum crowd_murmur stamp record_beep bell pop.

Do:
1. In `ULanAudioSubsystem`, resolve a soft path per `ELanSfx` (`/Game/_Game/Audio/Sfx/SW_<name>.SW_<name>`), `TryLoad` once; if loaded play it with `PlaySound2D` (volume = `SfxVolume`), else fall back to the existing synth. Mapping: UiClick->ui_click, Place->card_place, Shutter->shutter, Whoosh->whoosh, TickerBeep->ticker_beep, Strike->strike, Cheer->cheer, Boo->boo, JingleTitle->jingle_title, StingerWin->stinger_win, StingerLose->stinger_lose.
2. Add enum values (append only, keep NumSfx right; update tests): SlotSnap, Meow (picks meow_1..3 at random), Splash, Applause, UfoHum, Stamp, RecordBeep, Bell, Pop. The synth fallback for the new ones can be a short beep; the real sound is the asset.
3. Variation: random pitch 0.94-1.06 on one-shots (pitch argument of `PlaySound2D`).
4. Hooks (self-wired, no UI/World edits): SlotSnap when a card lands in a slot (use the existing `OnFeedback` keys), Stamp + Bell on Debrief result, RecordBeep when Recon starts, Meow when the Catness stat rises by >=10 since the last meow (cooldown 4 s), Applause with StingerWin, Pop when a clip is filmed (with Shutter).
5. Ambient beds: a looping `crowd_murmur` during Recon (volume 0.25 x SfxVolume) and `rain_loop` only when Fear >= 60 (volume 0.3), stopped on phase change. Use `UGameplayStatics::SpawnSound2D` with a looping SoundWave (assets are not flagged looping: set `bLooping` on the loaded wave at runtime, or tell main to set it). Never leave an audio component running at EndPlay.
6. Respect `ULanSettings` volumes and the mute toggle. Add tests for the enum count and the mapping (no audio device in tests).

Check: Editor target builds, `Automation RunTests LiveAtNine` all green. Report files changed and what main must set in the editor (loop flags).
