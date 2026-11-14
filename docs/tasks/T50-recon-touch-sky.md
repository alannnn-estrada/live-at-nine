# T50 Recon camera on touch + no SkyAtmosphere warning on Android (agent: world2)
Owns: `Source/*/World/LanReconPawn*`, `Source/*/World/LanCitySprawl*`.

Phone playtest (APK #17): **the recon camera cannot be moved at all.** `LanReconPawn::RegisterInputMappings` only maps right/middle mouse, shift, MouseX/Y and the wheel. On Android the engine shows its default virtual joysticks (Config/DefaultInput.ini `DefaultTouchInterface=DefaultVirtualJoysticks`, left stick = Gamepad_LeftX/Y, right stick = Gamepad_RightX/Y) but nothing listens to them. Taps already work (`bUseMouseForTouch=True` on Android).

Do:
1. Left stick pans the focus point (same speed/limits as middle-mouse pan, relative to the camera yaw); right stick orbits (yaw X, pitch Y, same limits as right-mouse orbit). Register `Gamepad_LeftX/LeftY/RightX/RightY` axis mappings with new axis names; keep every existing mouse binding untouched. Dead zone ~0.1; frame-rate independent (scale by DeltaSeconds).
2. Zoom on touch: bind `EKeys::Gesture_Pinch` to the existing zoom handler if it fires on Android. The default joystick interface has no buttons, so ALSO add a fallback: while BOTH sticks are held at once, vertical movement of the right stick zooms instead of pitching (document it in a code comment). Keep both if pinch works.
3. Android only (`#if PLATFORM_ANDROID || PLATFORM_IOS`): at BeginPlay destroy every `ASkyAtmosphere` actor in the world, because the mobile renderer prints a red on-screen error every frame ("On mobile the SkyAtmosphere component needs a mesh with a material tagged as IsSky..."). Do not touch desktop behaviour.
4. Pure helpers (stick -> pan/orbit deltas, dead zone) in a function in `LanReconPawn.h/.cpp` or `LanWorldMotion`, with a small automation test in `Source/*/World/LanWorldMotionTest.cpp`.

You cannot build; keep it compiling by careful reading. Report: files changed, what main must verify on the phone.
