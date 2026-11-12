# Tasks

Main assigns; workers only append under *Requests*.

## Next actions (main, keep <= 10 lines)
1. Gray-box `L_Fernwick` done and saved (3 districts, studio desk, 4 placeholder hotspot spheres). Next: GameMode + default map, swap spheres for `ALanHotspot` after T5 merge, shrink floor.
2. When T1/T5 finish: review, compile (editor closed or Live Coding), merge. T1 -> then dispatch T2 (`docs/tasks/T2-run-subsystem.md`), T6 (content) can go any time.
3. Main editor work: gray-box level `L_Fernwick` (3 districts as boxes, 4 hotspot spheres, studio desk), GameMode, orbit pawn wiring.
4. Fonts Bungee + Nunito: human downloads (Google Fonts, OFL) into `RawAssets/fonts/` -> main imports.

## Active
| id | agent | task | contract | done when | status |
|----|-------|------|----------|-----------|--------|
| T1 | gameplay | types, rating calculator, LanText, RunView iface, CSV seed data, tests | EventRow, BroadcastInput/Result, Text, RunView | compiles; >= 8 rating tests | dispatched 2026-11-12 00:0x |
| T3 | ui | code-built UMG screens + preview actor | RunView, Text, RunState | compiles; preview covers every screen | dispatched |
| T6 | content | text seed CSVs (names, facts, anchors, days, contracts) | - | CSVs parse, counts match | dispatched |
| T5 | world | hotspot, recon pawn, event player, city mood | BeatPlayback, Hotspot, EventRow | compiles; PlayBeat fires OnBeatFinished | dispatched |

## Queued
- T2 gameplay run subsystem (after T1 merge) · T6 content text seed (brief ready) · T7 text content (headlines/chat/boss/endings, after T6) · T8 city-mood data · T9 asset import script

## Requests (worker -> main)
- _(agent, date)_ need X from Y because Z
- _(gameplay, 2026-11-12)_ main: add to CONTRACTS/`ILanRunView` (I did NOT touch the interface, UI fake would break): `SkipBroadcast()` (Broadcast -> Debrief, UI "skip" button), `GetLockedSlot()` (locked-tone day), `GetContractProgress(float&, float&)` (Debrief bar), `IsPerfectWeek()` (ending bonus line), `GetStolenClip()`. All exist on `ULanRunSubsystem` already.
- _(gameplay, 2026-11-12)_ main/world: `FilmClip(HotspotId)` resolves the id as a grounded event id, so set `ALanHotspot::Id == EventId` in the level. Wire world: `Run->OnBroadcastBeat` -> `Player->PlayBeat`, `Player->OnBeatFinished` -> `Run->NotifyBeatFinished`.
- _(gameplay, 2026-11-12)_ main (config): `DefaultEngine.ini` `[/Script/Engine.Engine] GameUserSettingsClassName=/Script/LiveAtNine.LanSettings` (optional, falls back to CDO) and stage `Content/_Game/Data` as non-UFS (`+DirectoriesToAlwaysStageAsNonUFS=(Path="_Game/Data")`): tables + text CSVs are read from disk.

## Done
- 2026-11-12 L_Fernwick gray-box built via MCP (docs/art/2026-11-12/graybox_v1.png).
- 2026-11-12 T4 tools merged (gen3d/genimg/credits, dry-run OK, reviewed by main: help + dry-run run clean). THIRD_PARTY.md seeded with Bungee + Nunito.
- 2026-11-11 23:00 jam start; project `LiveAtNine` exists (C++ blank).
- 2026-11-11 23:5x B0 docs bootstrap: DECISIONS D1-D8, EDITOR_NOTES, ART 1-3 locked, CONTRACTS v1 (+Text, RunView), agents.json (jam roster), DEVLOG day 0 + day0.html, `Tools/mcp.py` (HTTP MCP client), Build.cs modules. Commit `docs: ...`.

## Devlog posted
- Day 0: no (html at docs/devlog/day0.html; humans post it on itch)
