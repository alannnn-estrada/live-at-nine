# Dev log: Live at Nine (working title)

## Day 0 (pre-jam, Nov 11)
**Declared before the jam (Epic MegaJam rule: declare earlier prompts, scripts, assets). No game code and no game assets existed before jam start (Nov 11, 23:00 Mexico City = Nov 12, 00:00 ET).**
- Concept brainstorm (human + Claude) and two planning documents written before the jam: `docs/JAM_PLAN.md` (process, agents, tools, schedule) and `docs/GAME_DESIGN.md` (pitch, loop, rating model, content caps).
- Agent scaffolding reused from earlier work: `AGENTS.md`, `agents.json`, `agents/*.md`, hub scripts `dispatch.ps1`, `main.ps1`, `new-project.ps1`, `jam-setup.ps1`, `devlog2html.py`. Generic, not game-specific.
- Prototype project(s): a generic tycoon/incremental test, not reused as game content. Its helper scripts (MCP client, screenshot, Sketchfab pipeline, packager) are not on disk any more, so they are rewritten from scratch during the jam.
- Empty Unreal Engine 5.8 C++ project `LiveAtNine` created from the Blank template; Unreal MCP plugins enabled. Nothing game-specific.

## Day 1 (Nov 12)
<!-- entries are appended as the day progresses -->
### 23:00-00:15 Kickoff and first parallel wave
- **Humans decided:** nothing new; D1-D6 from the pre-jam plan were applied. D7/D8 (tools rewritten from scratch, cursor as last fallback) were main's calls.
- **AI agents:** `main` (Claude Sonnet 5.5) wrote DECISIONS, CONTRACTS v1, art bible sections 1-3, agent roster and 6 task briefs, then dispatched four workers in parallel in separate git worktrees: `gameplay` (Claude Sonnet, rating core + text registry + CSV data + tests), `ui` (Claude Sonnet, 10 code-built UMG screens), `world` (Codex, hotspot / orbit camera / event player / city mood), `tools` (Codex, Meshy + fal + credits scripts), later `content` (Codex, text keys). All five reported back within minutes.
- **What failed or surprised us:** (1) Unreal rewrote our `.uproject` on first open and silently dropped 5 MCP toolset plugins, so the MCP server answered but exposed only one toolset; fixed by restoring the plugin list and a full editor restart. (2) Claude Code's own MCP connection failed because the session started before the editor was listening; we wrote a 70-line stdlib MCP client (`Tools/mcp.py`) and drove the editor with it. (3) The MCP toolsets have no "create level"/"save level" tool and `AssetTools.duplicate` of an engine map reported success while creating nothing, so a human had to click File > New Level once. (4) The prototype helper scripts promised by the plan no longer existed on disk.
- **Numbers:** 4 branches merged, ~5.4k lines of C++ written by agents, 0 lines compiled at the time of the merge (compile check in progress).
- **Screens:** gray-box diorama `docs/art/2026-11-12/graybox_v1.png` (3 districts, studio desk, hotspot spheres, built by `main` through MCP calls).

