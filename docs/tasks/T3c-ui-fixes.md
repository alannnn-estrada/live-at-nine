# T3c UI fixes from review T10 (agent: ui)
Context: read AGENTS.md, docs/CONTRACTS.md (section "v1.2" and referenced sections), docs/DECISIONS.md (D9, D10), `Source/LiveAtNine/Core/LanRunView.h` (now has `IsPerfectWeek()` and `FilmClip(FName EventId)`), `Source/LiveAtNine/Core/LanSettings.h`, existing UI code. Edit `Source/LiveAtNine/UI/*` only.
1. `LanScreens.cpp` ~49-50: the contract cards must use `contract.<id>.name` / `contract.<id>.desc` from Contracts.csv (ids `zoompop`, `cats`, `panic`); drop all `ui.contract.*` keys.
2. `LanScreens.cpp` ~222-248 + Ending screen: boss and ending keys now exist (`boss.<day>.<pass|fail|great>`, `ending.<id>.title|text`, `ending.perfect.line`). Show `ending.perfect.line` under the ending text when `View->IsPerfectWeek()`. Remove any now-unneeded fallbacks that hide the problem; a missing key must still render `[key]` (that is how we spot missing text).
3. `LanUiManager.cpp` ~9-24: bind ALL settings (master/music/sfx volume, fullscreen, language) to `ULanSettings` (read initial values, write on change, call its save). Look at `Core/LanSettings.h` for the real API; if volume application needs something absent, add a small adapter in UI and say so in the report (do not edit Core).
4. `ui.broadcast.speed` (and any other key used in code but absent from `UiTextKeys.md`) must be listed in `UiTextKeys.md`. Then regenerate `Content/_Game/Data/Text/Ui.csv` and `UiPreview.csv` yourself is NOT allowed (not your path): instead list the missing keys in your report and main will regenerate.
5. Any hotspot/clip UI that called `FilmClip` with a hotspot id must now pass the EventId (D10).
Done when: consistent with the headers (main compiles). Do not touch Core/ or World/.
Report: files changed, keys added, open questions. Short.
