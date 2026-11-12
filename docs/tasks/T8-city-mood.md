# T8 City Mood integration (gameplay)

Read `AGENTS.md`, `docs/CONTRACTS.md`, and `Source/LiveAtNine/World/LanCityMood.{h,cpp}`.

The pure threshold helpers and actor already exist. Wire the first optional `ALanCityMood` in the world to `ULanRunSubsystem::OnStatsChanged` from `ALanGameMode`, apply initial stats when available, and remove the delegate on teardown. Keep the actor optional and leave level placement/configuration to main. Add focused automation coverage for the existing CityMood threshold helpers under `Source/LiveAtNine/Tests`.

Own only `Source/LiveAtNine/Core/*` and `Source/LiveAtNine/Tests/*`. Do not edit World, UI, map assets, or docs except a request under `TASKS.md`. Build/check the test code if possible and report any shell limitation.
