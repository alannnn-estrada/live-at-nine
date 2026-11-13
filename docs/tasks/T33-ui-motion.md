# T33 UI motion: premium animations in Slate (agent: ui)
Owns: Source/*/UI/*.

Goal: the UI should feel juicy and polished (toy / TV-news, see docs/ART.md; no new colours). iGPU-friendly: animate transforms and opacity only (render transform, colour alpha), no per-frame allocations, tick only while animating.

Do (reuse one small helper, e.g. ease functions and a spring in a new UI/LanUiMotion.h):
1. Screen transitions: Title/Contract/Brief/Recon HUD/Edit/Debrief fade + slide/scale in over 0.25 s with easeOutCubic; the outgoing screen fades 0.15 s.
2. Buttons: hover = scale 1.05 (spring), press = squash 0.94 then overshoot back; keep the existing focus glow.
3. Edit screen: cards pop in staggered (40 ms) from below, hover lifts a card 6 px with 2 deg tilt, dropping into a slot = snap with a small overshoot and a quick flash; tone chips bounce when selected.
4. Numbers: count-up for score/quota/stats in Debrief and HUD (0.6 s easeOutQuad); meter bars animate to the new value instead of jumping; stamp-in animation (scale 2.0 -> 1.0 with slight rotation) for the PASS/FAIL result.
5. Broadcast overlay: the lower-third/headline slides in from the left with overshoot; ticker keeps scrolling; chat messages pop in.
6. Title: logo gentle bob (sin, 2 px) and a pulsing START prompt.
7. Reduce motion: if `ULanSettings` has no such flag, add `bReduceMotion` (default false); when true all animation durations are 0. Add a Settings toggle with text keys (en required, es optional).

Constraints: all strings through text keys (Ui.csv `en` required; regenerate per UiTextKeys.md). Do not break hit-testing or the existing UI tests.

Check: Editor target builds, suite green. Report files and anything main must verify in PIE.
