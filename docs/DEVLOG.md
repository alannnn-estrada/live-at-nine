# Dev log: Live at Nine (working title)

## Day 0 (pre-jam, Nov 11)
**Declared before the jam (Epic MegaJam rule: declare earlier prompts, scripts, assets). No game code and no game assets existed before jam start (Nov 11, 23:00 Mexico City = Nov 12, 00:00 ET).**
- Concept brainstorm (human + Claude) and two planning documents written before the jam: `docs/JAM_PLAN.md` (process, agents, tools, schedule) and `docs/GAME_DESIGN.md` (pitch, loop, rating model, content caps).
- Agent scaffolding reused from earlier work: `AGENTS.md`, `agents.json`, `agents/*.md`, hub scripts `dispatch.ps1`, `main.ps1`, `new-project.ps1`, `jam-setup.ps1`, `devlog2html.py`. Generic, not game-specific.
- Prototype project(s): a generic tycoon/incremental test, not reused as game content. Its helper scripts (MCP client, screenshot, Sketchfab pipeline, packager) are not on disk any more, so they are rewritten from scratch during the jam.
- Empty Unreal Engine 5.8 C++ project `LiveAtNine` created from the Blank template; Unreal MCP plugins enabled. Nothing game-specific.

## Day 1 (Nov 12)
<!-- entries are appended as the day progresses -->
- Added dependency-free Meshy and fal asset-generation helpers with dry-run modes, plus a credits generator that creates the third-party catalogue on first use. No network requests or credits were used during implementation.
