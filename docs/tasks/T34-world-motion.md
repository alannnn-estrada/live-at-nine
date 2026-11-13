# T34 world motion: living diorama (agent: world)
Owns: Source/*/World/*.

Goal: the city should feel alive in Recon and Broadcast. Cheap on an iGPU: transform animation on a few actors, no particles heavier than a few dozen sprites, no new lights.

Do:
1. `ALanHotspot`: idle bob (sin, +-12 uu, 1.2 s) and a soft pulse scale 1.0-1.12 on the glow; hover = quick scale-up spring; on click/film = pop burst (scale 1.4 -> 0 with ease) then stay dimmed. Keep collision and click behaviour identical.
2. New component `ULanAmbientMotion` (in World/): when attached to a static mesh actor it applies a gentle sway/bob/spin with a random phase. Let `ALanCityMood` (or a tiny new actor) scan by tag: actors tagged `Sway` (trees) rock +-2 deg, tagged `Bob` (van, blimp) bob 6 uu, tagged `Spin` rotate slowly. Main adds the tags in the level; you provide the code and unit-test the math as pure functions.
3. `ALanCityMood` cats: a small hop (z arc) at random intervals per visible cat, with squash/stretch; ring placement stays.
4. `ALanReconPawn`: smooth ease on pan/zoom (critically damped), a light handheld-camera sway (0.3 deg, 0.15 Hz) during Broadcast focus, and `BeginBroadcastFocus` easing with easeInOutCubic.
5. Event player: event props scale in (0 -> 1 over 0.25 s at the start of a beat) and out at the end.

Check: Editor target builds, suite green (tests for the pure functions). Report files and which tags main must add in the level.
