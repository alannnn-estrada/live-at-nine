# Tasks

Main assigns; workers only append under *Requests*.

## Next actions (main, keep <= 10 lines)
1. Game-target compile OK (build 4). Editor must be CLOSED by the human so main can build the Editor target; then reopen. After that: import CSVs as DataTables (`Content/_Game/Data/*.csv`, row structs FLanEventRow/FLanToneRow/FLanSegmentRow/FLanDayRow/FLanTuningRow), run `Automation RunTests LiveAtNine`, GameMode + default map `L_Fernwick`, replace hotspot spheres with `ALanHotspot`, place `ALanUiPreviewActor`.
2. Human: fonts Bungee + Nunito into `RawAssetsonts\`.
3. T10 reviewer running on all of Source/. T7 content text running. Merge both when done.

## Active
| id | agent | task | contract | done when | status |
|----|-------|------|----------|-----------|--------|
| T7 | content | headlines, chat, boss, endings, tutorial text | Ids and text keys | row counts match | dispatched |
| T10 | reviewer | review of first merge wave | all | findings list | dispatched |

## Queued
- T7 content: headlines/chat/boss/endings text (needs caps from GAME_DESIGN 8) · T8 world: wire event data (Events.csv placeholders: Mesh/Count/Radius...) · T9 tools: import_assets script · T10 reviewer pass on merged T1/T5 · main: DataTable imports from CSV, GameMode + default map, fonts, replace hotspot spheres with ALanHotspot

## Requests (worker -> main)
- _(agent, date)_ need X from Y because Z

## Done
- 2026-11-12 T2 (run subsystem + settings + FullWeek test) and T3b (UI v1.1) merged; main fixed 3 UI compile errors (missing includes, shadowed `Slot`) and the CsvParser include; Game target builds clean (build 4).
- 2026-11-12 T1 (gameplay), T3 (ui), T5 (world), T6 (content) merged. Reports reviewed; open items turned into contract v1.1 (ids, FilmClip/EndRecon).
- 2026-11-12 L_Fernwick gray-box built via MCP (docs/art/2026-11-12/graybox_v1.png).
- 2026-11-12 T4 tools merged (gen3d/genimg/credits, dry-run OK, reviewed by main: help + dry-run run clean). THIRD_PARTY.md seeded with Bungee + Nunito.
- 2026-11-11 23:00 jam start; project `LiveAtNine` exists (C++ blank).
- 2026-11-11 23:5x B0 docs bootstrap: DECISIONS D1-D8, EDITOR_NOTES, ART 1-3 locked, CONTRACTS v1 (+Text, RunView), agents.json (jam roster), DEVLOG day 0 + day0.html, `Tools/mcp.py` (HTTP MCP client), Build.cs modules. Commit `docs: ...`.

## Devlog posted
- Day 0: no (html at docs/devlog/day0.html; humans post it on itch)
