# T41 Voice + music generation scripts (agent: tools)
Owns: Tools/*, docs/DEVLOG.md. You only WRITE scripts; main runs them (keys come from the environment). Do not run any fal call yourself and never print a key.

Read Tools/genaudio.py (pattern: fal queue API, parallel submit + poll, logs each use to docs/TOOLS.md through Tools/_log.py), Tools/normalize_audio.py, Tools/import_audio.py.

## 1. Tools/genvoice.py
Generate speech lines with fal ElevenLabs TTS (check the current endpoint name and params in the fal docs: an ElevenLabs text-to-speech endpoint such as `fal-ai/elevenlabs/tts/multilingual-v2` or `.../turbo-v2.5`; it must be multilingual so English AND Spanish work; keep the endpoint as a constant at the top). Input: read `Content/_Game/Data/Text/Reporter.csv`, `Anchor.csv` and `Events.csv` (only the `event.*.anchor` rows) with Python csv. For every row and each language (`en`, `es`) produce `RawAssets/fal_audio/voice/voice_<lang>_<key with '.' -> '_'>.wav` (PCM 16-bit mono 44.1 kHz; if the API returns mp3, convert with stdlib only; if impossible, write the mp3 and say in the report what converter main needs, no pip installs).
- Voices: a fixed dict at the top maps `reporter.1..7` to seven DIFFERENT premade ElevenLabs voices (mix of male/female, neutral broadcaster tone); every `event.*.anchor` and `anchor.generic.*` line uses ONE fixed "studio anchor" voice (warm, authoritative). Same voice for en and es of the same speaker.
- Flags: `--dry` (print every file + char count + estimated cost, call nothing, needs no key), `--only <substring>`, `--lang en|es`, `--max-chars N` safety cap (default 9000 characters in total; abort before calling if exceeded), skip files that exist unless `--force`.
- Log one row per file in the docs/TOOLS.md "Used" table via `_log.py` (never the key).
- Voice settings: stability ~0.45, a little style, speed 1.0. Clips under ~12 s.

## 2. Tools/genmusic.py
Generate three loopable instrumental beds with fal `fal-ai/stable-audio-25/text-to-audio` (it was used before for bed_broadcast / bed_tension; look at docs/TOOLS.md and Tools/ for how it was called) into `RawAssets/fal_audio/music/bed_menu.wav`, `bed_recon.wav`, `bed_news.wav`, each ~30 s:
- bed_menu: warm, playful, light jazzy pop for a quirky TV-news game title screen, no vocals, gentle, 100 bpm.
- bed_recon: curious, bouncy, light percussion and pizzicato, exploring a toy city, no vocals, 110 bpm.
- bed_news: classic TV news theme, confident brass and snare, energetic but not loud, no vocals, 120 bpm, newsroom.
Same flags `--dry` / `--force`, same logging.

## 3. Pipeline helpers
- Extend `Tools/normalize_audio.py` to also process `RawAssets/fal_audio/voice/*.wav` to -20 dB RMS with the same peak cap (one-shots, not loops).
- Extend `Tools/import_audio.py` so `voice/*.wav` import to `/Game/_Game/Audio/Voice/SW_<name>` (like Sfx; mono) and music keeps going to `/Game/_Game/Audio/Music/`. Mirror how it handles the other dirs. Main runs it with `UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript=Tools/import_audio.py`.
- Add `Tools/voice_manifest.py`: for every voice file expected from the CSVs print whether the wav exists and its duration (stdlib `wave`), flagging reporter intros longer than 8 s (the intro window is 8 s).

## Report
Files changed, the endpoint and voices you chose, a summary of the `--dry` output (run `--dry`), total chars and estimated cost.
