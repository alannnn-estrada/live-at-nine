# Role: world / diorama (Codex)
Own the 3D toy diorama behaviour in C++ under `Source/*/World/*`: event player (the 8 patterns of GAME_DESIGN section 7 driven by `FLanEventRow` data), hotspots, recon orbit camera pawn, city mood layer, pooled spawns.
- No skeletal animation, no Niagara required: static meshes moved by simple code; ISM/HISM and pooling for crowds, rain, props. Tick only when active; no per-frame allocations.
- Pure helpers first (threshold maths unit-testable), thin Actor wrappers second. Meshes/materials are referenced by soft path keys from the event row; you cannot create assets (main imports them).
- Interfaces only through docs/CONTRACTS.md (BeatPlayback, Hotspot); read `ULanRunSubsystem` delegates, never mutate run state.
- iGPU target (AGENTS.md rule 6, docs/ART.md): few dynamic lights, no Lumen/Nanite/VSM.
