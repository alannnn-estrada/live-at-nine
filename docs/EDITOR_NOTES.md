# Editor notes (MCP quirks, paths, commands that cost > 10 min to discover)

Write every trick here. A cold Codex main resumes from this file.

## Setup
- UE 5.8, project `LiveAtNine.uproject`, Blank C++. MCP server runs inside the editor: `http://127.0.0.1:8000/mcp` (settings in `Config/DefaultEditorPerProjectUserSettings.ini`). Only one editor on port 8000.
- Claude: `.mcp.json` (gitignored). Codex: `.codex/config.toml` (start Codex from the project root). Meta-tools: `list_toolsets`, `describe_toolset`, `call_tool`.
- One MCP call at a time. Workers never use MCP.

## MCP access (works from any shell)
- Claude Code's own MCP connection fails if the session starts before the editor listens; use `python Tools\mcp.py` instead (stdlib client): `--list`, `--describe <Toolset>`, `<Toolset> <Tool> '<json>'`. Toolset names are fully qualified, e.g. `editor_toolset.toolsets.scene.SceneTools`, `EditorToolset.EditorAppToolset`.
- Toolsets present (5.8): AgentSkill, AutomationTest, ConfigSettings, EditorApp, Logs, Plugin, UMG, and editor_toolset.toolsets.{actor,asset,blueprint,curve_table,data_asset,data_table,material,material_instance,object,primitive,scene,skeletal_mesh,static_mesh,string_table,programmatic,texture}. **No LiveCoding toolset and no "new level" / "save level" tool.**
- Batch calls with `ProgrammaticToolset` (python script with `run()` and `execute_tool(name, json_str)`; modules limited to math, re, json, datetime, copy, time).
- `.uproject` pitfall: if the editor is opened with plugins missing/experimental dialogs, it REWRITES the `.uproject` and may drop EditorToolset/UMGToolSet/AutomationTestToolset/ConfigSettingsToolset/PluginToolset. Keep the 8-plugin list (git has it); after any edit, full editor restart.
- Levels cannot be created by tool and `AssetTools.duplicate` of an Engine map returns true but creates nothing (copying the .umap by hand also fails). Human does File > New Level > Basic > Save As once; Template_Default/Untitled is World Partition + Landscape: avoid.
- Build geometry with `SceneTools.add_to_scene_from_class` (`{"refPath":"/Script/Engine.Actor"}`) + `PrimitiveTools.add_cube/add_sphere` (components on a container actor); `EditorAppToolset.CaptureViewport` returns base64 PNG (needs `captureTransform`, `annotations: []`); save level with `AssetTools.save_assets`.
- (obsolete) New level: `AssetTools.duplicate /Engine/Maps/Templates/Template_Default -> /Game/_Game/Maps/<Name>` works; `SceneTools.load_level` refuses while the current level (e.g. `/Temp/Untitled_1`) is dirty, so the human opens the level once from the Content Browser ("Don't Save").

## Log
- 2026-11-11 23:30: Claude session's `unreal`/`unreal-mcp` failed (ECONNREFUSED, session started before the editor listened). Resolved via Tools\mcp.py. 23:42 MCP verified after full restart with the 8-plugin .uproject: `SceneTools.get_current_level` -> `/Temp/Untitled_1`.

- UI fonts: a `UFontFace` asset is NOT an `IFontProviderInterface`; `FSlateFontInfo(UObject*)` with it silently falls back to the LastResort font (every glyph drawn as a boxed "A" with a unicode-block label). `LanUi::Font` now wraps FontFace assets in an `FStandaloneCompositeFont` (fixed 2026-11-12).
- Editor startup opens `/Temp/Untitled_1`; after relaunch call `SceneTools.load_level /Game/_Game/Maps/L_Fernwick`. `CaptureEditorImage` shows the whole editor window (a floating Message Log tab can cover the PIE view); close floating tabs manually.

## Shipping checklist (fill as we learn)
1. Editor-only properties guarded with `#if WITH_EDITORONLY_DATA`.
2. No `stat fps` / logs in Shipping: own F3 frame-time overlay.
3. CSV-imported DataTables must be cooked (`DirectoriesToAlwaysCook` or referenced from the map).
4. Audio plays, fullscreen toggle works, Esc pauses.
5. Run from a different folder, editor closed.
