# T25 Hotspot affordance (agent: world)

From artcritic round 1 (fix 2). Only `Source/*/World/LanHotspot.{h,cpp}`, no editor. Current: unfilmed glows weakly (reads as a grey ball in screenshots); filmed = near-black sphere (reads as a hole).
- Unfilmed: much stronger emissive (Glow scalar up to ~4 so bloom picks it up; keep Color Glow `#FFF27A` linearised), pulse scale 1.0-1.15 at ~2 Hz (scale pulse, not only Glow).
- Filmed: not dark. Cream `#FFF6E5` sphere (smaller, ~0.7x) with Accent `#FF5A3C` tint ring if you can do it with a second small mesh component using engine basic shapes (torus/cylinder), otherwise a flat Accent-coloured sphere; no pulse, glow ~0.
- Keep all values as UPROPERTY defaults. Colours as linear versions of the ART.md hexes.
Report: files, values, what main checks in PIE.
