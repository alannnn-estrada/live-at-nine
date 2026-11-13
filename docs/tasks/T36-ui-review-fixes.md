# T36 UI review fixes from R05 (agent: ui)
Owns: Source/*/UI/*.

1. `LanBroadcastOverlay.cpp` (~124): when `LanMotion::ReduceMotion()` is true, the rating meter snaps to the target (no interpolation) and the ticker does not scroll (static, show start of text; keep it readable/clipped).
2. `LanScreenBase.cpp` (~70): host widgets tick every frame even when nothing animates. Make ticking conditional: only while `Relays`/`Anims` (or any active animation) are non-empty; start ticking again when an animation is queued. Keep behaviour identical otherwise (hover springs, count-ups, transitions must still run). If Slate ticking cannot be toggled per widget in this setup, instead early-out cheaply and report why.

Do not break hit-testing or existing UI tests.

Check: Editor target builds, suite green. Report files and what main must check in PIE.
