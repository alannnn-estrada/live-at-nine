# Audio workflow (WeLoveIndies, free jam licence)

Source: https://www.weloveindies.com/en/epicmegajam (3,200+ tracks, 250,000+ sounds). No API or MCP: the human downloads, agents catalogue.

## Licence (read before shipping)
Free jam use is project-based: assets stay licensed to THIS project only, no reuse in other projects, and commercial release needs a commercial licence from WeLoveIndies. No attribution is required, but list every asset in `docs/THIRD_PARTY.md` anyway. If the game wins a Development Continuation Grant and goes commercial, buy the licence first.

## Flow
1. **Human** (registered account) creates/activates the jam project chest, searches by how a sound is made rather than what it is for, downloads the packs and unzips them to `RawAssets/weloveindies/<pack>/` (folder structure is kept).
2. **A worker (tools)** writes `docs/AUDIO_CATALOG.md`: one row per usable file (path, type music/sfx/ambience, mood or event, length, loop yes/no) and flags files that are too long or too big. It never edits `.uasset`.
3. **main** imports the chosen files into `Content/_Game/Audio/` (WAV, 44.1 kHz; music as streaming, sfx short and compressed), wires them to events, and lists each in THIRD_PARTY.md.
4. Keep the build lean: max ~5 music loops and ~30 sfx for the jam; target total audio < 150 MB.
5. Ask for what is missing as a Request in TASKS.md ("need: coin pickup, UI click, ambient loop calm") so the human can search in one batch.

## Fallback
If a sound is missing, generate with fal (audio models) via `FAL_KEY`, log it in TOOLS.md "Used", and note the licence of the model.
