# Dev log: Live at Nine (working title)

## Extra: Studio broadcast voices (2026-11-14)

- Extended the idempotent voice generator and manifest to include every bilingual line in `Studio.csv`: anchor opens/outros, expert answers, reporter questions, and street interviews. Existing reporter/anchor voice selection, dry-run cost guard, and MP3 fallback remain unchanged.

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


### 17:00-19:00 Art round 3: make the world the star
- **Humans decided:** after reading our honest assessment ("it reads as generic blocks; the pitch is only half delivered") they approved four fixes: a broadcast camera that pushes in on each event, three landmark buildings, windows plus a better composition, and a city that visibly changes with what is aired. The last one is an experiment, kept on its own branch.
- **AI agents:** `world` (Codex) wrote the camera director (`BeginBroadcastFocus` / `EndBroadcastFocus`, slow yaw drift); `main` (Claude) wired it to the broadcast beats, generated three landmarks with Meshy (TV tower, school, harbor lighthouse with crane), imported them with the manifest tool run headless, tinted them with the palette materials and added a world-space window grid to the master toy material through the editor MCP. `world` is now building the experimental "city changes with your stats" system (cats that multiply and grow, fog and vignette that darken with Fear).
- **What worked:** a wide perspective capture showed the landmarks give each district an identity; the camera push-in made rain/cat beats feel like events in a place, not numbers.
- **What failed or surprised us:** (1) the Meshy GLBs could not go through the generic mesh import tool (FBX/OBJ only); the Editor Python import task is what works. (2) The first push-in was too close (event props are small), so we widened it. (3) A sky dome still does not work with our lighting; we left the sky flat. (4) The district centres in the level (x = -2400 / 0 / 2400) differed from the code defaults (+-900), which would have pointed the camera at empty ground if we had trusted the code.

## Day 2 (Nov 13)

### 00:30-02:30 Art round 4: from blocks to a toy city diorama
- **Humans decided:** the user compared an in-engine pass (made by another AI session) against the original concept image and judged it far from the idea: houses were still boxes, the street was not visible and a car floated off the ground. They asked us to rebuild the city to match the concept (branch `exp/diorama-city`).
- **AI agents:** `main` (Claude) cropped the concept image into reference pieces and ran Meshy image-to-3D (HQ building, cafe, shop, TV tower, van, two trees, bench), then Meshy text-to-3D for a second kit (office towers, apartment, house, warehouse, lamp, school, lighthouse). `Tools/build_diorama.py` rebuilds the level from code: stone plinth, asphalt streets with crosswalks and dashed lines, lawns, 20+ placed buildings and props, a periwinkle backdrop. Hotspots moved onto streets and plazas.
- **What worked:** real generated buildings with windows, awnings and rooftop gear read as a place from the Broadcast camera (docs/art/2026-11-12/diorama_v2_broadcast.png); the van and trees came out especially well. Putting the whole city on one plinth with real streets fixed the "floating islands" feeling. Suite still 34/34.
- **What failed or surprised us:** (1) Meshy ignored our polygon target until `should_remesh` was set: the first 3 models were 0.6-2.2M triangles (wasted credits, rejected). (2) Image-to-3D from a single crop invents the hidden sides, so buildings are best seen from the front. (3) Meshy balance is 350, not the 1000 the plan assumed, so generation stopped after this kit.
- **Fear mood boost (Day 2, later):** the max-Fear look was too subtle next to the new city, so fog density, vignette and desaturation were pushed (0.014->0.022, 0.75->0.95, saturation 0.6->0.35). At Fear 100 the whole toy town goes grey-mauve (docs/art/2026-11-12/diorama_fear100.png vs diorama_fear0.png); the automation suite still passes 34/34.
- **Android attempt (Day 2, later):** asked to build for Android. The SDK/NDK are installed, but UAT stops at once with "Missing files required to build Android targets" because the engine install lacks the Android target platform component; needs a Launcher change by the human. Android runtime settings (arm64, Vulkan, landscape) and touch-as-mouse are already committed. Open risk: the project is set up for desktop rendering (Lumen/Substrate), so the mobile look is untested.
- **Sky gradient + bigger event props (Day 2, later):** the backdrop floor now uses `M_FloorGradient` (periwinkle `#7C8CFF` fading to pink `#FF8FB7` along world +X, i.e. towards the top of the Recon view), so the horizon reads as a toy-box sunset instead of a flat colour (docs/art/2026-11-12/diorama_sky_gradient.png). Event props got a `PropScale` of 2.2 on the event player; the Broadcast look of the bigger props is not re-verified yet.
- **Sound and motion pass (Day 2, later):** 24 new sound effects were generated with fal (ElevenLabs sound-effects v2, WAV) and two 32 s music beds with fal Stable Audio 2.5, imported as SoundWaves; the audio subsystem now plays them (pitch variation, crowd and rain beds, a meow when Catness jumps, stamp + bell + applause at Debrief) and keeps the old code synth as fallback. Three workers ran in parallel: gameplay (audio playback), ui (screen transitions, button springs, card pop-in, count-ups, stamp-in, Reduce Motion setting) and world (hotspot bob and pop, tree sway, van bob, cat hops, eased camera, event props scale in/out). A myinstants.com download was considered and rejected: meme clips with unknown rights do not fit the jam credit list. A worker's old experimental commits rode along in its branch and had to be checked; the compile error in the new motion helper (double vs float vectors) was fixed by main. Suite 38/38.
- **Still open:** the flat sidewalk colour (palette has no grey) and performance on the iGPU is not measured yet (about 90 static meshes plus ~20 Meshy models of ~12k triangles each).

