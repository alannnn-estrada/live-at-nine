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
| B1 | main | compile check of merged T1/T3/T5 (Game target build via Build.bat; editor is open) | - | 0 errors | build 2 running (build 1 failed: CsvParser include, fixed) |
| T2 | gameplay | `ULanRunSubsystem`, ULanSettings, full-week test | RunState, RunView v1.1 | tests pass | dispatched |
| T3b | ui | adapt to contract v1.1 (FilmClip/EndRecon, ids, clear slot, 2x) | RunView v1.1 | compiles | dispatched |

## Queued
- T7 content: headlines/chat/boss/endings text (needs caps from GAME_DESIGN 8) · T8 world: wire event data (Events.csv placeholders: Mesh/Count/Radius...) · T9 tools: import_assets script · T10 reviewer pass on merged T1/T5 · main: DataTable imports from CSV, GameMode + default map, fonts, replace hotspot spheres with ALanHotspot

## Requests (worker -> main)
- _(agent, date)_ need X from Y because Z

## Done
- 2026-11-12 T1 (gameplay), T3 (ui), T5 (world), T6 (content) merged. Reports reviewed; open items turned into contract v1.1 (ids, FilmClip/EndRecon).
- 2026-11-12 L_Fernwick gray-box built via MCP (docs/art/2026-11-12/graybox_v1.png).
- 2026-11-12 T4 tools merged (gen3d/genimg/credits, dry-run OK, reviewed by main: help + dry-run run clean). THIRD_PARTY.md seeded with Bungee + Nunito.
- 2026-11-11 23:00 jam start; project `LiveAtNine` exists (C++ blank).
- 2026-11-11 23:5x B0 docs bootstrap: DECISIONS D1-D8, EDITOR_NOTES, ART 1-3 locked, CONTRACTS v1 (+Text, RunView), agents.json (jam roster), DEVLOG day 0 + day0.html, `Tools/mcp.py` (HTTP MCP client), Build.cs modules. Commit `docs: ...`.

## Devlog posted
- Day 0: no (html at docs/devlog/day0.html; humans post it on itch)
