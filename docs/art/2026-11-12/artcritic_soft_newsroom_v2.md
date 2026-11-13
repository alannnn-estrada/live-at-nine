# Artcritic: Soft Newsroom v2

Reviewed `exp_soft_newsroom_board_v2.png` as generated concept art, not as a UE capture. Compared with `docs/ART.md` and the real captures `edit_t29_filled.png` and `r3_broadcast_downtown.png`.

| Criterion | Environment | Edit UI |
|---|---:|---:|
| Style coherence | 3 | 4 |
| Focal point | 3 | 4 |
| Palette | 3 | 3 |
| Lighting/material cues | 2 | n/a |
| Composition | 3 | 4 |
| UI readability | n/a | 3 |
| Average | 2.8 | 3.6 |

**Verdict: FIX FIRST.** The direction is viable with limits. The UI is an incremental softening of the shipped language; the environment should stay a high-angle 3D diorama and test only surface and shadow cues. The concept's side-on camera, broad saturated color blocks, and flat gradients do not demonstrate the actual environment style.

## Highest-impact fixes

1. On the environment prototype, soften hard dark shadows while preserving shape; keep Directional Light tint `#FFE3B0`, periwinkle fill `#7C8CFF`, CSM and the existing no-Lumen/no-VSM constraints. Claude suggested trying Shadow Amount near 0.65 and lifting SkyLight intensity by about 30%; verify the exact light property in UE before changing it.
2. The real ground reads beige. Retint the ground through its master material to the locked mint steps `#8FC4A4`, `#A8D5BA`, `#C6E4CF`; ensure fog does not wash them out. Break up the empty plane with existing palette-matched paths/plots/trees, keeping the same ART shot cameras.
3. Keep palette roles: pink stays focused on cats/Cute, red-orange marks only the key interaction, glow yellow stays on lights. Do not use shadow periwinkle as a sky wash or add purple skyline, dark bush greens, or yellow windows.
4. For UI, remove the concept's lavender double border; retain the code prototype's small offset shadow and use the locked ink outline. Keep the `Pink slips` label. Check disabled POWER/TRUTH contrast at >=4.5:1, chip labels >=14 px, and pips >=12 px at 1280x720.
5. Keep the Broadcast ticker/TV bezel Broadcast-only. Retain procedural scanlines plus slight CRT curvature; no cartoon bezel in Edit.

## Merge gates

- Capture the Edit screen in PIE at 1280x720 and compare against the same shot before the change; verify text contrast, pictogram/pip size, tone fills, selected state, and palette.
- Test one reversible material instance on one building and one mascot; capture the existing Broadcast downtown and suburb shots at the same camera. Pass `ART.md` rubric: each criterion >=3 and average >=3.5.
- Check >=30 fps, draw calls <=~1500, <=6 local lights, and preserve the current no-Lumen/Nanite/VSM settings.
- Keep the prototype reversible in material instances and light/post settings. If only UI passes, promote UI separately; otherwise leave `develop` unchanged.
- Resolve the `M_Sky` recovery state and `dotnet.exe` popup before PIE capture, and check RAM first.

The concept board itself is not mergeable production art. All figures and setting values above are reviewer recommendations, not UE measurements or verified property values.
