# T19 Procedural audio (agent: gameplay)

Goal: the game has sound without any imported audio file. Add `Source/LiveAtNine/Audio/LanAudioSubsystem.{h,cpp}` (you own `Source/*/Audio/*`).

- `ULanAudioSubsystem : UGameInstanceSubsystem`. Enum `ELanSfx { UiClick, Place, Shutter, Whoosh, TickerBeep, Strike, Cheer, Boo, JingleTitle, StingerWin, StingerLose }`. `PlaySfx(ELanSfx)` BlueprintCallable.
- Synthesize 16-bit mono PCM at 44.1 kHz in code (sine/square/noise + simple ADSR, short: 0.05-1.5 s; jingle = 4-6 note arpeggio). Cache one `USoundWaveProcedural` (or `USoundWave` built from PCM) per effect on first use; play with `UGameplayStatics::PlaySound2D`. Master volume from `ULanSettings` if it exposes one (read-only use); otherwise 1.0.
- Self-wiring, no edits to UI/World files: in `Initialize`, once `ULanRunSubsystem` exists, bind its public delegates (clip filmed -> Shutter, broadcast beat -> TickerBeep, phase change Broadcast -> Whoosh, Debrief win -> StingerWin / lose -> StingerLose, Title shown -> JingleTitle). Read `Core/LanRunSubsystem.h` for the exact delegates; if one is missing, list it in your report as a Request instead of editing Core.
- Skip all of it under `IsRunningCommandlet()` and when `!FApp::CanEverRenderAudio()` / no audio device.
- Add an automation test `LiveAtNine.Audio.Synth` (in `Source/*/Tests/`, you own it): every effect yields non-empty PCM, peak between 0.05 and 1.0, no NaNs.
- No new modules: if `Build.cs` lacks `AudioMixer`/`Engine` deps you need, tell main.
Report: files, delegates bound, what main must check in PIE (headphones: click, shutter on film, beat beeps, stinger).
