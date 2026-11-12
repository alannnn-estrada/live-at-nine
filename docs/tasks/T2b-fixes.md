# T2b Fixes from review T10 (agent: gameplay)
Context: read AGENTS.md, docs/CONTRACTS.md (section "v1.2" and everything it references), docs/DECISIONS.md (D9, D10), GAME_DESIGN sections 9, 10, 12. Code under `Source/LiveAtNine/Core/` and `Tests/`.
Fix exactly these (reviewer findings, all in Core):
1. `LanRunSubsystem.cpp` ~323-331: day-7 finale double rating weight must scale Rating, segment ratings and beat ratings BEFORE the quota check (not the stat deltas). Make a pure helper so a test can check it.
2. Same area: ZoomPop boss complication bonus/penalty must scale Rating, SegmentRating, BeatRating and the Buzz delta consistently.
3. `FilmClip(FName EventId)`: argument is the hotspot's EventId (D10). Validate phase == Recon, clip limit, event is grounded or in the day's allowed set; fire `OnClipFilmed(EventId)`; invalid calls must not change state or fire `OnChanged`.
4. Re-entrancy (`SetPhase`, ~132-137): delegates may call back into the API; guard with a queued/deferred phase transition or a re-entrancy flag so no stale outer `OnChanged` fires after an inner transition.
5. `bPerfectWeek`: implement `IsPerfectWeek()` (new pure virtual on `ILanRunView`, already declared in `Core/LanRunView.h`): true when every finished day passed quota and no strike was lost.
6. `PlaceCard`/`SetTone`: return early (no `OnChanged`) when the value is unchanged.
7. `LanTables.cpp ~279-300`: `LoadFromDataTables` must also load contracts like `LoadFromDataDir` does (keep both loaders in sync via a shared helper).
8. Add tests: finale scaling, perfect-week flag, no-op PlaceCard fires nothing, FilmClip validation, re-entrant transition safety. Keep existing tests green.
Files: `Source/LiveAtNine/Core/*`, `Source/LiveAtNine/Tests/*`, `Content/_Game/Data/*` (not Text). Do not touch UI/ or World/.
Report: files changed, deviations, open questions. Short.