- Added dependency-free Meshy and fal asset-generation helpers with dry-run modes, plus a credits generator that creates the third-party catalogue on first use. No network requests or credits were used during implementation.
- **T9 asset importer:** added `Tools/import_assets.py` driven by `docs/ASSETS.csv` (name,source,license,url,target_path). Stdlib `--dry-run` validates every source file, prints deterministic IMPORT plan + CREDIT add/skip lines (dedupe by name, URL, or stem against `docs/THIRD_PARTY.md`), and never writes. Real import path uses `unreal.AssetImportTask` with `replace_existing=False` and skips existing destination assets; outside the Unreal Python runtime it exits with a clear error (main owns editor imports). `--self-test` covers malformed columns, empty fields, duplicate names, and credit planning. Current manifest: Bungee-Regular + Nunito-Regular TTFs under `RawAssets/fonts/` → `/Game/_Game/UI/Fonts`. Learned: prototype `ue_import_glb.py`/`sfpipe.py` are gone; one AssetImportTask wrapper replaces them. Font `.ttf` factory class name is report-only — editor must confirm Font Face import via AssetImportTask or manual Font Editor.
- **P1 package helper:** rewrote `Tools/package.ps1` from scratch (prototype packager gone, D7). Win64 Shipping `BuildCookRun` wrapper: cook/build/stage/pak/archive → `<TeamName>_LiveAtNine.zip`, refuse overwrite, reject >1 GB, then verify D9 loose CSVs in the zip (`Content/_Game/Data/Events.csv`, `Days.csv`, `Text/Ui.csv`). `-TeamName` required (never guessed); `-EngineDir` or env `UE_ENGINE_DIR` required for a real run (no silent default; DryRun can hint `C:\Program Files\Epic Games\UE_5.8` when RunUAT.bat is there). `-DryRun` prints the exact UAT command and paths without cooking. Real cook deferred until G1. Learned: NonUFS staging is already in `DefaultGame.ini`; the packager's job is to fail the zip if those loose files did not land in the archive.

### 12:00 First full playable day (gate G1 in sight)
- **What worked:** one complete day now runs in the editor: Title, contract pick, Brief, Recon (film 3 clips by clicking hotspots), Edit (cards into Open/Middle/Close, tone per slot, live predicted rating), Broadcast (events play on the diorama), Debrief with stats and the boss line. Screens: `docs/art/2026-11-12/recon_glow.png`, `edit_phase.png`, `broadcast2.png`.
- **What failed first (honest list):** (1) every glyph rendered as boxes: a `UFontFace` cannot be handed to `FSlateFontInfo` directly, it has to be wrapped in a composite font. (2) The recon camera looked up from under the floor: in Unreal a positive pitch looks up, so the orbit camera needs a negated pitch. (3) Clicking a hotspot "did nothing". We instrumented the click path with logs and found the hotspot, game mode and `FilmClip` all worked; the HUD counter read the card hand, which is empty during Recon. One line in `GetHand()` fixed it. Lesson: log each hop before suspecting the engine.
- **Still rough:** the day-1 quota (30) was missed by a natural hand (rating 23), so tuning is next; the broadcast lower-third is empty; hotspots and events are placeholder spheres until the art pass.

### T16 Generated asset batch 1 (2026-11-12)
- Updated `Tools/gen3d.py` to use Meshy preview GLBs only; the refine step is intentionally skipped for this low-poly batch.
- Ran dry-runs for all six planned toy models with the locked warm cream/navy/red-orange/pink prompt prefix and a 3,000-triangle target.
- The first real request (`toy_tower_a`) stopped immediately with `WinError 10013` because this environment does not permit the outbound socket. No Meshy task was created, no credits were reported, and no files were produced. The remaining five generations were not attempted.

### 06:00-08:00 Balance, broadcast feed, first art pass
- **Humans decided:** nothing new this block.
- **AI agents:** `gameplay` (Claude Sonnet) wrote a brute-force balance test and re-tuned quotas (day 1: 30 to 23; finale 60 to 85) after our own first playthrough missed day 1; `ui` (Claude Sonnet) built the broadcast feed (templated headlines, ticker, segment chat bubbles, animated rating meter) that was blank in the first full run; a Codex `reviewer` flagged four issues (we fixed the Recon clip counter bug it found). `main` merged, wired the feed to the beat event, and did the editor work.
- **Art pass v1 (by `main` through MCP):** one master toy material `M_Toy` (colour + tone tint parameters) with eight palette instances taken straight from `docs/ART.md`, districts re-tinted, a warm key light, cool sky light and an unbound post volume. Result: `docs/art/2026-11-12/recon_palette.png`, `broadcast_toy_v1.png`.
- **Generated assets:** six Meshy text-to-3D toys (cat, figurine, taxi, UFO, house, tower). The cat, figurine and taxi are good (1.5-2k triangles for cat/figurine); the tower came out noisy at 10k triangles so we kept grey boxes there. Meshy returns untextured previews, which is perfect for us: we tint them with the palette materials. 16 fal event icons were also generated, but every image drew a city backdrop, so they are unusable as small card icons (kept as possible marketing art).
- **What failed or surprised us:** (1) the Codex worker sandbox blocks outbound sockets (`WinError 10013`), so image/3D generation had to run from `main`. (2) The first Shipping package was killed by the OS for low memory (13.8 GB RAM, several agent sessions running); it will be re-run with other sessions closed. (3) Imported materials looked dark brown inside the instanced-mesh pools until the master material was flagged "used with instanced static meshes".
- **Numbers:** 32 automation tests passing; day-1 natural hand now rates 35-37 against quota 23.


