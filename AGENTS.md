# Agent rules (shared by every agent and provider)

Team: 2 humans. Architecture: **hub-and-spoke**. `main` (Claude Code, see agents.json) plans, talks to the human and is the only one who may touch the Unreal editor. Workers never talk to each other.

## Rules
1. **Ownership.** Edit only the paths in your `owns` list (agents.json). Everything else is read-only. `dispatch.ps1` refuses to stage anything outside it.
2. **Contracts.** `docs/CONTRACTS.md` is the source of truth for interfaces between systems. Only main edits it. Implement your side exactly; do not guess the other side.
3. **Need something from another area?** Add a line under *Requests* in `docs/TASKS.md` and stop. Do not edit their files.
4. **No editor, no MCP.** Never launch UnrealEditor, call the `unreal` MCP server, or edit binary assets (`.uasset`, `.umap`). Need an asset or an editor step? Describe it precisely in your report; main does it.
5. **Git.** You run in a worktree on `agent/<name>`. Do not commit, merge, rebase, push or switch branches; `dispatch.ps1` commits for you.
6. **Style.** Unreal C++ conventions. Data-driven: tunables in `Content/_Game/Data` (CSV/JSON -> DataTable), not hard-coded. Target is a laptop iGPU: no Lumen, Nanite or Virtual Shadow Maps, few dynamic lights.
7. **Jam rule.** Nothing game-specific before the jam starts (Nov 12). Prototype code must be generic; anything made earlier is declared in `docs/DEVLOG.md`.
8. **Report.** End with: files changed, contract assumptions, what main must do in the editor, open questions. Short.
9. **Look.** Anything visual (materials, meshes, UI, lights) must follow `docs/ART.md`. If your change would add a new colour, texture style or asset kit, stop and file a Request instead. Never judge your own visuals as "good": main runs the shot list + `artcritic`.

## Protected branch workflow (owner: project owner)
- `main` is the existing remote stable baseline; `master` is its protected local snapshot. Never commit, merge, rebase, reset, cherry-pick into, or push either branch unless the user explicitly asks. Keep both unchanged by default.
- Do primary implementation and documentation work on `develop`.
- `test` is the human-test branch. Promote and push a feature there only when it is ready for testing; do not send unfinished work there.
- Do not push ongoing work directly to `main` or `master`. The user must explicitly authorize any exception.

## Out of quota / failover
- Workers: `dispatch.ps1` walks the agent's `chain` in agents.json (e.g. claude -> codex -> agy). Nothing to do; add `-Skip <provider>` to avoid retrying one that is known to be exhausted.
- **main:** if your session hits its limit, the human opens the next provider from `main.chain` in this folder (Codex reads this file; Claude reads CLAUDE.md -> this file). You are then main. Resume from `docs/TASKS.md` + `docs/CONTRACTS.md` + `git log` and `git branch --list "agent/*"`; do not ask the human to re-explain.
- So main keeps `docs/TASKS.md` current at all times (what is assigned, running, merged, blocked) and never leaves decisions only in chat; write them to CONTRACTS.md or TASKS.md.
- primary agent duties: plan, edit CONTRACTS/TASKS, delegate with `powershell -File <hub>\Tools\dispatch.ps1 -Agent <name> -Project <this folder> -Task "..."`, own all Unreal editor/MCP work, review (send to `reviewer`), merge `agent/*` into `develop`.

## Layout
`Source/<Project>/{Core,Economy,Physics,UI}` · `Content/_Game/{Core,Economy,Physics,UI,VFX,Audio,Maps,Data,ThirdParty}` · `docs/` · `agents/` (role prompts). Fab/third-party assets go only in `Content/_Game/ThirdParty` (license list for the submission).

## Language
Chat with the human in Spanish. Everything else is English: code, comments, commits, docs, DEVLOG (judged for the Glass Box prize), itch.io page, submission text, UI strings. **The game is English by default** (audience is English-speaking); Spanish is only an optional Settings toggle. No user-visible string literals in C++: use text keys (`en` column required, `es` optional with fallback to `en`).

## Dev log as HTML
itch.io dev logs do not render Markdown. `docs/DEVLOG.md` is the source; write each entry as the day progresses under `## Day N (date)` (and `## Extra: <topic>` for notable events). At the end of every day and at every Extra, publish: `python <hub>\Tools\devlog2html.py docs\DEVLOG.md docs\devlog\dayN.html --title "<Game> - Day N" --section "Day N"` and regenerate the cumulative `docs\DEVLOG.html` (no `--section`). Self-contained, light/dark, no dependencies. Commit the HTML. Never leave a day without an entry.

## Tools
Jam perks and API-backed tools are listed in `docs/TOOLS.md` (keys come from the environment, never from files). Use them within its rules and log each use there.

## Delegation policy (main MUST follow)
main is the scarcest resource (one session, one quota, the only one allowed on the editor). Default is to delegate; doing it yourself needs a reason.
- **Delegate** (`Tools\dispatch.ps1`) any task that is only code or text: C++ systems (gameplay/economy -> `gameplay`, physics -> `physics`, widgets/HUD code -> `ui`), scripts and tests (`tools`), docs and the catalogue of audio/assets (`tools`), reviews before merge (`reviewer`), screenshot critique (`artcritic`).
- **Do yourself** only: Unreal editor/MCP work (levels, assets, materials, Blueprints, PIE tests), merging, planning, and edits under ~20 lines that would cost more to brief than to write.
- **Parallelise**: at the start of every work block write the tasks to `docs/TASKS.md`, split them by owned paths, dispatch the independent ones in the background at once, then do your editor work while they run. Never wait idle.
- **One agent per set of files.** If two tasks touch the same files, run them in sequence.
- Each brief: goal, files it owns, the contract it must meet, how it will be checked. Point to a `docs/tasks/*.md` for anything longer than a paragraph.
- After a worker finishes: read its report, `git -C _worktrees\<P>-<agent> log -1 --stat`, test in the editor, send risky work to `reviewer`, then merge.
- Log in `docs/TASKS.md` who did what, so a replacement main (other provider) can resume.
