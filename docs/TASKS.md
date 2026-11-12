# Tasks

Main assigns; workers only append under *Requests*.

## Coordination rules (permanent; read first when taking over as main)
- Two main sessions exist (Claude, Codex); the human switches to the other when one runs out of tokens. Only ONE main drives at a time. Before acting, read the last entries below and `git log`; do not redo what is recorded.
- Editor/MCP is owned by the session that has UnrealEditor open. The other session does code, docs and worker dispatch only; it never opens, builds against, or kills the editor unless the human says so.
- Memory is tight (13.8 GB laptop; editor alone is 3-7 GB). No build/PIE/cook/package while another heavy process runs; the Shipping package needs the editor closed. If the system kills a background job for low memory, do not restart it unasked.
- Branches: work on `develop`; `test` = human-test candidates; `main`/`master` untouched unless the human asks. Commits end with the session trailer.
- Log every decision and every verification (or its absence) here, never only in chat.

## Next actions (main, keep <= 10 lines)  [updated 2026-11-12]
0. DONE 2026-11-12 15:30 (user said go, editor closed): Shipping package #1 built from `develop` (`df43eee`+), `Saved/Packages/LiveAtNine_LiveAtNine.zip` = 392 MB, D9 loose-CSV check passed (Events/Days/Ui.csv inside the zip). G2 partly verified: the packaged `LiveAtNine.exe` launches, Title -> Assignment -> Brief render in-game (docs/art/2026-11-12/ship_contract.png, ship_brief.png). NOT yet verified in Shipping: full day, audio, F3/fps. Zip is NOT uploaded; rename to `<TeamName>_LiveAtNine.zip` once the humans know the team name. Note: ZoomPop card description clips at the card bottom in Shipping 1296x759 window.
0b. Editor rebuild succeeded. DirectionalLight was 3.2 lux; saved at 10000 lux. `L_Fernwick` is visibly lit in Editor and PIE. Second full real-click pass: Recon 3/3, Edit preview 34, Debrief 33 vs quota 23, all 3 slips; Cat Invasion 13/80.
1. G1 reached: full day playable in PIE (Title > Contract > Brief > Recon > Edit > Broadcast with feed > Debrief); the last 33/33 automation run predates the new tone-chip pictograms. Current art-review notes: docs/art/2026-11-12/artcritic_round2.txt. Existing `broadcast_r2.png` actually shows Edit; it is not a Broadcast capture.
2. Package #2 is due at G3 (full 7-day run). Rebuild only with editor closed and RAM free; do not restart a killed package unasked.
3. Done: T16 Meshy batch (cat, figurine, car, UFO kept; tower rejected), T17 review, art pass v1, outline PP, decor, audio, card icons, and T20-T23 fixes.
4. T24/T25 are merged and main reviewed their diffs; fixes for the missed label color and CRT hit-testing are applied. PIE confirms readable edit HUD and working Broadcast 2x/Skip over the CRT layer.
4b. T22 replaced unusable fal event icons with code-built card icons; keep the fal images only as marketing candidates.
5. Open: verify T26 pictograms in PIE and rerun automation; verify CityMood runtime response and human audio. Candidate is published on `test`. Current Unreal `Restore Packages` dialog lists an M_Sky autosave; user chose to leave it open. No build, PIE, or cook until the dialog is resolved and RAM is sufficient.
6. Implemented on `develop` and pushed (`0e02e5c`): semi-matte rubber-like art guidance and related contract pictograms; Editor build and manual PIE visual check pass. Promotion to `test` can follow the normal review/push step.

- 2026-11-12 Main (Claude): outline post process (`M_Outline`, depth-edge, blendable on PPV_Look) verified in PIE (docs/art/2026-11-12/recon_outline.png): HUD/hotspots fine; committed. Next: place toy assets in diorama, filmed-hotspot tint, audio, credits. Shipping package still waits for the user's go.
- 2026-11-12 Main (Claude): decor toys placed in L_Fernwick (Deco_toy_cat_sit/figurine_a/car_a on open ground at island edges; docs/art/2026-11-12/deco_v2.png). Credits lines updated (Meshy/fal disclosure, no Kenney/Quaternius). Next: filmed-hotspot tint, audio (SFX synth + hooks), card icons.

