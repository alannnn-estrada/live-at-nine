# Editor notes (MCP quirks, paths, commands that cost > 10 min to discover)

Write every trick here. A cold Codex main resumes from this file.

## Setup
- UE 5.8, project `LiveAtNine.uproject`, Blank C++. MCP server runs inside the editor: `http://127.0.0.1:8000/mcp` (settings in `Config/DefaultEditorPerProjectUserSettings.ini`). Only one editor on port 8000.
- Claude: `.mcp.json` (gitignored). Codex: `.codex/config.toml` (start Codex from the project root). Meta-tools: `list_toolsets`, `describe_toolset`, `call_tool`.
- One MCP call at a time. Workers never use MCP.

## Log
- 2026-11-11 23:30: editor process running (started 23:21), but nothing listening on :8000 and the Claude session's `unreal`/`unreal-mcp` servers failed (ECONNREFUSED). See below for resolution.

## Shipping checklist (fill as we learn)
1. Editor-only properties guarded with `#if WITH_EDITORONLY_DATA`.
2. No `stat fps` / logs in Shipping: own F3 frame-time overlay.
3. CSV-imported DataTables must be cooked (`DirectoriesToAlwaysCook` or referenced from the map).
4. Audio plays, fullscreen toggle works, Esc pauses.
5. Run from a different folder, editor closed.