## Extra: Android build and a full seven-day run (2026-11-13)
- Android: the reinstalled engine finally had the Android component. UAT then needed NDK 27.2 and JAVA_HOME. First compile failed on a clang-only error (a `/*` inside a doc comment in `LanTables.h`); fixed. Result: a 117 MB arm64 APK (Vulkan, ASTC, Android 10+). Not tested on a device yet.
- Review loop: Codex reviewed the audio/motion code and found three issues (cats stopped hopping because the actor ticked off, Reduce Motion ignored by the ticker/meter, widgets ticking idle). Reduce Motion now also covers the world (camera sway, hotspot bob, trees, cat hops, event props).
- Full week: a scripted real-click PIE run played Day 1 to Day 7 and reached an ending with no crash (docs/art/2026-11-12/g3_full_week_pie.png). The contract ending shown was the failure one; a winning run is still to be played by hand.
- Packaged: Windows Shipping package #5 (444 MB) launches to the title screen.

- Audio levelling: analysing the fal audio showed a 30 dB spread between sounds and some hard clipping, so a small script normalises everything to a common loudness with a peak cap before import. Done by measurement; a human listen is still pending.

- Added idempotent fal generation helpers for bilingual reporter/anchor voices and three music beds. Dry-run safety reports filenames, character count, and estimated cost before any API call; the voice manifest checks missing clips and the eight-second reporter intro window. The fal TTS endpoint currently returns MP3, so the script preserves MP3 output and reports the required external conversion when a WAV response is unavailable.

## Extra: reporters, music and a bigger city (Nov 13)
Feedback after a playtest: the music vanished during Recon, the tornado did not read as a tornado, the city looked like a tabletop model, and the news broadcast felt silent.
- **Music everywhere.** A small music director now crossfades one bed per situation (menu, recon, edit, news, debrief) and keeps the crowd and rain ambience on top. Three new Stable Audio beds: bed_menu, bed_recon, bed_news.
- **A reporter every day.** Each broadcast opens with a different reporter (seven fictional names, English and Spanish) who presents the day's story for eight seconds, then the studio anchor reads the line of every event. Voices are ElevenLabs text-to-speech through fal; the text is ours. 58 short clips, about 4,000 characters in total.
- **A real tornado.** The hurricane is now a tapered funnel of stacked rotating wisps with debris and a dust ring, grey whatever the tone. Rain, flood, pigeons, marches, sinkhole, UFO and the giant cat got their own layouts as well.
- **Not a maquette.** The plinth wall is gone. A runtime city sprawl (instanced streets, detailed buildings next to the board, flat-coloured skyline towers further out) continues to the horizon and the recon camera tilts lower to show it.
- UI: the debrief stamp only appears once the numbers finished counting, the contract cards enter staggered with more air, and the title screen lost its small footer.

