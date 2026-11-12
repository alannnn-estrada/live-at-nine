# T17 Review 2 (agent: reviewer)
Read AGENTS.md, docs/CONTRACTS.md. Review (read-only, report only) `git diff 984c85f..HEAD -- Source Content/_Game/Data Config`:
- T14: Normalizer 26->16 in Tuning.csv, quotas in Days.csv, LanTables.cpp change, LanBalanceTest.cpp (assumptions realistic? any test that would be flaky or slow, e.g. enumeration cost).
- T15: ULanUiManager::PresentBeat + overlay meter animation (state reset on screen change, stale pointers, re-entrancy, determinism of seeds, behaviour when the Broadcast screen is not current).
- ALanHotspot / LanGameMode wiring (delegate lifetime, hard-ref material constructor lookup is Shipping-safe), GetHand() change in LanRunSubsystem.h (any caller that now misbehaves during Recon, e.g. UI CountClips, EndRecon auto-trigger).
- Anything that would break in a Shipping build (editor-only APIs, WITH_EDITOR, paths relative to the editor, LoadObject by path of cooked-only assets).
Output: a ranked list, each item: file:line, problem, failing scenario, suggested fix. No edits. Short.
