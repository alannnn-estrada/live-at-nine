# T60 - world: real walking animation for street pedestrians + dynamic blockers

Owner: `world` (Source/LiveAtNine/World/LanPedestrians.* and LanWorldMotion.* + their tests). Do not touch LanStudio*, LanReconPawn*, LanCitySprawl*.

## Problem (user playtest, twice)
Pedestrians "only move like objects": the ISM pools of static Tripo meshes only translate + bob. The user wants a real walk cycle.

## Assets already imported (main did this; do not edit binary assets)
Seven rigged Tripo walkers, each with a looping walk animation (2.37 s, in place, no root motion), skeletal mesh 100 uu tall with the pivot AT THE FEET (unlike the old static meshes, which had a centred pivot), arms slightly spread:

| key | skeletal mesh | walk anim | skin texture |
|---|---|---|---|
| rg_man | `/Game/_Game/ThirdParty/Tripo/rg_man_walk/SkeletalMeshes/rg_man_walk` | `.../rg_man_walk_Anim` | `/Game/_Game/ThirdParty/Tripo/rg_man_walk/Textures/T_rg_man_walk` |
| rg_woman_dress | `rg_woman_dress_walk` | `rg_woman_dress_walk_Anim` | `T_rg_woman_dress_walk` |
| rg_kid | `rg_kid_walk` | `rg_kid_walk_Anim` | `T_rg_kid_walk` |
| rg_elder | `rg_elder_walk` | `rg_elder_walk_Anim` | `T_rg_elder_walk` |
| rg_jogger | `rg_jogger_walk` | `rg_jogger_walk_Anim` | `T_rg_jogger_walk` |
| rg_woman_bags | `rg_woman_bags_walk` | `rg_woman_bags_walk_Anim` | `T_rg_woman_bags_walk` |
| rg_courier | `rg_courier_walk` | `rg_courier_walk_Anim` | `T_rg_courier_walk` |

Pattern: `/Game/_Game/ThirdParty/Tripo/<k>_walk/SkeletalMeshes/<k>_walk` (+ `_Anim`) and `.../<k>_walk/Textures/T_<k>_walk`.
Imported glTF materials render dark: skin each mesh with a `UMaterialInstanceDynamic` of `/Game/_Game/Core/Materials/M_MeshyTex` (texture param `Tex` = the T_ texture), exactly like the current ISM skinning (`ApplyMeshyMaterial`). M_MeshyTex now has the skeletal-mesh usage flag. Soft-load by path (the Tripo dir is in DirectoriesToAlwaysCook).

## Goals
1. **Walkers use USkeletalMeshComponent + the walk animation** (single-node animation, looping). One component per walker, created in BeginPlay on the owner actor (RegisterComponent), skinned with its own MID. Playback rate scales with walking speed so feet do not skate (`PlayRate = speed / ReferenceSpeed`; pick ReferenceSpeed so a ~100 uu person strides naturally, ~110-130 uu/s; tunable constant). Random start offset per walker (SetPosition) so they are not in sync. Stopped people (idle/phone/watching events) pause the animation on a standing frame (or play with rate 0 at the first frame).
2. Keep the existing behaviour: sidewalk routes, obstacle avoidance, event reactions (flee/watch/gather), per-person variety (scale 0.9-1.1, rotated yaw to walking direction), plaza idles (`AddIdlePerson`) may stay static ISM.
3. Because the new pivot is at the feet, GroundLift for skeletal walkers is 0 (do not apply the bounds-based lift of the old centred meshes). Facing: the mesh's forward axis is -Y in glTF import convention? Check by reading the mesh bounds / a quick test and rotate so people walk facing their direction of travel; state in the report which yaw offset you used and why. Bounds from import: extent X 21, Y 40 (arms spread along Y), so the body faces +/-X: verify.
4. **Budget**: laptop iGPU and phones. Cap skeletal walkers at 24 on desktop and 12 on Android (`#if PLATFORM_ANDROID`), `WalkerCount` clamp respected. Set `VisibilityBasedAnimTickOption = OnlyTickPoseWhenRendered`, disable shadows on the components (`SetCastShadow(false)`), no physics/collision (`SetCollisionEnabled(NoCollision)`), `bEnableUpdateRateOptimizations = true`. Walkers farther than ~6000 uu from the active camera may be hidden.
5. The old static ISM pools may remain as fallback if a mesh fails to load (keep code paths simple; do not keep dead code beyond that).
6. **Dynamic blockers** (new API on ULanPedestriansComponent): `void SetBlockers(const TArray<FVector2D>& Centers, float Radius)` (replace the set) and `void ClearBlockers()`. While set, pedestrians treat each blocker as an obstacle circle (steer around it with the same avoidance as static obstacles) and any pedestrian currently inside a blocker circle at the moment it is set is pushed to the nearest point outside (or re-anchored to its route further along). Pedestrians must never walk through these circles. This is used by the street interview so people stop clipping through the reporter and cameraman. Provide a static accessor so another actor can reach the component: `static ULanPedestriansComponent* Find(const UWorld*)` (find the component on the actor that owns it, e.g. via TActorIterator or a world-level registry).
7. Event reactions must still work with skeletal walkers (fleeing = faster play rate + faster speed, watching = stop and face the focus).

## Tests / verification
- Add/extend automation tests in `LanWorldMotionTest.cpp` or a new `LanPedestriansTest.cpp` (world owns World/*; tests for pure functions only: blocker push-out maths in LanWorldMotion, play-rate mapping). Full suite must stay green (currently 56).
- You cannot run the editor. Compile-check mentally and by building the editor target is main's job. Keep code `#if`-clean for Android (no editor-only headers).
- Report: files changed, the API, the yaw offset and ReferenceSpeed you chose, what main must check visually (feet skating, facing direction, scale vs buildings).
