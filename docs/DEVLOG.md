# Dev log: Live at Nine (working title)

## Day 0 (pre-jam, Nov 11)
**Declared before the jam (Epic MegaJam rule: declare earlier prompts, scripts, assets). No game code and no game assets existed before jam start (Nov 11, 23:00 Mexico City = Nov 12, 00:00 ET).**
- Concept brainstorm (human + Claude) and two planning documents written before the jam: `docs/JAM_PLAN.md` (process, agents, tools, schedule) and `docs/GAME_DESIGN.md` (pitch, loop, rating model, content caps).
- Agent scaffolding reused from earlier work: `AGENTS.md`, `agents.json`, `agents/*.md`, hub scripts `dispatch.ps1`, `main.ps1`, `new-project.ps1`, `jam-setup.ps1`, `devlog2html.py`. Generic, not game-specific.
- Prototype project(s): a generic tycoon/incremental test, not reused as game content. Its helper scripts (MCP client, screenshot, Sketchfab pipeline, packager) are not on disk any more, so they are rewritten from scratch during the jam.
- Empty Unreal Engine 5.8 C++ project `LiveAtNine` created from the Blank template; Unreal MCP plugins enabled. Nothing game-specific.

## Day 1 (Nov 12)
<!-- entries are appended as the day progresses -->
### 23:00-00:15 Kickoff and first parallel wave
- **Humans decided:** nothing new; D1-D6 from the pre-jam plan were applied. D7/D8 (tools rewritten from scratch, cursor as last fallback) were main's calls.
- **AI agents:** `main` (Claude Sonnet 5.5) wrote DECISIONS, CONTRACTS v1, art bible sections 1-3, agent roster and 6 task briefs, then dispatched four workers in parallel in separate git worktrees: `gameplay` (Claude Sonnet, rating core + text registry + CSV data + tests), `ui` (Claude Sonnet, 10 code-built UMG screens), `world` (Codex, hotspot / orbit camera / event player / city mood), `tools` (Codex, Meshy + fal + credits scripts), later `content` (Codex, text keys). All five reported back within minutes.
- **What failed or surprised us:** (1) Unreal rewrote our `.uproject` on first open and silently dropped 5 MCP toolset plugins, so the MCP server answered but exposed only one toolset; fixed by restoring the plugin list and a full editor restart. (2) Claude Code's own MCP connection failed because the session started before the editor was listening; we wrote a 70-line stdlib MCP client (`Tools/mcp.py`) and drove the editor with it. (3) The MCP toolsets have no "create level"/"save level" tool and `AssetTools.duplicate` of an engine map reported success while creating nothing, so a human had to click File > New Level once. (4) The prototype helper scripts promised by the plan no longer existed on disk.
- **Numbers:** 4 branches merged, ~5.4k lines of C++ written by agents, 0 lines compiled at the time of the merge (compile check in progress).
- **Screens:** gray-box diorama `docs/art/2026-11-12/graybox_v1.png` (3 districts, studio desk, hotspot spheres, built by `main` through MCP calls).

- Added dependency-free Meshy and fal asset-generation helpers with dry-run modes, plus a credits generator that creates the third-party catalogue on first use. No network requests or credits were used during implementation.
