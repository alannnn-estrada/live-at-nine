# Tasks

Main assigns; workers only append under *Requests*.

## Next actions (main, keep <= 10 lines)  [updated 2026-11-12 ~07:00]
0. Package #1 was KILLED by the system (low memory, 13.8 GB RAM, many agent processes); not restarted. Rerun Tools/package.ps1 -TeamName DevBuild -EngineDir 'C:\Program Files\Epic Games\UE_5.8' only when RAM is free (close extra Claude/Codex sessions, no editor). Editor is closed now.
0b. **COORDINATION (older note):** two main sessions are active (Claude + a Codex one). Shipping package #1 is running (BuildCookRun, ~15-30 min, started 06:24): do NOT open/relaunch the editor or run Build.bat until `Saved/Packages/DevBuild_LiveAtNine.zip` exists or `Saved/Logs` shows BuildCookRun finished. Claude owns the editor + packaging; Codex session: take UI layout (`T16-broadcast-layout`) and worker merges, record each action here before doing it. Task id note: `T16-gen-batch1` (tools, Meshy) is Claude's; layout brief is also named T16 (rename it T18 when merging).
1. G1 reached: full day playable in PIE (Title > Contract > Brief > Recon > Edit > Broadcast with feed > Debrief); 32/32 automation tests pass. Shots in docs/art/2026-11-12/.
2. Shipping package #1 (`Tools/package.ps1 -TeamName DevBuild`) running; then verify D9 loose CSVs in the zip, launch it, check F3 overlay + fps.
3. Done: T16 (Meshy generation from main; codex sandbox blocks sockets) 6 toy models imported to /Game/_Game/ThirdParty/Meshy (cat, figurine, car, UFO good; tower 10k tris + noisy -> not used); T17 review (verdict FIX FIRST, see below). Art pass v1: M_Toy + 8 palette MIs, districts tinted, key/sky light + PP volume.
4. Then: import batch 1 + palette master material + outline PP + lighting (ART.md sec 3) in the editor; artcritic loop; fal icons; audio.
4b. fal icon test (16 event icons) works but every image draws a city backdrop -> not usable as small card icons; keep in RawAssets/fal as itch/marketing art candidates. Card icon = code-built glyph/emoji-free shapes instead (UI worker) or re-prompt with 'on plain white, no buildings'.
5. Open: broadcast ticker overlaps SKIP button; Pause during Broadcast loses the feed; hotspot "filmed" tint looks white.

- 2026-11-12 Main (Claude): outline post process (`M_Outline`, depth-edge, blendable on PPV_Look) verified in PIE (docs/art/2026-11-12/recon_outline.png): HUD/hotspots fine; committed. Next: place toy assets in diorama, filmed-hotspot tint, audio, credits. Shipping package still waits for the user's go.
- 2026-11-12 Main (Claude): decor toys placed in L_Fernwick (Deco_toy_cat_sit/figurine_a/car_a on open ground at island edges; docs/art/2026-11-12/deco_v2.png). Credits lines updated (Meshy/fal disclosure, no Kenney/Quaternius). Next: filmed-hotspot tint, audio (SFX synth + hooks), card icons.

## Review T17 follow-ups
- FIXED by main: CountClips counts all Recon clips; ticker offset reset on new text (uncompiled, build pending).
- DONE (T20): feed reset + 2x speed restore depended on Broadcast being the visible screen (Settings during Broadcast leaves stale state) -> reset on phase transition (ui). OPEN: LanBalanceTest ignores locked-tone/rival constraints (upper bounds).

