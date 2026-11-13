# Experiment: Soft Newsroom Toybox

**Branch:** `exp/soft-newsroom-style`  
**Base:** `develop` at `8753b92`  
**Status:** bounded Edit UI code prototype plus environment concept only. The branch is not ready to merge into `develop`.

## Goal

Test a softer, more tactile presentation across the city and Edit UI while preserving LiveAtNine's own newsroom/retro-TV identity. Party Animals is a reference for softness and readability only; no character, stage, logo, or UI design is copied.

## Concept board

`docs/art/2026-11-12/exp_soft_newsroom_board_v2.png` is the refined direction board. The earlier iteration is retained at `docs/art/2026-11-12/exp_soft_newsroom_board.png`. Both are image-generated concept art, not UE screenshots or production assets; small text and details are illustrative.

## Proposed art direction

- Keep the current palette, toy-city layout, live/ticker language, Bungee + Nunito, and Broadcast CRT motif.
- Environment: soften the geometry with clean bevels and layered toy materials; use a restrained felt/short-velour cue on mascots and broad matte highlights on buildings. Keep the surface smooth and designed; no clay dents, greasy gloss, or realistic fur.
- UI: keep the existing Edit hierarchy and data, but explore softer card corners, shallower navy outlines, subtle material grain, warm cream surfaces, and gentle depth. Preserve text labels and the high contrast needed to read the board quickly.
- Keep outlines as a controlled accent, especially around UI and important silhouettes; do not apply a heavy black contour uniformly to every surface.

## Prototype status and review

- The Edit card/slot code experiment is in `LanEditScreen.cpp/.h` only. It adds a restrained offset shadow and top-edge highlight, softens corner radii, and keeps the labels, palette, and interaction layout. An Unreal Editor build succeeded on this branch before the editor was opened.
- The current level screenshot shows a readable, coherent toy-city base; hard directional shadows and very smooth surfaces are the main contributors to the plasticine feel. The concept board explores softening those cues while retaining ink outlines and the locked palette.
- The environment remains concept-only. No material, mesh, level, or binary asset has been modified. The UE Editor is open; the untracked `M_Sky.uasset` recovery file remains untouched, and a `dotnet.exe` application-error dialog is visible. No PIE verification was attempted in this pass.
- Claude's review of v2 is recorded at `docs/art/2026-11-12/artcritic_soft_newsroom_v2.md`: directionally viable with limits, `FIX FIRST`. Environment scores 2.8/5 and fails; UI concept scores 3.6/5 but still needs real PIE validation. The reviewer recommends keeping the actual diorama camera and applying only controlled surface/shadow changes.

## Merge decision

Do not merge this branch to `develop` yet. The UI source compiled, but its runtime appearance has not been checked in PIE, and the environment direction has no in-engine material prototype. Next gate: after the editor recovery dialog is resolved and memory allows, capture the Edit UI in PIE and make one reversible, isolated material-instance test on a representative building/mascot. Send those real captures through `artcritic`; check the locked palette, text contrast, controlled outlines, and >=30 fps target. If the UI passes but environment does not, promote the UI separately rather than merging the whole experiment.

## Performance and implementation guardrails

- No groom, fur shells, subsurface profiles, Nanite, Lumen, VSM, or high-resolution photo textures.
- Prototype with one cheap material/instance on one representative building and mascot, plus one Edit-screen style pass. Prefer existing meshes, palette, and typography.
- Compare before/after at the same camera and 1280x720; run PIE and verify the laptop iGPU stays at or above the ART.md 30 fps target before expanding the pass.

## Merge gate

This branch is not a production merge candidate yet. The board is for choosing direction; use an isolated in-engine prototype and real UE captures for the merge decision. Merge implementation only if layout/readability, palette, style coherence, and iGPU performance pass. If the concept is rejected, keep the board as a discarded experiment and leave `develop` unchanged.
