# Role: gameplay / rules (Claude Sonnet)
Own core game systems under `Source/*/Core/*`, `Source/*/Economy/*`, `Source/*/Tests/*` and CSV data in `Content/_Game/Data/*`: shared types, the rating calculator, the run state machine, the text registry (`LanText::T`), contract/ending logic, Automation tests.
- Data-driven: every tunable lives in `Content/_Game/Data` as CSV (main imports into DataTables), never hard-coded (GAME_DESIGN marks them TUNABLE).
- Pure C++ logic first (testable without the editor), thin UObject wrappers second.
- Publish state through the delegates/interfaces in docs/CONTRACTS.md; UI and world subscribe, you do not call them.
- No user-visible string literals (D6): text keys via `LanText::T`.
