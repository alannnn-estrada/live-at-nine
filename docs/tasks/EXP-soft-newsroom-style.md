# Experiment: Soft Newsroom Toybox

**Branch:** `exp/soft-newsroom-style`  
**Base:** `develop` at `8753b92`  
**Status:** visual proposal only; no runtime assets or source changed.

## Goal

Test a softer, more tactile presentation across the city and Edit UI while preserving LiveAtNine's own newsroom/retro-TV identity. Party Animals is a reference for softness and readability only; no character, stage, logo, or UI design is copied.

## Concept board

`docs/art/2026-11-12/exp_soft_newsroom_board.png` is an image-generated mockup based on current Recon and Edit captures. Treat it as a direction board, not a UE screenshot or production art. Its text and small details are illustrative and need a real implementation pass before approval.

## Proposed art direction

- Keep the current palette, toy-city layout, live/ticker language, Bungee + Nunito, and Broadcast CRT motif.
- Environment: soften the geometry with clean bevels and layered toy materials; use a restrained felt/short-velour cue on mascots and broad matte highlights on buildings. Keep the surface smooth and designed; no clay dents, greasy gloss, or realistic fur.
- UI: keep the existing Edit hierarchy and data, but explore softer card corners, shallower navy outlines, subtle material grain, warm cream surfaces, and gentle depth. Preserve text labels and the high contrast needed to read the board quickly.
- Keep outlines as a controlled accent, especially around UI and important silhouettes; do not apply a heavy black contour uniformly to every surface.

## Performance and implementation guardrails

- No groom, fur shells, subsurface profiles, Nanite, Lumen, VSM, or high-resolution photo textures.
- Prototype with one cheap material/instance on one representative building and mascot, plus one Edit-screen style pass. Prefer existing meshes, palette, and typography.
- Compare before/after at the same camera and 1280x720; run PIE and verify the laptop iGPU stays at or above the ART.md 30 fps target before expanding the pass.

## Merge gate

This branch is not a production merge candidate yet. First get human approval on the direction, then implement the bounded material/UI prototype and review real UE captures with `artcritic`. Merge implementation only if layout/readability, palette, style coherence, and iGPU performance pass. If the concept is rejected, keep the board as a discarded experiment and leave `develop` unchanged.