## Extra: the city joins the board, events that look like events (Nov 14)
Playtest notes: the surroundings did not feel like part of the city, some events looked like placeholder shapes ("a pigeon swarm" was a ring of spheres), and on day 1 the tutorial could cover the hand cards.
- **One continuous city.** The board edge and the sprawl grid now line up (800 uu blocks + 400 uu streets, the first row of blocks starts flush with the deck), so there is no empty moat. Next to the board the same low-rise Meshy kit continues; further out the skyline boxes got a procedural window facade (world-space window grid, ~1 in 5 lit, palette tints) instead of flat colour. The dark blobs the detailed meshes used to turn into were a missing "instanced meshes" usage flag on the imported materials; the sprawl now re-skins them with its own material.
- **Events built from parts.** Pigeons are real birds in a flock (body, head, elliptical flapping wings, tail; a figure-eight flight path with banking). Fish have a body and a wagging tail fin. Flying objects are tumbling crates, planks and barrels. The UFO hovers above the roofs with a ring-cone beam and a glow on the street (it used to be squashed into a flat disc). The sinkhole is a dark pit on a hazard-orange rim, the flood is blue whatever the tone, rain is many fine streaks, the tornado is a granular grey funnel with a tan dust ring, the giant cat is actually giant and the cat parade is bigger. Events play over their own district (the district centres were 900 uu instead of the real 2400 uu).
- **Tutorial.** The Day-1 tutorial is a column under the spice area instead of an overlay, so it can never sit on top of the cards, whatever the hand size or language.

## Extra: one street grid, a tornado that picks things up (Nov 14)
More playtest notes: events still looked low quality (and some clipped into houses or sank below the map), a tree stood on the avenue, a shop sat across the street, and the generated city did not match the streets of the board.
- **One street grid for board and city.** The avenue (y = 0), two side streets (y = +-1500) and the cross streets (x = +-1500, then every 3000) are the same lines in the hand-built board and in the generated sprawl, at the same heights, so every road runs on past the board edge. The board is now six blocks of three lots each, buildings square to the grid (no random yaw), trees and benches on the sidewalks, hotspots in front of lot centres. `Tools/build_diorama.py` rebuilds it, `World/LanCitySprawl.h` holds the numbers; a new automation test checks that the grid matches.
- **Tornado with consequences.** The funnel is darker and finer, hangs from a storm-cloud deck and drifts down the avenue. Benches, lamps, trees, the news van and the small buildings (tagged `Liftable`) are grabbed as it passes, spiral up around it, tumble and are dropped back where they stood.
- **Real birds and fish.** Two new Meshy models replace the primitive shapes: a pigeon (flock flies back and forth inside the avenue canyon, wings beat by scaling the span) and a fish (tumbles and wriggles while falling).
- **Nothing underground, nothing on a roof.** Toy meshes have a centred pivot and were half sunk into the deck: marching toys (traffic, crowd, cat parade, giant cat) now stand on the road and are scaled to the width of the avenue; the cat sits on the Suburb shop roof; the UFO hovers inside the avenue canyon, above the lamps, with an additive glowing beam instead of stacked grey discs.

## Extra: polish, packages and a full verified week (Nov 14)
- **Tornado and UFO.** The funnel lumps are now flat discs stacked along the cone, so the storm reads as cloud layers instead of a caterpillar of balls. The UFO beam is 24 overlapping additive rings plus a ground glow, which blends into a near-solid light column.
- **Packages.** Windows Shipping packages #15 and #16 (388 MB zip, under the 1 GB limit) and an arm64 APK (117 MB, Vulkan, ASTC). The Shipping build needs unique file-scope names because of unity builds; one clash was found and fixed earlier in the day.
- **Verified by playing the packaged exe.** A scripted run of real mouse clicks played Day 1 to Day 7 of Package #16 and reached an ending with no crash. The automation suite stays at 44 passes and 0 failures.
- **What is still human-only.** Nobody has listened to the audio on speakers yet (levels were checked by measurement only), the APK has not run on a real phone, and the contract-won ending was verified earlier in PIE but not replayed in the package.
- **Credits.** Voices and music are AI-generated with fal (ElevenLabs TTS, Stable Audio) and disclosed on the itch page, in `docs/THIRD_PARTY.md` and in the in-game credits.

