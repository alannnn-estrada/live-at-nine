# R05 review: audio + UI motion + world motion (agent: reviewer)
Read-only review. Do not edit files.

Scope: `git diff b942a49..e092d41 -- Source/` (T32 audio, T33 UI motion, T34 world motion, plus main's MusicBed edit).

Hunt for real bugs only:
1. Audio components or timers left alive at EndPlay / world teardown; looping waves mutated at runtime (`bLooping`) and thread-safety/GC of loaded waves (are they kept referenced?).
2. Per-frame allocations or ticking when nothing animates (UI/World); Tick that never disables.
3. Null derefs on widgets/actors destroyed mid-animation; stale lambdas capturing `this` in Slate.
4. Reduce Motion flag: any animation path that ignores it.
5. Division by zero / NaN in the easing and spring helpers (LanUiMotion, LanWorldMotion), dt spikes.
6. iGPU cost: anything that adds lights, particles, or per-actor timers beyond what was briefed.

Report: `path:line severity problem fix`, one per line, most severe first. Max 15 lines. Say "none" if clean.
