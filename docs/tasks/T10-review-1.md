# T10 Review of the first merge wave (agent: reviewer, read-only)
Context: read AGENTS.md, docs/CONTRACTS.md (all, incl. v1.1 sections), docs/GAME_DESIGN.md sections 7 and 10, docs/ART.md section 3.
Scope: everything under `Source/LiveAtNine/` (Core, World, UI, Tests) as of the current `main` (use `git diff 9ed27ef..HEAD -- Source Content/_Game/Data` if you want the diff). The module already compiles (Game target, Win64 Development); do not report compile errors.
Check, in this priority:
1. Rating math vs GAME_DESIGN section 10 (`Core/RatingCalculator.cpp`, `LanTables.cpp` defaults, `Content/_Game/Data/Tuning.csv`): any deviation from the formulas, wrong constant, off-by-one on beat index, cat decay, combo/repeat, truth factor, normaliser, city modifiers, stat deltas.
2. Run state machine (`Core/LanRunSubsystem.cpp`): phase transitions, strike/quota logic, contract check on day 7, ending selection vs GAME_DESIGN section 12, tone unlock by day, deterministic deck/noise by seed, delegates fired exactly once per change, re-entrancy (UI calling during a delegate).
3. Unreal pitfalls: `UPROPERTY` missing on UObject pointers held across frames (GC), raw pointers to widgets/actors, `TWeakObjectPtr` use, delegates not unbound on destroy (`FOnLanRunChanged` in UI), `Tick` enabled when not needed, per-frame allocations in `World/*`, `FSoftObjectPath` loads on the game thread every frame, code that only works in editor (`WITH_EDITOR`/editor-only APIs in runtime module -> breaks Shipping).
4. Contract violations (docs/CONTRACTS.md): names, signatures, missing `FilmClip`/`EndRecon`, text read without `Resolved()`, user-visible string literals in C++ (D6).
5. iGPU rule: dynamic lights, shadow casting, per-frame material parameter updates on many components.
Output: one line per finding `path:line: severity(high|med|low): problem. fix.`, then a verdict MERGE-OK / FIX FIRST. No praise, no style nits. Max 40 findings, highest severity first.
