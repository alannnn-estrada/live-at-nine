# T23 Filmed hotspot look (agent: world)

Filmed hotspots look whitish-grey and still read as clickable. Make the state obvious and palette-correct (ART.md): unfilmed = pulsing warm glow (Glow/Accent), filmed = clearly "done": dark Ink-tinted ring, glow 0, smaller scale (~0.7x) and no pulse. Change only `Source/*/World/LanHotspot.{h,cpp}` (and LanReconPawn if needed); tunables as UPROPERTY defaults, material `M_HotspotGlow` params `Glow` (scalar) / `Color` (vector, linear) already exist. Do not launch the editor.
Report: files, values chosen, what main must check in PIE.