### 08:00-10:00 Outline, decor, sound, card icons
- **Humans decided:** nothing new this block.
- **AI agents:** `main` (Claude) added a depth-edge outline post-process (`M_Outline` on the post volume) and placed three generated toys (cat, figurine, taxi) on open ground between the islands; `gameplay` (Claude Sonnet) wrote a procedural sound-effect synth (no audio files: sine/square/noise with envelopes, bound to game events) and extended the balance test with the locked-tone and rival-clip rules; `ui` (Claude Sonnet) made the feed reset on phase changes and drew code-built card icons (shapes only); `world` (Codex) gave filmed hotspots a clear "done" look (small dark ink sphere, no pulse).
- **What worked:** the outline gives the diorama its toy-box look at no asset cost (`docs/art/2026-11-12/recon_outline.png`, `deco_v2.png`); icons from plain shapes read better than the generated images did (`edit_icons.png`). 33 automation tests pass.
- **What failed or surprised us:** the generated house mesh sat tilted on the ground, so we cut it rather than spend credits on a re-roll. We cannot hear the synthesized sounds from the build tool, so they still need a human listen.

### 15:00-15:35 First Shipping package
- **Humans decided:** gave the go for the first Shipping package and closed the editor for it.
- **AI agents:** `main` (Claude) closed the editor, then ran `Tools/package.ps1` (UE 5.8 BuildCookRun, Win64 Shipping). Build, cook, stage and pak took 5 min 45 s; the zip is 392 MB and the script confirmed the three loose CSV files (events, days, UI text) are inside it.
- **What worked:** the packaged `LiveAtNine.exe` starts on the dev laptop; Title, contract pick and the Day 1 brief render, including the lit 3D diorama behind the UI (`docs/art/2026-11-12/ship_contract.png`, `ship_brief.png`).
- **What failed or surprised us:** the first attempt on this day had been killed by low memory because the editor and two agent sessions were open at once; with the editor closed it ran without trouble. One card description (ZoomPop) clips at the card's lower edge in the smaller window. We have not yet played a full day, or measured fps, in the Shipping build.

### 16:00-16:45 Day 2 groundwork and second Shipping package
- **Humans decided:** asked for the card overflow to be fixed and for package #2 for their own playtest; asked an honest read on fun and on the look of the 3D diorama.
- **AI agents:** `ui` (Claude Sonnet) shipped the Day-1 tutorial, then two layout passes (tutorial placement, measured card text fit, stat labels that can no longer overlap their pips). `main` (Claude) played Day 2-5 by scripted real clicks and found that hotspots stayed filmed after Day 1, so Day 2 recon was unplayable; fixed in the game mode.
- **What worked:** Humor unlocks on Day 2 with new cards; the Pink Slip ending and Back to Title work; 33/33 headless automation tests; package #2 built and launches.
- **What failed or surprised us:** the Day 2 blocker slipped through every earlier test because tests never played a second day with the real level. Package #2 was killed once by low memory and succeeded when run in the foreground with other apps closed.
- **Honest status:** nobody has won a full 7-day run by hand yet, and the 3D diorama still reads as generic blocks; the next art round targets the broadcast camera and a visibly changing city.