## Extra: a real newscast (Nov 14)
- **Phone playtest feedback.** The first Android build with game data showed what the desktop runs hid: a title that did not cover a 20:9 screen, a red sky warning, no way to move the camera by touch, placeholder-looking cats and an empty street.
- **Studio.** The broadcast now opens in a TV studio built from code (navy backdrop, glowing LIVE panel, cream anchor desk with a coral stripe, an expert desk). An anchor model nods and leans while a voiced line plays, the lower third names the speaker, then the show cuts to the street reporter, then to the beats.
- **Expert and street.** The expert beat cuts back to a studio close-up with the expert's own voice (six experts, six voices). The crowd beat sends a reporter and a cameraman to the street and interviews three passers-by, each with a different voice.
- **Sign-off.** After the last beat the show returns to the studio for an outro: a closing line plus a joke tied to the event that was just covered (16 event-specific lines). The studio sits at x=70000, beyond the city's far-cull distance, so it costs nothing while off camera.
- **Generated assets.** Nine static models (cat, three kinds of pedestrian, anchor, expert, reporter, cameraman, soda can) came from Tripo; 106 new voice clips came from fal. Both are AI-generated and disclosed on the itch page and in `docs/THIRD_PARTY.md`.
- **Touch and people.** The recon camera has virtual sticks and pinch zoom on mobile, the SkyAtmosphere actor is removed there, and the street has pedestrians that walk the sidewalks, sit on benches and chat on phones.

## Extra: a living street (Nov 14)
- **Second playtest.** Phone screenshots showed a beige reporter intro, a clipped tutorial, pedestrians frozen mid-road, one grey cat head sticking out of the asphalt, and props that were obviously painted cubes.
- **People.** Eight Tripo pedestrians (woman in a dress, suited man, kid, elder with a cane, jogger, woman with bags, teen, courier) each carry their own texture. They walk the sidewalks with a procedural gait, route around lamp posts and props, and react to the event on screen (run away, stare). Imported glTF materials rendered grey on instanced meshes, so every Tripo model is skinned with one shared textured material.
- **Props.** Flying objects are six kinds (crates, armchairs, bicycles, umbrellas, cones, bins), the flood carries ducks and boats, the crowd event is six different people, and the cat and the blimp are real models. The cat is a four-legged walker, grounded on the roof.
- **Interviews.** The street reporter now stands on a free sidewalk spot with the cameraman beside, and the camera shoots along the street axis from the lowest spot with a clear line of sight, so the passers-by are framed against the city, not a wall.
- **Phone.** The tutorial is an in-flow strip that wraps its text and the cards stay tappable (minimum 56 px height).
- **Credits.** 17 more Tripo models were generated (logged in `docs/TOOLS.md`, listed in `docs/THIRD_PARTY.md`).

## Extra: real walking, clean interviews (Nov 14)
- **Third playtest.** People still slid along the street like objects, walked through the reporter and the cameraman, and some voice lines were cut off.
- **Walk cycles.** Tripo can rig a character and retarget a walk preset, so seven pedestrians were regenerated in an A-pose, rigged and animated (about 55 credits each). They are skeletal meshes with a looping walk whose play rate follows their speed, at most 24 on desktop and 12 on phones.
- **Crew clearance.** Pedestrians now treat the reporter, the cameraman, the interviewee and the walk-in path as obstacles, the crew stands 700 units from the event focus, and the event props are hidden while the street or studio camera is on, so a marching crowd cannot walk through the interview.
- **Voices.** Cue timing used fixed seconds while the clips had their own lengths. Each cue now lasts its clip plus a pause, and the anchor line plays in full before the expert or the interviews start.
- **Leftovers.** Two grey stand-in cubes in the street (trust signs) and a coral box (a microphone stand-in) are gone.

## Extra: standing reporters, no box, steadier walkers (Nov 14)
- **Fourth playtest.** The street reporter looked like he was lying down, the walkers seemed to glitch while walking, and an orange box sat in the road.
- **Upright crew.** The reporter, cameraman and interviewee were rotated to look at a camera 260 to 900 units above them, which tilted the models onto their backs. Characters now use the yaw only.
- **The box.** It was the coral microphone stand-in. The reporter model already holds a microphone, so the box component is removed from the code.
- **Walkers.** The obstacle code searched for a free spot in 70-unit rings every frame, so a walker touching the crew circle could jump sideways and back. It now pushes out of the obstacle continuously.
- **Checked (see the phone entry below for the next round).** The suite passes (58 of 58) and a 16-shot unpackaged playthrough shows the upright reporter and clean interviews. The walking fix is checked only by the tests, not yet by eye on a phone.


