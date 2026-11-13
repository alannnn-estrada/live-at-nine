# T42 Realistic event visuals, tornado first (agent: world)
Owns: Source/LiveAtNine/World/*. Do not edit Core (pattern enum, CSV): stay inside the existing `EEventPattern` values and the mesh keys in `MeshByKey`. Do not touch .uasset or run Unreal. Read docs/ART.md (palette, look) and ALanEventPlayer.cpp/.h.

## Problem (user feedback)
"The tornado does not look like a tornado, make it more realistic; same for the other events." Today every event is the same pattern of identical toy meshes (hurricane = a flat swirl of clouds). It must read as the real thing at a glance from the broadcast camera (distance ~2000-3000 uu, district focus), while keeping the toy/flat-colour palette (soft shading, no new textures).

## Required
1. **Tornado (`hurricane`, Pattern Swirl, mesh.cloud)**: main raised Count to 80 in Events.csv. Lay the instances out as a real funnel: tapered cone (narrow at the ground, wide at about 3x the radius at the top, total height ~900 uu), 5-8 stacked layers, each layer a ring of instances rotating at its own speed (lower layers faster), a slight sine sway of the whole funnel axis, the base wandering along the ground; instances flattened/stretched (scale about (1.6,1.6,0.5)) so they read as wisps; darker grey toward the base (a second pool for the dark base if the material has no per-instance tint). Add a flat dust ring at the base (a few big flat low instances) and a debris cloud: ~15% of the instances orbit in a wider, faster, higher spiral and tumble (per-instance rotation). The funnel grows in over the first 15% of the duration and decays over the last 15% (EventScale envelope exists). Reduce Motion = static funnel shape, no rotation.
2. **Flying objects (`flying`, Swirl)**: reuse the funnel helper with a wider, looser cone and tumbling debris (no dust ring).
3. **Other events, same spirit** (branch on `ActiveRow.Id` with small static helpers, one per family; keep UpdatePattern readable):
   - rain / fishrain (Fall): vertical spread across the whole district box (not a ring), stretched along Z for rain (streak ~(0.3,0.3,3)), slight wind slant, drops respawn at the top (loop within the beat).
   - flood (Rise): a wide flat water slab rising plus a few ripples (flat instances expanding), not a column.
   - pigeons (Swirl): a loose flock moving as a group (travelling centre, per-bird offsets, flapping scale), not a funnel.
   - catparade / traffic / crowd (March): instances along a street line with lane offsets, equal spacing, subtle bobbing, no overlap.
   - blackout (Flicker): irregular flicker timing (not a square wave).
   - sinkhole (Stomp): a dark disc sinking into the ground with a lip ring; ufo (Beam): hovering saucer with a gentle wobble and a tall thin beam stack; giantcat (Stomp): bigger slow steps, camera shake only on footfall peaks.
   No per-frame allocations (reuse arrays), one MarkRenderStateDirty per tick as now, instance counts as in the CSV (max 512).
4. Keep `PropScale`, camera shake and Reduce Motion semantics.
5. Add pure headless-testable helpers (e.g. a funnel layout function returning transforms for an alpha) in LanWorldMotion.h/.cpp and extend LanWorldMotionTest.cpp: layer count, radius increasing with height, no NaN, count preserved.

## Report
Files changed, the funnel parameters (so main can tune), what main must check in the editor (screenshot per event at the broadcast camera). Do not run Unreal or builds.