## Active
| id | agent | task | status |
|----|-------|------|--------|
| T2b | gameplay | review fixes (finale scaling, FilmClip EventId, IsPerfectWeek, re-entrancy, no-op events, tests) | merged `aedc22e` |
| T3c | ui | review fixes (contract keys, settings binding, ending perfect line) | merged `cedaff3` |
| T5b | world | hotspot no self-dim, recon pawn tick gating | merged `60560cd` |
| T11 | gameplay | expose subsystem's skip/complication/contract-progress API through `ILanRunView` | merged `a824a50` |
| T12 | ui | bind broadcast skip, locked slot, stolen clip and contract progress after T11 | merged `a089d95`; Ui.csv regenerated |
| T13 | gameplay | add GameMode bootstrap for UI/run subsystem and wire world delegates | merged `6b403b6` |
| T8 | gameplay | wire optional CityMood to run stats and add threshold tests | merged `679945d`; Game target builds clean |
| T9 | tools | implement manifest-driven importer with dry-run | merged `2f5331e`; help/self-test/dry-run pass |
| P1 | tools | create Windows Shipping BuildCookRun + D9 verification wrapper | merged `1a578a0`; first real run in progress |
| T14 | gameplay | balance: Normalizer 26->16, quotas 23/32/36/38/44/48/85, LanBalanceTest | merged |
| T15 | ui | broadcast feed PresentBeat (headline/ticker/chat/meter); main wired GameMode + numbered Chat.csv keys | merged |
| T16 | tools | Meshy batch 1 (6 toy models) | running |
| T17 | reviewer | review of T14/T15/hotspot/GetHand | running |
| T18 | ui | fix broadcast overlay overlap (headline/chat/ticker) | committed `0e4a27f` via Cursor; review/PIE validation and merge deferred until Shipping cook finishes |
| T19 | gameplay | procedural SFX synth + self-wired hooks (`Source/*/Audio`) | merged; Editor build OK, 33/33 tests; PIE day runs (audible check by humans pending) |
| T20 | ui | reset broadcast feed/speed on phase transition (review follow-up #2) | merged; PIE broadcast shows clean feed (broadcast_t20.png) |
| T21 | gameplay | balance test: locked-tone/rival constraints + title jingle in GameMode | merged; 33/33 tests |
| T22 | ui | code-built card icons | merged; PIE edit_icons.png OK |
| T23 | world | filmed hotspot look (dark ink sphere, no pulse) | merged; PIE recon_filmed_t23.png OK |

## Queued
- Main follow-up: complete a full GUI PIE day; verify UI, recon, broadcast and CityMood; capture first playable screenshots.
- Shipping package #1 and D9 zip verification wait for G1; `Tools/package.ps1` is ready.
- T18 brief: `docs/tasks/T18-broadcast-layout.md`.

## Requests (worker -> main)
- _(agent, date)_ need X from Y because Z
- _(gameplay, 2026-11-12; resolved in `45e238e`)_ T8: place one optional `ALanCityMood` in `L_Fernwick` and fill its `MeshByKey` (Cat, GiantCat, Blimp, TrustSign, FearLayer). GameMode binds the first instance to `OnStatsChanged` when present.
- _(gameplay, 2026-11-12)_ main: add to CONTRACTS/`ILanRunView` (I did NOT touch the interface, UI fake would break): `SkipBroadcast()` (Broadcast -> Debrief, UI "skip" button), `GetLockedSlot()` (locked-tone day), `GetContractProgress(float&, float&)` (Debrief bar), `IsPerfectWeek()` (ending bonus line), `GetStolenClip()`. All exist on `ULanRunSubsystem` already.
- _(gameplay, 2026-11-12)_ main/world: `FilmClip(HotspotId)` resolves the id as a grounded event id, so set `ALanHotspot::Id == EventId` in the level. Wire world: `Run->OnBroadcastBeat` -> `Player->PlayBeat`, `Player->OnBeatFinished` -> `Run->NotifyBeatFinished`.
- _(gameplay, 2026-11-12; config part done)_ main (config): set `GameUserSettingsClassName=/Script/LiveAtNine.LanSettings`; `_Game/Data` was already staged as non-UFS in `DefaultGame.ini`.

## Done
- 2026-11-12 Main (Claude): hotspot click-to-film fixed. Root cause was UI-only: `GetHand()` was empty during Recon so the HUD counter stayed 0/3 although `FilmClip` succeeded. Also: `M_HotspotGlow` (emissive `Color` param) on hotspots, recon camera Distance 1800 -> 3600 (all 3 districts framed). Verified with PIE shots in docs/art/2026-11-12/ (recon_glow, recon_filmed, edit_phase, edit_tones, broadcast1-3).
- 2026-11-12 Main (Codex continuation): PIE confirmed Recon count advances to 2/3 and auto-advances to Edit at 3/3. The pre-T14 run reached Debrief at 25/30 and lost a slip; the later T14 run passed at 37/23 with all slips kept. Latest T15 feed renders, but its headline overlaps chat/ticker. CityMood visual response remains unverified. `M_HotspotGlow` renders yellow and filmed hotspots dim.
- 2026-11-12 Main (Claude, resumed): PIE title screen rendered every glyph as LastResort tofu; root cause UFontFace not usable via FSlateFontInfo(UObject*). Fixed in `LanUiStyle.cpp` (composite font wrapper), Editor target rebuilt, PIE shows Bungee title + subtitle (docs/art/2026-11-12/pie_title_fontfix.png). Next: click through a full day in PIE (Title -> Contract -> Brief -> Recon -> Edit -> Broadcast -> Debrief) and capture shots; floating Message Log tab covers the view (close it).
- 2026-11-12 Main placed `ALanCityMood_0` in `L_Fernwick`, configured Cat/GiantCat/Blimp/TrustSign/FearLayer with Engine basic-shape placeholders, and saved the level; runtime reaction awaits PIE verification.
- 2026-11-12 T8 merged: GameMode applies initial stats and wires optional CityMood to `OnStatsChanged`; threshold automation source compiles. Refreshed GUI PIE starts with `LanGameMode`; CityMood behavior still needs in-game interaction.
- 2026-11-12 P1 package helper merged (`1a578a0`); main added a refusal for non-empty prior archive output. `-Help`, `-DryRun`, and the stale-archive guard self-check pass; no real cook before G1.
- 2026-11-12 Main built `LiveAtNineEditor` in the primary checkout, restarted UnrealEditor, and started GUI PIE. Log confirms `Game class is 'LanGameMode'` and 276 text keys load; first PIE attempt before the Editor build exposed the missing editor module and was stopped.
- 2026-11-12 Main imported Bungee/Nunito via the Editor Python startup switch (the headless commandlet cannot import FontFace without Slate), placed `LanUiPreviewActor` in `L_Fernwick`, and saved the map. Full-day PIE and screenshot review remain open.
- 2026-11-12 Main set the preview actor not to auto-show so it does not cover the real GameMode title screen; refreshed GUI PIE shows `LanGameMode` with 276 CSV text keys. Editor automation rerun: 31/31 passed, including `Run.FullWeek`.
- 2026-11-12 T9 importer merged and trimmed; `--help`, `--self-test`, and `--dry-run` pass against the two-font manifest. Editor Python imported and validated Bungee/Nunito FontFace assets.
- 2026-11-12 Isolated `LiveAtNineEditor` build succeeded with `-NoHotReload -NoHotReloadFromIDE`; headless automation ran 31 tests, 31 passed, 0 failed. `Run.Complications` and all five `CityMood` tests pass.
- 2026-11-12 T13 GameMode merged; global default configured; Game target build succeeds with `-NoUBA -MaxParallelActions=2` (UBA default failed due Windows paging-file allocation).
- 2026-11-12 T2b/T3c/T5b merged; Game target build succeeded. Automation run against the editor's pre-T2b loaded module: 23 passed, 1 failed (`Run.Complications` harness invalid Outer); restart editor and rerun after fixing harness.
- 2026-11-12 T11/T12 merged; `Ui.csv` and `UiPreview.csv` regenerated from `UiTextKeys.md` (78 and 16 rows, duplicate/round-trip checks pass); `LiveAtNine` Game target builds clean.
- 2026-11-12 Main set `GameDefaultMap=L_Fernwick`; replaced four generic hotspot placeholders with six configured `ALanHotspot` actors (rain, traffic, crowd, blackout, flood, cat), added `ALanEventPlayer` with district centers matching the graybox, and saved L_Fernwick.
- 2026-11-12 T7 content merged (CSV quoting fixed by main), T10 review done (verdict FIX FIRST, findings turned into T2b/T3c/T5b + D9/D10 + contracts v1.2), fonts Bungee/Nunito in RawAssets/fonts, editor target built and editor relaunched with MCP.
- 2026-11-12 T2 (run subsystem + settings + FullWeek test) and T3b (UI v1.1) merged; main fixed 3 UI compile errors (missing includes, shadowed `Slot`) and the CsvParser include; Game target builds clean (build 4).
- 2026-11-12 T1 (gameplay), T3 (ui), T5 (world), T6 (content) merged. Reports reviewed; open items turned into contract v1.1 (ids, FilmClip/EndRecon).
- 2026-11-12 L_Fernwick gray-box built via MCP (docs/art/2026-11-12/graybox_v1.png).
- 2026-11-12 T4 tools merged (gen3d/genimg/credits, dry-run OK, reviewed by main: help + dry-run run clean). THIRD_PARTY.md seeded with Bungee + Nunito.
- 2026-11-11 23:00 jam start; project `LiveAtNine` exists (C++ blank).
- 2026-11-11 23:5x B0 docs bootstrap: DECISIONS D1-D8, EDITOR_NOTES, ART 1-3 locked, CONTRACTS v1 (+Text, RunView), agents.json (jam roster), DEVLOG day 0 + day0.html, `Tools/mcp.py` (HTTP MCP client), Build.cs modules. Commit `docs: ...`.

## Human to-do (itch)
- Post `docs/devlog/day0.html` and `docs/devlog/day1.html` as itch devlogs. Images to upload with day 1: docs/art/2026-11-12/recon_outline.png, deco_v2.png, broadcast_toy_v1.png, edit_tones.png.

## Devlog posted
- Day 0: no (html at docs/devlog/day0.html; humans post it on itch)
