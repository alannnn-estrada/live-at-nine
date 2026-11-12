# Decisions

Format: `D# date | decision | why | alternatives rejected`. Short. Main appends; never leave a decision only in chat.

D1 2026-11-11 | The player picks 1 of 3 contracts (ZoomPop Mania, Cat Invasion, Total Panic) on the title screen; hidden 4th = Honest Hour. | Replay value; costs only data rows, no extra code. Humans delegated the call to main's judgement; change it if a gate shows it hurts the fun. | Fixed contract (kept as cut-list item 8).

D2 2026-11-11 | Tones unlock by day: Fear + Cute day 1, Humor day 2, Outrage day 3 (`UnlockDay` column in `Tones.csv`). | Fear vs Cute is the most contrasting pair and the first-hour test; teaches the system gradually. | All 4 tones from day 1.

D3 2026-11-11 | Fonts: Bungee (display) + Nunito (body), both OFL (Google Fonts). Credit in Credits screen. | One display + one body font, readable, retro-toy feel. | Prototype fonts.

D4 2026-11-11 | Recon uses an orbit/pan/zoom camera (clamped) on all days; click hotspots to film. | Mouse-only, no movement bugs. | Playable 3D reporter (stretch S1, Day 1 only).

D5 2026-11-11 | "Live at Nine" is a provisional title. `LiveAtNine` is only the UE project code name. Final title decided before Day 3 (before the itch page). | Do not block on naming. | -

D6 2026-11-11 | The game is 100% English by default and for everything public. Optional Spanish only via a Settings toggle (hidden unless complete). No user-visible string literals in C++: keys via `LanText::T(Key)`, CSVs with columns `Key,en,es`; missing `es` falls back to `en`. | Audience is English-speaking; Spanish is the first cut (JAM_PLAN 10 item 0). | Locale-by-OS; Spanish as default.

D7 2026-11-11 | Reusable prototype tools (`mcp.py`, `cap.py`, `sf*.py`, `package.ps1`, ...) are NOT on disk (`Projects\MyFirstProject` no longer exists). `tools` agent rewrites the minimal ones from scratch (T4 + later). | Plan assumed they could be copied. | Skip them.

D8 2026-11-11 | agents.json = JAM_PLAN section 5, plus `cursor/auto` appended LAST to every worker chain (per docs/TOOLS.md). | Keeps the jam credit usable as last-resort failover. | Omit cursor.

D9 2026-11-12 | Game data CSVs (`Content/_Game/Data/*.csv`, `Data/Text/*.csv`) are read as loose files at runtime (`FLanTables::LoadFromDataDir`, `LanText`), NOT imported as DataTables. Packaging stages them via `DirectoriesToAlwaysStageAsNonUFS=_Game/Data` (Config/DefaultGame.ini). | Reviewer T10 flagged the Shipping risk; staging loose files is the cheapest fix, saves editor import work, and keeps CSV edits instant. Must be verified in the first Shipping package (EDITOR_NOTES checklist item 3). | DataTable import per CSV (more editor steps, one more place to desync).

D10 2026-11-12 | `ILanRunView::FilmClip(FName EventId)` takes the EventId of the clicked hotspot (not a hotspot id); `ALanHotspot` passes its `EventId`; `bFilmed` is set by main/UI only after the run accepted the clip. Perfect week exposed as `IsPerfectWeek()` on the view. | T10 findings: the per-day story changes which event each hotspot shows, so hotspot ids are stable but events are not. | Keeping a hotspot->event map in the subsystem.
D11 2026-11-12 | PROPOSAL (main): keep "Live at Nine" as the final title; the title screen, credits and itch page already use it and no better candidate has come up. Humans may override before the itch page is created (before Day 3). | D5 asked for a final title by Day 3; renaming later costs text keys only. | Any rename = Ui.csv keys + itch page + DEVLOG headers.
