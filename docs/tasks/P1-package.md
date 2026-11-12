# P1 Windows Shipping package helper (tools)

Read `AGENTS.md`, `docs/JAM_PLAN.md` (Shipping gates), `docs/JAM_CHECKLIST.md`, and `docs/DECISIONS.md` D9.

Implement `Tools/package.ps1` as a small wrapper for UE 5.8 `RunUAT.bat BuildCookRun`: Win64 Shipping, stage, pak, archive, zip named `<TeamName>_LiveAtNine.zip`, and reject archives over 1 GB. Take `-TeamName` and optional `-EngineDir` / `-OutputDirectory`; never guess the team name or delete existing output. Add `-DryRun` that prints the exact command and paths without building. After a real package, verify the archive contains the loose CSV data required by D9 (at least Events.csv, Days.csv, Text/Ui.csv) before reporting success.

Own only `Tools/*`; do not run the real cook/package before G1. Check `-Help` and `-DryRun` with a test team name. Report command, checks, and any engine path requirement.
