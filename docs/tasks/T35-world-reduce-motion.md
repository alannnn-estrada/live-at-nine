# T35 world motion honours Reduce Motion (agent: world)
Owns: Source/*/World/*.

Problem: the Settings "Reduce motion" toggle (`LanMotion::ReduceMotion()` in `UI/LanUiMotion.h`, read-only for you) only affects the UI. Camera sway and ambient motion in the world ignore it, which defeats the accessibility purpose.

Do: when `LanMotion::ReduceMotion()` is true:
1. `ALanReconPawn`: no handheld sway; pan/zoom/BeginBroadcastFocus snap or use a very short ease (<= 0.05 s), no overshoot.
2. `ALanHotspot`: no idle bob and no pulse; hover/click/film changes are instant (no pop burst; just dim/hide).
3. `ULanAmbientMotion` (sway/bob/spin) and `ALanCityMood` cat hops: no motion (static at base transform).
4. Event player: props appear/disappear without scale animation.
Read the flag per use (cheap bool) so toggling in Settings takes effect without restart. Keep the pure math functions unchanged; add a test only if you add a pure function.

Check: Editor target builds, suite green. Report files changed.