## Extra: phone fixes, roof cats, mobile sky (Nov 15)
- **Fifth playtest (phone).** The phone showed red engine text, the glowing clip spots could not be tapped, shadows were pitch black, people still looked like sliding statues, and cats stood inside the street.
- **Red text and black shadows.** The phone renderer has no SkyAtmosphere, so the sky light captured nothing: it printed a warning every frame and lit shadows with black. The phone build now adds a plain gradient sky dome, captures it once, and hides the engine's on-screen messages.
- **Taps.** Mouse click events are unreliable behind the virtual sticks and the targets are small, so a short tap now picks the nearest un-filmed spot on screen. The sticks are hidden after Recon.
- **Cats.** The mood cats used a ring on the ground; they now sit on the roofs of the city buildings, resting on their feet and at one fixed size.
- **Walkers.** Phones now run up to 20 animated walkers and 10 in a crowd, with no animation frame skipping.
- **Checked.** The suite passes (59 of 59) and a desktop run with the phone renderer shows the sky, softer shadows and cats on roofs. Taps and leg motion are still unverified on a real phone.


## Extra: every event on camera, no more teleporting (Nov 15)
- **Sixth playtest and a new QA tour.** The phone report said walkers still did not move their legs, walked oddly and cats lay flat. To see every event we added a development-only command line, `-LanTour=rain,cat,...`, that plays events one after another, and a probe flag, `-LanWalkProbe`, that logs animation time, bone positions and any frame where something jumps. All 16 events were captured on the desktop renderer, and the cat events on the phone renderer.
- **Legs.** The probe shows the walk clip really plays (clip time advances and a limb bone swings about 50 units in 1.5 s). The cause of the frozen legs was an ordering bug: walkers were configured before they were registered, and a single-node animation does nothing until the component is registered.
- **Teleporting.** The probe found 51 jumps in a 90 s run, up to 8205 units in one frame, at the start and end of every event. People walking backwards were re-anchored on the wrong route segment, the flee turn-around flipped direction without mirroring the segment, and the push-out around an obstacle flipped sides. All three are fixed and the same run now shows zero jumps.
- **Road paint was an obstacle.** Every small static mesh counted as an obstacle, including the dashes of the centre line and the crosswalk stripes, so walkers swerved around paint and six of eight traffic cars were hidden. Flat geometry is now walkable and six to eight of the eight cars drive the avenue.
- **Traffic flicker.** Both lanes shared one occupancy list and a blocked car was pushed 380 units ahead every frame (418 jumps in three events). Each lane now has its own list and a car blocked by the van waits hidden.
- **Crowd.** The marchers wrapped from one end of their line to the other, a 1000 unit teleport. They now shrink to nothing near the ends, and they stay hidden until their first placement.
- **Cats.** The event cats were the profile walking model and read as flat. They now use the upright seated cat, tinted tabby, like the roof cats.
- **Blackout.** The event had no visual at all. It now flickers the sun and sky light and restores them afterwards.
- **Checked.** The suite passes (59 of 59). Everything above was verified on the desktop with screenshots or probe logs; taps, leg motion and the new cats are still unverified on a real phone.

## Extra: calmer walking, plate-free cats (Nov 15)
- **Seventh playtest.** The phone showed six things to fix: the seated cat stood on a round base plate, the cat parade still read as horizontal, some cars looked like they drove in reverse, walkers seemed to circle, one Spanish button stuck out of the settings panel, and a pink rectangle sat behind the commentator.
- **Cats.** The Meshy cat came with a disc under it. We cut the disc triangles out of the model file and re-imported it, then shrank the roof and event cats. The parade keeps the upright seated cat and only waddles left and right.
- **Cars.** The taxi model has its nose along local -X (its cabin sits towards +X), so the traffic yaw was inverted and every car drove rear first. The yaw is flipped; the cars are tinted blobs in the broadcast framing, so this one is checked from the model geometry only.
- **Walking.** A new probe measures heading change per distance walked. Straight sidewalks gave about 32 degrees per 100 units and three walkers stood stacked on the same spot. Obstacles were single bounding circles, so a long building swallowed its whole sidewalk and every lamp post was a slalom gate. Obstacles are now rows of small circles, lamp posts are ignored, walkers side-step early and ease back, headings are smoothed, and walkers that share a route start spread along it. The average fell to 14 degrees per 100 units with zero jumps.
- **UI and studio.** The Spanish settings panel is wider so "Reiniciar partida" fits, and the pink chair box behind the expert is gone.
- **Checked.** The suite passes (59 of 59). Phone behaviour of all of this is still unverified.


