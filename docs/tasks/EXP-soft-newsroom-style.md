# Experiment: Stylized 3D Newsroom Environment

**Branch:** `exp/soft-newsroom-style`  
**Base:** `develop` at `8753b92`  
**Status:** bounded Edit UI code prototype plus revised environment art direction. Environment concepts are not UE assets; the branch is not ready to merge into `develop`.

## Goal

Explore the user's clarified direction: improve how existing environment elements are shaped, while keeping roughly the current scene density and detail budget. Party Animals is a broad reference for expressive, well-shaped stylized 3D forms only; no character, prop, stage, logo, or layout is copied. **Do not make the environment read as fabric, plush, felt, or clay.**

## Concept board

`docs/art/2026-11-12/exp_environment_stylized3d_v3.png` is the current environment direction concept. `exp_soft_newsroom_board_v2.png` and the first board remain as history. All are generated concepts, not UE screenshots or production assets; they do not define final composition, geometry, or palette changes.

## Proposed art direction

- Keep LiveAtNine's city footprint, high three-quarter gameplay camera, newsroom identity, locked palette, live/ticker language, Bungee + Nunito, and Broadcast CRT motif.
- Environment: keep the current number and arrangement of city elements; improve their shape language. Give buildings, roofs, the broadcast tower, roads, curbs, trees and props clearer silhouettes, better proportions, deliberate bevels, recessed windows and a few readable structural layers. Make forms feel designed and caricatured, with a slightly more grounded 3D construction and light response. Do not add extra prop density or micro-detail as a substitute for better shapes.
- Materials must read as the material depicted: stone as stone, painted metal as metal, glass as glass, asphalt as asphalt, vegetation as leaves. **No fabric, plush, felt, fur shells, modeling clay, fingerprints, or greasy plastic.** Smooth coated-vinyl remains appropriate only for existing figurines if needed; it is not the environment-wide finish.
- Use natural stone, wood, and greens as material values, with LiveAtNine palette colors as controlled accents. Do not repaint every building coral/pink or introduce off-palette values. Preserve the locked ART palette until the user approves any palette revision.
- UI: keep the existing Edit hierarchy and data, but explore softer card corners, shallower navy outlines, subtle material grain, warm cream surfaces, and gentle depth. Preserve text labels and the high contrast needed to read the board quickly.
- Keep navy outlines as a controlled accent for UI and important silhouettes; avoid a uniform heavy black contour on environment materials.

## Prototype status and review

- The Edit card/slot code experiment is in `LanEditScreen.cpp/.h` only. It adds a restrained offset shadow and top-edge highlight, softens corner radii, and keeps the labels, palette, and interaction layout. An Unreal Editor build succeeded on this branch before the editor was opened.
- The user clarified that cloth/felt softness was the wrong interpretation. The current environment screenshot has simple forms and hard shadows; the new proposal adds moderate 3D construction/material detail without a cloth-like surface.
- The environment remains concept-only. No material, mesh, level, or binary asset has been modified. The UE Editor is open; the untracked `M_Sky.uasset` recovery file remains untouched, and a `dotnet.exe` application-error dialog is visible. No PIE verification was attempted in this pass.
- Claude's review of v2 is recorded at `docs/art/2026-11-12/artcritic_soft_newsroom_v2.md`: directionally viable with limits, `FIX FIRST`. Environment scores 2.8/5 and fails; UI concept scores 3.6/5 but still needs real PIE validation. The reviewer recommends keeping the actual diorama camera and applying only controlled surface/shadow changes.
- Claude's v3 review is at `docs/art/2026-11-12/artcritic_environment_stylized3d_v3.md`: 3.83/5, direction pass but not ART-ready. That score rates the generated board across style, focus, palette, materials, composition and readability; it is not a score of the user's preference. The user clarified that the goal is element shape language, not added scene detail. Use the existing locked palette and outline, then test a small before/after shape pass in UE without increasing the number of props. The image is a visual aid only; no assets changed.

## Merge decision

Do not merge this branch to `develop` yet. The UI source compiled, but its runtime appearance has not been checked in PIE; the environment has no in-engine 3D prototype. Next gate: after the editor recovery state and error dialog are resolved and memory allows, capture the Edit UI in PIE and make a reversible shape pass on a few existing representative meshes/material instances. Keep the scene density and locked palette. Review same-camera before/after captures with a rubric that explicitly scores shape language separately from detail density; check style, palette, readability, and >=30 fps. If the UI passes but environment does not, promote the UI separately.

## Performance and implementation guardrails

- No groom, fur shells, subsurface profiles, Nanite, Lumen, VSM, or high-resolution photo textures.
- Prototype with a few representative existing meshes and the existing palette. Prefer silhouette, proportions, bevels and material response over extra props, textures or a replacement asset kit; keep the scene within iGPU budgets.
- Compare before/after at the same camera and 1280x720; run PIE and verify the laptop iGPU stays at or above the ART.md 30 fps target before expanding the pass.

## Merge gate

This branch is not a production merge candidate yet. The board is for choosing direction; use an isolated in-engine prototype and real UE captures for the merge decision. Merge implementation only if layout/readability, palette, style coherence, and iGPU performance pass. If the concept is rejected, keep the board as a discarded experiment and leave `develop` unchanged.
