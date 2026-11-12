# Tasks

Main assigns; workers only append under *Requests*.

## Next actions (main, keep <= 10 lines)  [state at usage-limit stop, 2026-11-12 ~00:50]
1. Editor is OPEN (launched by main; allowed, see memory) with the module built from merge wave 1 + T2/T3b. MCP ready (`python Tools\mcp.py`). Automation tests discovered: `LiveAtNine.Rating.*`, `.Run.*`, `.Text.*`. NEXT: run them (`AutomationTestToolset.RunTestsByFilter {"filterExpression":"LiveAtNine"}` then `GetTestResults`), fix failures.
2. Workers running in background (dispatched 00:4x): T2b gameplay (logs `_worktrees\logs\gameplay3.out`), T3c ui (`ui3.out`), T5b world (`world3.out`). When each prints "Committed on agent/<x>": read report, merge `agent/<x>`, build Editor target with editor CLOSED (`Build.bat LiveAtNineEditor Win64 Development -Project=...`; Game target build also works with editor open), reopen editor myself.
3. After merge: regenerate `Content/_Game/Data/Text/Ui.csv` from `UiTextKeys.md` (missing e.g. `ui.broadcast.speed`), import fonts in editor (drag `RawAssets/fonts/*.ttf` to `/Game/_Game/UI/Fonts`, names `Bungee-Regular`, `Nunito-Regular`; no font import tool exists), create GameMode + default map `L_Fernwick`, replace placeholder spheres with `ALanHotspot`, place `ALanUiPreviewActor`, first screenshots.
4. Gate G1 target ~13:00: one full day playable. Then Shipping package #1 (verify CSV staging, D9).

## Active
| id | agent | task | status |
|----|-------|------|--------|
| T2b | gameplay | review fixes (finale scaling, FilmClip EventId, IsPerfectWeek, re-entrancy, no-op events, tests) | dispatched, running |
| T3c | ui | review fixes (contract keys, settings binding, ending perfect line) | dispatched, running |
| T5b | world | hotspot no self-dim, recon pawn tick gating | dispatched, running |

## Queued
- T7 content: headlines/chat/boss/endings text (needs caps from GAME_DESIGN 8) · T8 world: wire event data (Events.csv placeholders: Mesh/Count/Radius...) · T9 tools: import_assets script · T10 reviewer pass on merged T1/T5 · main: DataTable imports from CSV, GameMode + default map, fonts, replace hotspot spheres with ALanHotspot

## Requests (worker -> main)
- _(agent, date)_ need X from Y because Z
- _(gameplay, 2026-11-12)_ main: add to CONTRACTS/`ILanRunView` (I did NOT touch the interface, UI fake would break): `SkipBroadcast()` (Broadcast -> Debrief, UI "skip" button), `GetLockedSlot()` (locked-tone day), `GetContractProgress(float&, float&)` (Debrief bar), `IsPerfectWeek()` (ending bonus line), `GetStolenClip()`. All exist on `ULanRunSubsystem` already.
- _(gameplay, 2026-11-12)_ main/world: `FilmClip(HotspotId)` resolves the id as a grounded event id, so set `ALanHotspot::Id == EventId` in the level. Wire world: `Run->OnBroadcastBeat` -> `Player->PlayBeat`, `Player->OnBeatFinished` -> `Run->NotifyBeatFinished`.
- _(gameplay, 2026-11-12)_ main (config): `DefaultEngine.ini` `[/Script/Engine.Engine] GameUserSettingsClassName=/Script/LiveAtNine.LanSettings` (optional, falls back to CDO) and stage `Content/_Game/Data` as non-UFS (`+DirectoriesToAlwaysStageAsNonUFS=(Path="_Game/Data")`): tables + text CSVs are read from disk.

## Done
- 2026-11-12 T7 content merged (CSV quoting fixed by main), T10 review done (verdict FIX FIRST, findings turned into T2b/T3c/T5b + D9/D10 + contracts v1.2), fonts Bungee/Nunito in RawAssets/fonts, editor target built and editor relaunched with MCP.
- 2026-11-12 T2 (run subsystem + settings + FullWeek test) and T3b (UI v1.1) merged; main fixed 3 UI compile errors (missing includes, shadowed `Slot`) and the CsvParser include; Game target builds clean (build 4).
- 2026-11-12 T1 (gameplay), T3 (ui), T5 (world), T6 (content) merged. Reports reviewed; open items turned into contract v1.1 (ids, FilmClip/EndRecon).
- 2026-11-12 L_Fernwick gray-box built via MCP (docs/art/2026-11-12/graybox_v1.png).
- 2026-11-12 T4 tools merged (gen3d/genimg/credits, dry-run OK, reviewed by main: help + dry-run run clean). THIRD_PARTY.md seeded with Bungee + Nunito.
- 2026-11-11 23:00 jam start; project `LiveAtNine` exists (C++ blank).
- 2026-11-11 23:5x B0 docs bootstrap: DECISIONS D1-D8, EDITOR_NOTES, ART 1-3 locked, CONTRACTS v1 (+Text, RunView), agents.json (jam roster), DEVLOG day 0 + day0.html, `Tools/mcp.py` (HTTP MCP client), Build.cs modules. Commit `docs: ...`.

## Devlog posted
- Day 0: no (html at docs/devlog/day0.html; humans post it on itch)