## Extra: roof cats on real roofs, the teammate's house (Nov 15)
- **Roof cats.** Cats were put at the top of each building's bounding box, so a building with an antenna or spire left its cat floating next to the mast. We exported every city mesh to OBJ, sampled its surface into a height grid, dropped the highest 6% of cells (spires, chimneys, antennas) and kept flat spots on the real roof level. The cats now use those measured spots, one per building first and then the next spot of each building.
- **Walking.** The probe says walkers move at their full speed (speed ratio 1.03 to 1.14) and never jump, so the "stuck" look was the animation: the engine's update-rate optimisation can hold a pose for several frames. It was already off on the phone; now it is off everywhere (only 20 to 24 walkers exist).
- **The teammate's house.** A cafe house with a striped awning, left in `objetosreferencia/` by the other member, is now a city kit piece (`city_dev2cafe`) and appears in the first ring of the generated city. It uses the same textured material as the rest of the kit.
- **Floating blocks.** While checking, the far city showed shops and cafes floating over their own shadow, because the generator lifted every building by a fixed 95 units. It now lifts each kind by its real height.

## Extra: the theme on screen, a front page, a reason for every number (Nov 15)
- **Theme.** "Director's Cut" never appeared in the game. The title now carries a "A DIRECTOR'S CUT" tag under the logo and the daily report is titled "Director's Cut: Day N".
- **Debrief reasons.** The rating calculator now also records, for each audience segment, the tone it liked most and least among the beats you aired, and whether the average Truth was below the neutral line. The Debrief prints one line per segment from that ("Families loved the Cute.", "Skeptics were split on the Fear.", "Skeptics smelled the spin."). A new test checks the numbers by hand.
- **Front page.** The ending is now a newspaper, THE FERNWICK DAILY: your rank as the banner, the ending text, the headline of the strongest beat of each day you aired (built by the same headline generator as the broadcast, so it reads like what the city saw), a PASSED/MISSED tag per day, and the final city stats. The run keeps one small record per aired day to feed it.
- **Small fix.** English headlines ended with "!!" because the template and the reaction both added one. The template no longer does.
- **QA.** Development builds accept `-LanPreview=<screen number>` to open any screen with canned data, which is how the Debrief and the front page were checked on screen.
- **Clapperboard.** When the broadcast starts, a clapperboard pops up: "LIVE AT NINE, DIRECTOR: YOU, TAKE N" and your three beats numbered with their tone ("1. OPEN: Heavy Rain (Fear)"). The stick snaps shut with the stamp thud, then the board fades after about 1.7 s. It plays once per broadcast and with Reduce Motion it just appears and fades.

## Extra: main menu, saved progress, straighter walkers (Nov 15)
- **Main menu.** The pause menu now has MAIN MENU next to Resume and Restart. It stops the day and goes back to the title.
- **Saved progress.** Every day starts from a small local save (contract, seed, day, pink slips, city stats, aired-day records). The title shows CONTINUE: DAY N when a save exists; finishing a run deletes it. The pause screen and the Debrief, Brief and Settings panels now scale down to fit short phone screens, which also fixes the cut-off titles at the bottom of the day-end card.
- **Walkers.** People used to swerve round every tree and lamp, which looked like zig-zagging. Routes are still planned around everything, but the per-frame steering now only reacts to building-sized solids and event blockers, so walkers keep to their straight lane and never walk through buildings.
- **Test.** A new automation test saves, restarts and continues a run on a scratch file (the player's save is never touched by tests).

## Extra: the ghost border and the tree detours (Nov 15)

Two bugs the testers kept pointing at, both with one-line causes.

**Ghost borders.** Every card, panel and button is a rounded box with a thick ink outline. When a screen faded out, or a used card dimmed, the fill went transparent but the outline stayed solid, so empty frames lingered on the Edit screen, the day-end modal and Settings. Slate does not fade a rounded-box outline with the widget unless the brush asks it to (`bUseBrushTransparency`); Unreal's own default styles set it for exactly this reason. We set it in the one function that builds every box.

**Zig-zag walkers.** We had assumed the steering code was the problem and kept tuning it. A probe that logs the nearest obstacle at every detour showed the real cause: street trees. Their mesh bounds are the canopy (about 160 uu across), and the pedestrian code treated that as a solid building, so people swung 100 uu round every tree. People walk under canopies; only the trunk counts now. Measured with the in-game probe: average turning dropped from 12 to 6.6 degrees per 100 uu, where a route with nothing in its way scores 5.6.
