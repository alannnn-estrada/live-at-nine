# T56 Voices for the studio, expert, street and outro lines (agent: tools)
Owns: `Tools/*`, `docs/DEVLOG.md`.

New spoken lines were added in `Content/_Game/Data/Text/Studio.csv` (read it first): `studio.open.1..7`, `studio.outro.1..6`, `event.<id>.outro` (16), `expert.1..6.line`, `reporter.ask.1..6`, `street.1..12`. Use `Tools/genvoice.py` (fal ElevenLabs multilingual v2, key `FAL_KEY` from the environment, never print or log it) and `Tools/voice_manifest.py` as the base.

Do:
1. Extend `genvoice.py` (and `voice_manifest.py`) so these keys are generated in en and es, written like the existing ones (`RawAssets/fal_audio/voice/voice_<lang>_<key with . -> _>.wav`, same format/normalisation as the existing clips; check how they were converted from MP3 and reuse `Tools/normalize_audio.py`).
2. Voice per speaker, different people must sound different: anchor (`studio.open.*`, `studio.outro.*`, `event.*.outro`) = the existing studio anchor voice; each expert `expert.N.line` = its own voice (6 distinct, mix of the stock voices already used plus new ones such as older/gravelly ones); `reporter.ask.*` = one fixed street-reporter voice; `street.N` = 12 distinct passer-by voices (mixed ages/genders). No cloning of real people, stock voices only.
3. Dry-run first (it prints files, characters and the cost estimate), then run for real. Budget: the fal account is personal, the jam budget is $30; this batch should be about $1-2. Idempotent: skip existing files. Log each batch in `docs/TOOLS.md` (the helper does it) and add one DEVLOG line under the current "Extra" section about the new lines (English).
4. Report: number of clips per language, total characters, estimated cost, any line longer than 9 s (the lower third caps at 9 s) and the exact command main must run to import them (`Tools/import_audio.py`).
