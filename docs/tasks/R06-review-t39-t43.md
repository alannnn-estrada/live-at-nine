# R06 Review of T39-T43 (agent: reviewer, read-only)
Review `git diff 791e680..develop -- Source Content/_Game/Data Tools` (new music director + voice playback + intro delay in Audio/Core, reporter intro + stamp + contract/brief animation in UI, event visuals in World/LanEventPlayer + LanWorldMotion, ALanCitySprawl + recon camera).

Look for real defects only, ranked by severity, each with file:line, failure scenario and a one-line fix:
- crashes / null derefs / dangling timers (GameMode intro timer vs SkipBroadcast, phase change, Unwire, PIE end), UObject lifetime of the audio components during crossfades
- logic bugs in the music director (bed restarted on every phase change, ducking never restored, volume setting ignored), voice asset name building and language fallback
- stamp / contract / intro UI: clipping in Spanish, tracks that never end, Reduce Motion not honoured
- event visuals: out-of-range instance indices, instance counts, per-frame allocations, Reduce Motion
- ALanCitySprawl: instance budget, culling, degenerate block grid, anything that can place geometry on the playable board or block hotspot clicks (collision must be off)
- Shipping-build issues (soft object paths that the cooker will miss; everything under /Game/_Game/Audio is already in DirectoriesToAlwaysCook)
Do not report style nits. Do not run Unreal. Report: findings list (max 12), then "no issue" areas checked.
