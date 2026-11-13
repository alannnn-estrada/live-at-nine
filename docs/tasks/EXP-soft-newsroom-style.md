# Experiment: Stylized 3D Newsroom Environment

**Branch:** `exp/soft-newsroom-style`  
**Base:** `develop` at `8753b92`  
**Status:** bounded Edit UI prototype plus a saved Unreal environment pass on a duplicated level. The experiment is still isolated and is not ready to merge into `develop`.

## Goal

Explore the user's clarified direction: make the environment and models more colorful and recognizably detailed, while keeping roughly the current scene density and performance budget. Party Animals is a broad reference for expressive, well-shaped stylized 3D forms only; no character, prop, stage, logo, or layout is copied. **Do not make the environment read as fabric, plush, felt, or clay.** The finish should feel like a polished game render: stylized and tactile, with clear material identity, neither photoreal nor heavily rubbery.

## Concept board

`docs/art/2026-11-12/exp_environment_stylized3d_v3.png` is the current environment direction concept. `exp_soft_newsroom_board_v2.png` and the first board remain as history. All are generated concepts, not UE screenshots or production assets; they do not define final composition, geometry, or palette changes.

## Proposed art direction

- Keep LiveAtNine's city footprint, high three-quarter gameplay camera, newsroom identity, locked palette, live/ticker language, Bungee + Nunito, and Broadcast CRT motif.
- Environment: keep the city footprint and roughly the current element count; add readable construction detail to buildings, roofs, broadcast props, roads, curbs and vegetation. Give each object deliberate shape, colors and material cues (for example, windows and roof edges on buildings, asphalt on roads, visible eyes/markings on animals). Make forms feel designed and caricatured, with a slightly grounded 3D construction and light response. Do not use random decorative primitives or micro-detail as a substitute for a well-made model.
- Materials must read as the material depicted: stone as stone, painted metal as metal, glass as glass, asphalt as asphalt, vegetation as leaves. **No fabric, plush, felt, fur shells, modeling clay, fingerprints, or greasy plastic.** Smooth coated-vinyl remains appropriate only for existing figurines if needed; it is not the environment-wide finish.
- Use material-appropriate stone, wood, metal, glass and greens, with the LiveAtNine palette as controlled accents. Keep the scene colorful like the approved concept, but do not repaint every building coral/pink. Any palette extension stays inside this experiment until the user approves changing `docs/ART.md`.
- UI: keep the existing Edit hierarchy and data, but explore softer card corners, shallower navy outlines, subtle material grain, warm cream surfaces, and gentle depth. Preserve text labels and the high contrast needed to read the board quickly.
- Keep navy outlines as a controlled accent for UI and important silhouettes; avoid a uniform heavy black contour on environment materials.

## Prototype status and review