## Review T17 follow-ups
- FIXED: CountClips counts Recon clips; ticker reset and Broadcast feed/speed reset are merged and verified by the 33/33 suite + PIE.
- FIXED (T21): LanBalanceTest includes locked-tone/rival constraints; no T17 follow-up remains open.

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
| P1 | tools | create Windows Shipping BuildCookRun + D9 verification wrapper | merged `1a578a0`; first package run killed by low memory |
| T14 | gameplay | balance: Normalizer 26->16, quotas 23/32/36/38/44/48/85, LanBalanceTest | merged |
| T15 | ui | broadcast feed PresentBeat (headline/ticker/chat/meter); main wired GameMode + numbered Chat.csv keys | merged |
| T16 | tools | Meshy batch 1 (6 toy models) | merged `9aacc1a`; 4 assets kept, tower rejected |
| T17 | reviewer | review of T14/T15/hotspot/GetHand | done; findings resolved in T20/T21; verdict FIX FIRST |
| T18 | ui | fix broadcast overlay overlap (headline/chat/ticker) | merged `0e4a27f`; feed follow-up validated in PIE with T20 |
| T19 | gameplay | procedural SFX synth + self-wired hooks (`Source/*/Audio`) | merged; Editor build OK, 33/33 tests; PIE day runs (audible check by humans pending) |
| T20 | ui | reset broadcast feed/speed on phase transition (review follow-up #2) | merged; PIE broadcast shows clean feed (broadcast_t20.png) |
| T21 | gameplay | balance test: locked-tone/rival constraints + title jingle in GameMode | merged; 33/33 tests |
| T22 | ui | code-built card icons | merged; PIE edit_icons.png OK |
| T23 | world | filmed hotspot look (dark ink sphere, no pulse) | merged; PIE recon_filmed_t23.png OK |
| T24 | ui | Edit legibility + Broadcast CRT frame | merged; main review fixed preview label color and overlay hit-testing; second full PIE pass confirmed readable Edit/Broadcast and 2x/Skip |
| T25 | world | hotspot visibility and filmed affordance | merged `93f5fcf`; second full PIE pass confirmed 3/3 hotspot filming and lit diorama |
| T26 | reviewer | review T24/T25 against briefs and ART.md | completed by main after delegated review providers returned no usable report |
| A1 | artcritic | round 1 (FIX FIRST; report docs/art/2026-11-12/artcritic_round1.txt) | done; fixes: T24/T25 (merged by Codex main), ground/props round 2 (Claude, committed `look_r2_*`) |
| T26 | ui | edit chips clip, card text clip, slotted card icons + tone pictograms | merged `c57f4f6`; labels retained with palette-drawn emoji-like icons; PIE + automation verification pending sufficient memory |

| T29 | ui | slotted/hand card overflow (stat labels vs pips, title fit, compact slot) | merged; PIE verified (edit_t29_filled.png): no overlap/clip in slots or hand |
| T28 | ui | tutorial panel moved bottom-right beside the hand; hand card descriptions fit to 3 lines with word-boundary ellipsis | merged; PIE verified (edit_t28_tutorial.png, edit_t28_filled.png) |
| T27 | ui | Day-1 tutorial overlay (5 steps from Tutorial.csv, Next/Skip/Got it, top-center) | merged; Editor target builds; headless `UnrealEditor-Cmd` 33/33 tests pass (includes T26 pictograms); PIE look of tutorial + Edit pending (needs editor) |

## Queued
- Inspect CityMood visual response in PIE; T24/T25 full-day PIE verification is done.
- Shipping package #1 and D9 zip verification wait for the user's go and free RAM.
- Await human approval before implementing Claude's optional Debrief attribution and art polish proposals in `docs/art/2026-11-12/artcritic_round2.txt`.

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

- 2026-11-12 Main (Codex): merged T24/T25. Manual review fixed the `Predicted audience` color and made the Broadcast CRT overlay hit-test invisible; Hurricane anchor text exists in Events.csv. Delegated T26 attempts did not return a usable review. At 08:02, dismissed the dotnet application error and saved the 23-actor `L_Fernwick`; the editor viewport was nearly black, so verify after rebuilding.
- 2026-11-12 Main (Codex continuation): rebuilt Editor successfully, reopened `L_Fernwick`, and verified PIE by real UI input through Day 1 Debrief: 3/3 clips, score 32/quota 23, 3 slips left. Broadcast 2x and Skip worked through the CRT overlay. Title/Edit/overlay text are readable. The 3D scene looked nearly black before the light fix. PIE stopped; no source edits or test rerun.
- 2026-11-12 Main (Codex continuation): fixed the dark world by saving DirectionalLight from 3.2 to 10000 lux. Editor viewport and PIE Recon show the diorama clearly; second full real-click pass reached Debrief (rating 33/quota 23, all 3 slips), after a 34 Edit preview. Broadcast 2x/1x and Skip worked. Edit assignments appeared on the following UI refresh; no code defect reproduced. Day 1 stats: Fear 28 (+8.4), Trust 71 (+0.7), Catness 13 (+3), Buzz 0; Cat Invasion 13/80. CityMood visual response and human audio remain unverified; package/D9 still wait for user go and free RAM.
- 2026-11-12 Main (Codex): opened `LiveAtNine` in UE 5.8 and ran a fresh real-click PIE pass through Day 1 and Day 2 (Title -> Assignment -> Brief -> Recon -> Edit -> Broadcast -> Debrief -> Next Day). Recon advanced at 3/3 on Day 1; both broadcasts and debriefs rendered and Next Day reached Day 2. This sample run missed both quotas (17/23 and 31/32), leaving 1 pink slip; Cat Invasion stayed 10/80, so CityMood threshold visuals remain unverified. No runtime `Error:` or `Fatal error` entries appeared in `Saved/Logs/LiveAtNine.log`; existing warnings are the UE plugin license notice and layout migration. Captures were shown inline for review; no PNG export was written. Edit card descriptions visibly clip at the lower edge.
- 2026-11-12 Main (Codex): created local `develop`, `test`, and protected `master` snapshot branches from the pushed stable baseline; active work is on `develop`. New art direction specifies a subtle soft-touch rubber/coated-vinyl finish and related pictograms for game choices.
- 2026-11-12 Main (Claude): art round 2 in L_Fernwick: floor scaled to 40x so the void is never visible in the recon/broadcast framing, decor toys re-tinted via MI_Pink/MI_Cream/MI_Accent (flat palette + outline), fog density 0.004, vignette 0.35, bloom 0.25. NOTE: my first try (manual exposure + intensity 3.2) made the scene near-black; the Codex main session compensated with 10000 lux; I restored 4.5 lux + auto exposure (see PIE `recon_r2.png`). Sky dome attempt dropped (opaque dome blocks SkyLight; `M_Sky` unused, do not commit). Active branch is `develop` (Codex created it); dispatch merges from the current branch.

- 2026-11-12 Main (Claude): T26 (edit chips/card text) merged into `develop` + short tone keys in Ui.csv; Editor target builds. Test run + PIE check of T26 were stopped by the system for low memory (editor 2.7 GB open); NOT rerun. Pending: run `LiveAtNine` automation tests and a PIE look at the Edit screen (`edit_t26.png`) once RAM is free.
- 2026-11-12 Main (Codex): Claude artcritic round 2 reviewed `recon_r2.png`, `broadcast_r2.png`, and `edit_icons.png`. It found the latter two are Edit captures (no valid Broadcast/CRT shot), Recon composition remains weak, and T26 still needs a fresh PIE check. Claude recommends CityMood visual verification, a concise Debrief attribution line, and tone pictograms only after T26 legibility is verified; report: `docs/art/2026-11-12/artcritic_round2.txt`. Current free RAM is ~0.63 GB with UnrealEditor open; no build or cook started.
- 2026-11-12 Main (Codex): user clarified tone chips should show emoji-like symbols before each Fear/Cute/Outrage/Humor label. Claude reviewed the attached screenshot, explained Unicode emoji are not guaranteed by Bungee/Nunito or the Shipping font fallback, and implemented palette-drawn pictograms (ghost/heart/angry/grin) on `agent/ui`; merged and pushed as `c57f4f6`. PIE and automation remain pending: UnrealEditor is using ~7.05 GB and only ~1.34 GB is free. Its `Restore Packages` dialog lists an M_Sky autosave; user asked to leave the prompt open. Shipping/D9 is authorized; use `LiveAtNine` as a local output label since no formal team name is known.
- 2026-11-12 Main (Codex): at the user's request, pushed `test` to the latest `develop` candidate (`a8c9637`) and published `master` as a remote branch at the existing stable snapshot (`1bbea1f`, same content as `main`). `test` contains unverified tone pictograms; PIE and automation are still pending. `master` was not advanced to development work.

## Human to-do (itch)
- Post `docs/devlog/day0.html` and `docs/devlog/day1.html` as itch devlogs. Images to upload with day 1: docs/art/2026-11-12/recon_outline.png, deco_v2.png, broadcast_toy_v1.png, edit_tones.png.

## Devlog posted
- Day 0: no (html at docs/devlog/day0.html; humans post it on itch)
- 2026-11-12 Main (Claude): COORDINATION: two mains (Claude + Codex) share this repo and one editor. Rule from now: whichever session already has UnrealEditor open owns the editor/MCP; the other does code/docs/worker dispatch only and never opens, builds against, or kills the editor. Claude does NOT touch the editor while Codex's session holds it (RAM 0.8 GB free, editor 6.7 GB). Claude took T27 (Day-1 tutorial overlay, ui worker, docs/tasks/T27) and drafted docs/ITCH_PAGE.md. Humans: only one /goal at a time to avoid double-driving; tell me which session is lead.
- 2026-11-12 Main (Claude): merged T27 (tutorial overlay), added `ui.tutorial.*` keys to Ui.csv, rebuilt Editor target (Succeeded) and ran `LiveAtNine` automation headless via `UnrealEditor-Cmd -nullrhi` with editor closed: 33/33 pass, exit 0 (no editor needed, ~1 GB). Not yet verified visually: tutorial overlay and T26 pictograms in PIE. Editor currently CLOSED; whoever opens it next owns MCP (see Coordination rules).
- 2026-11-12 Main (Claude): editor was idle, user said run the PIE. Merged T28, fixed an ambiguous `CeilToFloat` compile error, Editor target builds. PIE by real clicks, full Day 1: Title > Contract > Brief > Recon 3/3 > Edit (tutorial visible bottom-right, Skip works, card text no longer clipped, tone pictograms OK) > 3 cards placed with tones, predicted 26 > Go Live > Broadcast (CRT frame, headline, chat, ticker, 2x/Skip) > Debrief 28 vs quota 23 PASSED, Cat Invasion 20/80. Captures `docs/art/2026-11-12/edit_t28_*.png`, `broadcast_t28.png`, `debrief_t28.png`. Minor: TRUTH row of a slotted card (MIDDLE) is clipped at the slot bottom. Still unverified: CityMood visible response (Cat 20/80 is below thresholds), audio by ears, F3/fps in Shipping. Editor CLOSED; no PIE running.
- 2026-11-12 Main (Claude): human reported crowded/overflowing slotted card (docs/art/2026-11-12/user_slot_overflow.png) -> T29 merged and verified in PIE. Then played Day 2+ by real clicks and found a BLOCKER: hotspots stayed `bFilmed` after Day 1, so Day 2 Recon had no clickable spots (0/3). Fixed in `ALanGameMode::HandlePhaseChanged` (re-arm all hotspots when Recon starts; main edit, 22 lines in Core/LanGameMode.*). After the fix PIE: Day 2 Recon -> Edit works, FUN tone unlocked + Pigeon Swarm card (edit_day2_fun_unlocked.png), Day 3 Edit (edit_day3.png). A naive scripted run (first 3 cards, Fear) lost all pink slips around Day 5: Pink Slip ending renders (ending_pinkslip.png), Back to Title works; no crash. Headless tests 33/33 before the fix. G3 (win a full 7-day run by hand) NOT yet verified: needs a human or a smarter script. Editor CLOSED.
- 2026-11-12 Main (Claude): headless tests 33/33 with the hotspot fix. Shipping package #2 (`-OutputDirectory Saved/Packages2`) was KILLED by the system for low memory mid-run; no zip. Not restarted (system rule). Restart only when asked and RAM is free (close other apps/sessions; editor is already closed). Package #1 zip (392 MB, Saved/Packages) is the only one that exists and predates T27-T29 and the hotspot fix.
- 2026-11-12 Main (Claude): user asked to free RAM (only Epic Games Launcher was closable; it stayed in tray) and retry. Ran package #2 in the FOREGROUND (background jobs get reaped under memory pressure): SUCCESS, `Saved/Packages2/LiveAtNine_LiveAtNine.zip` 392.4 MB, D9 CSV check passed, includes T27-T29 + hotspot re-arm fix (develop `5eefe14`+). Smoke launch OK (title renders, 2.4 GB). Not yet verified in Shipping: full day, audio, fps. HUMAN: test this zip (or run `Saved/Packages2/Win64Shipping/LiveAtNine.exe`), play a full 7-day run (G3) and write down complaints.
