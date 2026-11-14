# T63 - world: the "crowd" event uses the animated walkers

Owner: `world` (Source/LiveAtNine/World/LanEventPlayer.* and, only if you need to share code, LanPedestrians.* / LanWorldMotion.*). Do not touch LanStudio*, LanReconPawn*, LanCitySprawl*.

## Problem
In the `crowd` event ("Gran multitud") the people are static Tripo meshes (`pw_*`) in ISM pools that only translate (see the `ActiveRow.Id == CrowdId && bCrowdProps` branches in LanEventPlayer.cpp, kind = piece index % 6). The user said twice that people "only move like objects". Street pedestrians already use rigged, animated skeletal walkers (T60, see docs/tasks/T60-world-skeletal-walkers.md for the assets `rg_*_walk`, pivot at the FEET, +90 deg yaw offset, M_MeshyTex MID skin with the texture `T_<k>_walk`, ReferenceSpeed 120 uu/s, walk anim 2.37 s loop).

## Goal
When the crowd beat plays, the crowd members are the animated walkers:
1. For the first N pieces (N = 12 on desktop, 6 on Android via `#if PLATFORM_ANDROID`), use USkeletalMeshComponent walkers (single-node looping walk anim, random start offset, MID skin) instead of ISM instances. Mapping kind -> walker: 0 rg_man, 1 rg_woman_dress, 2 rg_kid, 3 rg_elder, 4 rg_woman_bags, 5 rg_courier. Remaining pieces (index >= N) keep the current static ISM behaviour.
2. They follow the same per-piece transforms the ISM path already computes (`FrameTransforms[Index]` + ActiveCenter) each tick; set world location/rotation from them. Yaw = direction of travel (derive from the previous position or the pattern's marching direction) plus the +90 deg mesh offset. Scale so the person is ~190 uu tall (the old `PersonScale` logic: kid 0.72 etc. via KindScale; skeletal meshes are 100 uu tall with the pivot at the feet, so no ground lift).
3. Play rate follows the speed of the piece (use the same mapping function as pedestrians: reuse `LanWorldMotion` play-rate helper from T60 if public, otherwise add one there). Standing pieces pause on a standing frame.
4. Create the components lazily when the crowd beat starts, hide/pause them (SetVisibility false, tick off) when it ends or another event starts; never leave them visible. They must also follow ALanGameMode hiding the whole actor (`SetActorHiddenInGame`) — attach them to the event player actor.
5. Reuse code from LanPedestrians (skin helper, mesh/anim paths) instead of copying: make the shared pieces a public static helper (e.g. `ULanPedestriansComponent::ConfigureWalker(USkeletalMeshComponent*, FName Key, float StartOffset)`) if that is the least duplication. No shadows, no collision, `OnlyTickPoseWhenRendered`.
6. Fallback: if a skeletal mesh/anim fails to load, that piece uses the old ISM path.
7. Automation tests must stay green (58 now); add a small pure-function test if you add any maths (e.g. kind->key mapping, N cap).

Report: files changed, the N cap, the yaw rule, what main must check visually (feet skating, facing, scale vs the old crowd, no leftovers after the beat).
