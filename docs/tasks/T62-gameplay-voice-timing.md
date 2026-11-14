# T62 - gameplay: broadcast lines must never be cut off

Owner: `gameplay` (Source/LiveAtNine/Core/*, Audio/*, Tests/*). Do not edit UI/* or World/*.

## Problem (user playtest)
"The audio of the reporter and the interviewee is cut off early and is not heard completely." Cause (read the code to confirm): `LanBroadcastCues::Beat/Open/StreetIntro/Outro` schedule every line with FIXED seconds (`ExpertHoldSeconds`, `StreetInterviewSeconds / 2` per speaker, `StudioOpenSeconds`, `IntroSeconds`, `StudioOutroSeconds`), but the real voice clips (fal TTS, mp3 -> USoundWave in `/Game/_Game/Audio/Voice/SW_voice_*`) have their own lengths. `ULanAudioSubsystem::PlayVoice` stops the previous voice before starting the next ("never overlap") and the cue sequence cuts to the next shot on its own timer, so a longer clip is truncated.

## Required behaviour
1. Add `float ULanAudioSubsystem::VoiceSeconds(FName TextKey) const` (Audio/): loads the wave exactly like `PlayVoice` does (current language with fallback to English, same asset naming `LanAudio::VoiceAssetName`) and returns `Wave->Duration`, or 0 if there is no clip. Cache nothing fancy; clips are small and already soft-loaded.
2. `LanBroadcastCues::Open / StreetIntro / Beat / Outro` take an OPTIONAL extra parameter `const TFunctionRef<float(FName)>* VoiceLen = nullptr` or a `TFunction<float(FName)>` default-constructed (choose what keeps the existing test call sites compiling unchanged). When provided, each spoken cue's `Seconds` = `max(configured seconds, VoiceLen(key) + 0.4)` and every following cue time and `Script.Duration` shift accordingly, so:
   - expert beat: duration = max(ExpertHoldSeconds, line length + 0.5);
   - street interview (3 passers-by): for each i, the reporter question plays fully, then (0.3 s gap) the passer-by answer plays fully, then 0.4 s of air before the next passer-by or the cut back; `Speaker(...)` switches at the right moments; total = the sum, no longer a fixed `3 * InterviewSeconds`;
   - studio open, street intro, outro (closing line + joke): each line gets its own full length plus a short gap.
   Fixed configured seconds remain the minimum (so short clips keep the old pacing).
3. `ULanGameMode` (Core/LanGameMode.cpp) passes a lambda that calls `VoiceSeconds` of the audio subsystem (GetGameInstance subsystem) when it builds the scripts (lines ~375, ~403, ~444, ~500). The code that waits for a script to finish (beat timer, outro timer at ~508, intro delay at ~399) must use `Script.Duration` (the new, longer value), not the table constants. Check every place that assumes the old duration, including the beat start and `StudioOutroSeconds` timer.
4. The lower-third caption (`SpeakLine(Cue.Key, Cue.Speaker, Cue.Seconds)`) keeps using `Cue.Seconds`, now long enough.
5. Tests: extend `LanBroadcastCuesTest.cpp` with a fake VoiceLen (e.g. 6 s question, 9 s answer): total duration equals the computed sum, cues are ordered by time, no cue starts before the previous line ends, defaults (no VoiceLen) reproduce the old numbers. Full suite must stay green (56 now).
6. Do not change voice files or the audio mixing. If the real cause is something else (e.g. `PlayVoice` called twice, or the studio cut firing early), find and fix it and explain.

Report: files changed, the formulas, what main should listen to (reporter question + passer-by answer in a street interview; expert line; outro joke).