- The Edit card/slot code experiment is in `LanEditScreen.cpp/.h` only. It adds a restrained offset shadow and top-edge highlight, softens corner radii, and keeps the labels, palette, and interaction layout. An Unreal Editor build succeeded on this branch before the editor was opened.
- UE prototype: duplicated `/Game/_Game/Maps/L_Fernwick` to `/Game/_Game/Maps/L_Fernwick_StylizedExperiment`; only the duplicate is changed. Added isolated material/mesh variants, a colored street/crosswalk pass, two detailed house variants, and visible face details on the existing cat and reporter meshes. The cat now reads as an orange tabby with open eyes, a light muzzle and a pink nose; the reporter has a face, hair/cap and a hand-held microphone. Existing source meshes/materials and `L_Fernwick` remain untouched.
- Editor captures: `docs/art/2026-11-12/exp_environment_pass2_overview.png`, `exp_environment_pass2_city.png`, `cat_front_final.png` and `reporter_front_final.png`. A separate real PIE capture, `docs/art/2026-11-12/broadcast_exp_pass2.png`, shows the CRT, headline and chat over this map. Pass 3 captures are `exp_environment_pass3_detail.png`, `exp_car_detail_close.png`, and `exp_tree_detail_final.png`.
- Pass 3 added two source-authored, multi-material OBJ assets: a city car with painted body, cream roof, blue glass, tires, hubs, wheel arches, lights and trim; and a faceted green tree canopy with rounded leaf clusters. The duplicated map uses the car on the existing parked-car actor and replaces the old tree crown lobes. The cat and reporter retain their readable, object-specific face/color details.
- Added recessed blue windows, pale frames and sills to all nine tower forms, plus a front door, glazed windows and trim to all twelve small house forms in the duplicated city block. This gives the blockout architectural cues while keeping the existing footprint and palette.
- The detailed pass is still a visual prototype: the car silhouette remains deliberately low-poly and the tree crown is stylized/clustered; it needs gameplay-scale review and iGPU profiling before promotion. The 48 facade panels are attached components on the duplicated map only. No production map or shared material was edited.
- `MESHY_API_KEY` was unavailable, so no Meshy model was requested. The pass 3 car, tree canopy, tower facade, and house facade were authored as source OBJ/MTL assets under `SourceArt/SoftNewsroom/` and imported only into the experiment. The untracked `Content/_Game/VFX/M_Sky.uasset` recovery file remains untouched.
- PIE verification from the preceding pass: closed the Automation Testing Log, played Day 1 through Debrief, placed Cat on a Roof and Hurricane, switched the cat card to Cute, and confirmed T26 tone pictograms are visible and interactive. Day 1 ended at rating 29 vs quota 23 (pass); Cat Invasion reached 20/80. All 34 `LiveAtNine` automation tests passed, including `Run.FullWeek` and CityMood tests. Day 2 Broadcast CRT capture is saved; the Day 2 edit preview was 23 vs quota 32. PIE was stopped before pass 3 so the map could be edited. Audio-by-ear and performance remain unchecked.
- Claude's review of v2 is recorded at `docs/art/2026-11-12/artcritic_soft_newsroom_v2.md`: directionally viable with limits, `FIX FIRST`. Environment scores 2.8/5 and fails; UI concept scores 3.6/5 but still needs real PIE validation. The reviewer recommends keeping the actual diorama camera and applying only controlled surface/shadow changes.
- Claude's v3 review is at `docs/art/2026-11-12/artcritic_environment_stylized3d_v3.md`: 3.83/5, direction pass but not ART-ready. That score rates the generated board across style, focus, palette, materials, composition and readability; it is not a score of the user's preference. The user clarified that the goal is element shape language, not added scene detail. Use the existing locked palette and outline, then test a small before/after shape pass in UE without increasing the number of props. The image is a visual aid only; no assets changed.

## Merge decision

Do not merge this branch to `develop` yet. The duplicated level now has object-specific facade, foliage and vehicle detail, but the assets remain a rough prototype and have not been profiled. Next gate: review the new models at gameplay scale, refine the silhouette/material reads based on feedback, and check the iGPU target before promotion. Keep all changes isolated until the user reviews the captures and approves a merge. `master` and `develop` remain unchanged.

## Performance and implementation guardrails

- No groom, fur shells, subsurface profiles, Nanite, Lumen, VSM, or high-resolution photo textures.
- Prototype with representative existing meshes and material-specific details. Prefer silhouette, proportions and readable features over random primitive clutter or a replacement asset kit; keep the scene within iGPU budgets.
- Compare before/after at the same camera and 1280x720; run PIE and verify the laptop iGPU stays at or above the ART.md 30 fps target before expanding the pass.

## Merge gate

This branch is not a production merge candidate yet. The board is for choosing direction; use an isolated in-engine prototype and real UE captures for the merge decision. Merge implementation only if layout/readability, palette, style coherence, and iGPU performance pass. If the concept is rejected, keep the board as a discarded experiment and leave `develop` unchanged.
