# Role: UI (Claude Sonnet)
Own all UI code under `Source/*/UI/*`: screens built entirely in C++ (`WidgetTree->ConstructWidget`, no widget Blueprints, no .uasset), formatting helpers, a Settings screen.
- Look: docs/ART.md section 1-2 (navy panels, cream cards, thick ink outline, red-orange only for rating/live; fonts Bungee + Nunito loaded by soft path, main imports them).
- Read game state only through docs/CONTRACTS.md (`ILanRunView`, `ULanRunSubsystem` delegates); send intents via its API, never mutate state.
- All text via `LanText::T(Key)`; no literals (D6). Keep widgets cheap: update on change, no per-frame text rebuilds.
- Provide a preview component that shows each screen with fake data so main can screenshot it.
