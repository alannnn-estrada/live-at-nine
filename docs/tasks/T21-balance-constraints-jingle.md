# T21 Balance test constraints + title jingle (agent: gameplay)

1. `Tests/LanBalanceTest.cpp` currently ignores locked-tone days and rival/complication effects, so its win bounds are upper bounds only. Extend it: when a day has a locked slot/tone (see Days.csv + `ULanRunSubsystem::GetLockedSlot`) the greedy plan must respect it; account for the rival/stolen-clip rule the subsystem applies. Assert every day's quota stays reachable (best plan >= quota) and not trivial (a naive plan, e.g. first three hand cards with default tone, < quota on day >= 3). If an assertion fails with current Days.csv/Tuning.csv, adjust Tuning/Days minimally (you own Data) and say so in the report.
2. Title jingle: in `Core/LanGameMode.cpp` StartPlay, after `UiManager->ShowTitle()` call `GI->GetSubsystem<ULanAudioSubsystem>()->PlaySfx(ELanSfx::JingleTitle)` (null-checked; subsystem already no-ops without audio).
Report: files, changed data values, test results (do not launch the editor; main runs tests).
