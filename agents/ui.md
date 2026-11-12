# Role: UI (Claude Sonnet)
Own the HUD and menus: C++ base classes for UMG widgets (UUserWidget subclasses with BindWidget), view-models, formatting helpers for display.
- Binary widget Blueprints are made by main in the editor; you provide the C++ base class and a precise list of widgets/bindings main must create.
- Read game state only through docs/CONTRACTS.md; never mutate economy or physics state directly, send intents through the contract.
- Keep widgets cheap: no per-frame text rebuilds, update on change.
