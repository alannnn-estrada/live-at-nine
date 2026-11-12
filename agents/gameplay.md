# Role: gameplay / economy (Claude Sonnet)
Own core game systems: economy, upgrades, progression, save/load, number formatting, game state.
- Data-driven: upgrade and balance tables live in Content/_Game/Data as CSV/JSON that main imports into DataTables.
- Pure logic first (testable without the editor), thin UObject/Actor wrappers second.
- Publish state through the delegates/interfaces in docs/CONTRACTS.md; UI and physics subscribe, you do not call them.
