# JAM_PLAN: how we build "LIVE AT NINE" in 4 days (process, agents, tools, assets, schedule)

> Written Nov 11 before the jam. Companion: `GAME_DESIGN.md` (what we build). After Nov 12 00:00 ET both are copied into `<project>/docs/` and declared in `docs/DEVLOG.md`.
> Reader = `main` (Claude first, Codex if Claude runs out). **This file is long on purpose: re-read the sections you need, do not rely on chat memory.** Human chat is Spanish; every file is English.
> All clock times are **Mexico City (CDMX)**. Jam start: **Nov 11 23:00** (= Nov 12 00:00 ET). Submission deadline: **Nov 15 19:59 CDMX** (= 5:59 PM PST). Our own freeze is earlier (§8).

## 0. Ground rules (non-negotiable)
1. **Jam rule:** the real game starts at jam start. Anything earlier is declared in DEVLOG. The prototype `MyFirstProject` is a test: its generic tools may be reused (declare each in DEVLOG), its gameplay is not.
2. **Hub-and-spoke** (AGENTS.md): only `main` touches the editor/MCP, **one MCP call at a time**. Workers edit only the paths they own, in git worktrees, via `Tools\dispatch.ps1`.
3. **Everything lives in files.** Decisions → `docs/DECISIONS.md`; interfaces → `docs/CONTRACTS.md`; work state → `docs/TASKS.md`; history → `docs/DEVLOG.md` (judged for Glass Box). Chat is disposable. Update TASKS.md **before** starting and **after** finishing every task.
4. **iGPU target** (laptop integrated graphics): no Lumen, no Nanite, no Virtual Shadow Maps, ≤ 6 local lights without shadows, ≥ 30 fps in a **Shipping** build.
5. **No runtime LLM/network calls.** AI is used at development time only (text, images, 3D, code).
6. **Fictional everything** (GAME_DESIGN §2.4). No real brands, people, places, logos.
7. Build a **Shipping package early** (end of Day 1), not on the last day (the prototype lesson: Shipping broke on an editor-only property; guard with `#if WITH_EDITORONLY_DATA`; Shipping has no logs and no `stat fps`, so the game has its own F3 frame-time overlay).

8. **Language:** the game is **100% English by default** (audience is English-speaking); optional Spanish only through a Settings toggle (GAME_DESIGN §8.1). No string literals in C++: keys via `LanText::T`, CSV columns `Key,en,es`. Spanish content is a late optional task, first to be cut. Chat with the humans stays Spanish; everything else English.

## 1. Tonight, before 23:00 (humans + main; NO game content)
Humans:
- [ ] Both: be registered on the jam itch page; confirm Epic account emails (for the form).
- [ ] Open the Anthropic $25 credit link **when it activates (Nov 12 00:00 PT = 02:00 CDMX... verify)**; the earlier reserve key was rejected (401). Not needed on Day 1.
- [ ] Claim remaining perks you will really use: Meshy (card, auto-renews: cancel after jam), Hyper3D (by Nov 16), PBRgen (by Nov 15). Tripo: web credits exist but **API balance was 0**: do not plan on Tripo API.
- [ ] `butler login` (human does it). Create the itch page **as a draft** for the real game later (after the title is final); the prototype page `testing` stays as is.
- [ ] Run `Tools\jam-setup.ps1` AFTER the project exists (§2).

## 2. Creating the real project (Day 1, first 30 minutes, human + main)
The template does not contain a UE project; the **human creates it in the editor**:
1. Epic Launcher → UE **5.8** → Games → **Blank**, **C++**, Desktop, **Scalable** quality (the iGPU target: no Lumen/ray tracing by default; if the dialog only offers Maximum, main turns Lumen/Nanite/VSM off in Project Settings), **Starter Content OFF**, Ray Tracing OFF. Name **`LiveAtNine`**, location `C:\Users\alanj\Programacion\UE\Projects\`.
2. Close the editor. Run in PowerShell:
   ```
   cd C:\Users\alanj\Programacion\UE
   powershell -File Tools\new-project.ps1 -Name LiveAtNine -Path C:\Users\alanj\Programacion\UE\Projects\LiveAtNine
   powershell -File Tools\jam-setup.ps1 -Project C:\Users\alanj\Programacion\UE\Projects\LiveAtNine
   ```
   `new-project.ps1` adopts the folder (copies AGENTS.md, agents/, docs/, .gitignore, .gitattributes, MCP configs; git init + LFS). `jam-setup.ps1` adds the MCP plugins to the `.uproject`, appends the MCP server settings to `Config/DefaultEditorPerProjectUserSettings.ini`, and verifies the four MCP client configs. Details in §4.
3. Copy `_prejam\GAME_DESIGN.md` and `_prejam\JAM_PLAN.md` into `Projects\LiveAtNine\docs\`. Replace the template `agents.json` with the one in §5. Commit: `init: jam plan + design (written before jam start)`.
4. Open the editor once on the project (it regenerates VS files and compiles). Confirm MCP: `python Tools\mcp.py` smoke test (copy `Tools\mcp.py` from MyFirstProject; see §4.3).
5. Start `main`: `powershell -File Tools\main.ps1 -Project Projects\LiveAtNine -With claude`, and paste the **Kickoff prompt** (§12).

## 3. Reusable pre-jam tooling (generic only; declare in DEVLOG)
From `MyFirstProject\Tools` (all generic, copy into the new project's `Tools\`, rename paths inside): `mcp.py` (tiny Unreal MCP HTTP client, works with ANY provider that has a shell), `cap.py` (editor screenshot), `place.py` (place an asset), `pie.sh` (restart PIE + screenshot), `sfsearch.py` / `sfdl.py` / `sflic.py` / `sfpipe.py` (Sketchfab search, download, license check, GLB→UE import; needs `~/.sketchfab_token`, which exists), `ue_import_glb.py` (headless glTF import), `package.ps1` (BuildCookRun → zip; change the `.uproject` name and `-clientconfig=Shipping`), `s_outline.py` (post-process outline material, idea to reuse), `Tools\devlog2html.py` (hub). The `s_*.py` files are one-off prototype scripts: **do not copy them**. Reusable C++ (copy only if needed, compile-check, declare): `ActorPoolSubsystem`, `NumberFormatLibrary`, `StationSettings` (volume/fullscreen settings pattern), `UIBuild.h`/`UIStyle.h` (code-built UMG helpers), `StationAudio` (synth SFX + babble voice: **babble voice is the anchor voice**). Rename `Station*` to `Lan*`. Check licences of nothing here: it is all ours.

## 4. MCP and tools matrix (verified Nov 11)
### 4.1 Unreal MCP (the editor)
- Server runs **inside the editor** (plugins `ModelContextProtocol`, `MCPClientToolset`, `EditorToolset`, `UMGToolSet`, `AutomationTestToolset`, `ConfigSettingsToolset`, `PluginToolset`), URL `http://127.0.0.1:8000/mcp`, settings in `Config/DefaultEditorPerProjectUserSettings.ini` (`bAutoStartServer=True`, port 8000, `bEnableToolSearch=True`).
- **Only one editor may run on port 8000.** Close the prototype before opening the jam project.
- **Client configs, all four exist in the prototype and now in the template:**
  | Client | File | Content |
  |---|---|---|
  | Claude Code | `.mcp.json` (gitignored) + `.claude/settings.json` (`enableAllProjectMcpServers`) | servers `unreal`, `unreal-mcp` → `http://127.0.0.1:8000/mcp` |
  | **Codex** | `.codex/config.toml` | `[mcp_servers.unreal-mcp] url = "http://127.0.0.1:8000/mcp"` (verified: `codex mcp list` from the prototype shows `unreal-mcp  enabled`) |
  | agy (Gemini) | `.gemini/settings.json` | `unreal-mcp` `httpUrl` same URL |
  | Cursor | `.cursor/mcp.json` | same |
  So if Claude runs out and you open **Codex in the project folder, it already has the editor tools.** Codex must be started **from the project root** (project config). If `codex mcp list` does not show `unreal-mcp`, run `codex mcp add unreal-mcp --url http://127.0.0.1:8000/mcp`.
- **Universal fallback:** `python Tools\mcp.py <toolset|-> <tool> '<json>'` and `python Tools\mcp.py --script file.py` talk to the same server over HTTP from any shell. If a provider's MCP client misbehaves, main uses this. `cap.py` captures the editor viewport for `artcritic`.
- **Single writer:** at most one `main` session at a time. When switching Claude → Codex, the first thing the new main does is `git status` and read TASKS.md (it never trusts chat).
- Workers do **not** use MCP (AGENTS.md rule 4). Their worktrees do not contain the gitignored `.mcp.json`; Codex workers could see `.codex/config.toml`, so rule 4 is a written rule, not a technical block.

### 4.2 Plugin skills for Claude (main)
Installed: `unreal-engine-skills-for-claude-code:unreal-mcp`, `:unreal-skill`, `:create-toolset`. Main loads `unreal-mcp` + `unreal-skill` at kickoff. Codex has no equivalent: the same knowledge lives in `docs/EXTENDING.md`-style notes (main writes `docs/EDITOR_NOTES.md` as it learns the MCP quirks: asset paths, `execute_tool` patterns, undo, saving levels). **Write every discovered MCP trick there.** It is what lets a cold Codex continue.

### 4.3 Generative / asset tools (all through scripts, provider-agnostic)
Keys are in `<hub>\.env` and reach agents only if started via `Tools\main.ps1` / `dispatch.ps1`.
| Tool | Status | Use | How |
|---|---|---|---|
| Sketchfab API | token OK | CC-BY / CC0 3D props, characters | `sfsearch.py "query" 20000` → `sflic.py <uid>` → `sfdl.py` → `sfpipe.py` |
| Meshy | key OK, 1100 credits | text/image → 3D (cats, props, ZoomPop can), auto-texture | write `Tools\gen3d.py` (REST) first; official MCP optional |
| fal | key OK ($30) | **2D**: icons, portraits, logos, billboards, textures; also audio/3D models | write `Tools\genimg.py` (REST). One shared prompt prefix = one style |
| Hyper3D Rodin | not tested | smart low-poly; list "Rodin" in Tools used if used | verify with ONE small generation first |
| Tripo | API balance 0 | none | skip |
| PBRgen | web only | tileable materials | human downloads into `RawAssets/pbrgen/` |
| WeLoveIndies | web only | music/SFX, **non-commercial licence** | human downloads, lists in THIRD_PARTY.md |
| Anthropic $25 | needs re-claim | reserve API key for Claude | `ANTHROPIC_API_KEY_RESERVE`. **Never** export it as `ANTHROPIC_API_KEY` unless the subscription is exhausted (it would bill the API) |
Fab: **no API for agents**. A human adds Fab/Epic free assets to the project from the Fab/Launcher UI; main moves them under `Content/_Game/ThirdParty/Fab/` and lists them. Do not make plans that depend on Fab search by an agent.
Every use is logged in `docs/TOOLS.md` ("Used" table). **Credit rule:** every external asset gets a row in `docs/THIRD_PARTY.md` (name, author, URL, license) the moment it is imported; CC-BY requires author + link in the in-game Credits screen AND the itch page. If a license is unclear, do not import it.

## 5. Agents for this project (replace the template `agents.json` with this)
Roles are the template ones, renamed to fit this game. Workers **must be dispatched with a task file** (`docs/tasks/T##-name.md`) using the §9 brief format; keep each brief self-contained (paths, contract names, done-when).
```json
{
  "main": {
    "chain": [
      { "provider": "claude", "model": "claude-sonnet-5-5", "effort": "high" },
      { "provider": "codex",  "model": "gpt-5.6-luna" },
      { "provider": "agy",    "model": "claude-sonnet-4-6" }
    ],
    "note": "Human-launched. Switch with Tools\\main.ps1 -Project <p> -With claude|codex|agy. Resume from docs/TASKS.md, CONTRACTS.md, DECISIONS.md, git log."
  },
  "agents": {
    "gameplay": {
      "role": "agents/gameplay.md",
      "owns": ["Source/*/Core/*", "Source/*/Economy/*", "Source/*/Tests/*", "Content/_Game/Data/*"],
      "chain": [ { "provider": "claude", "model": "sonnet" }, { "provider": "codex", "model": "gpt-5.6-luna" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    },
    "ui": {
      "role": "agents/ui.md",
      "owns": ["Source/*/UI/*"],
      "chain": [ { "provider": "claude", "model": "sonnet" }, { "provider": "codex", "model": "gpt-5.6-luna" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    },
    "world": {
      "role": "agents/world.md",
      "owns": ["Source/*/World/*"],
      "chain": [ { "provider": "codex", "model": "gpt-5.6-luna" }, { "provider": "claude", "model": "sonnet" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    },
    "content": {
      "role": "agents/content.md",
      "owns": ["Content/_Game/Data/Text/*"],
      "chain": [ { "provider": "codex", "model": "gpt-5.6-luna", "effort": "low" }, { "provider": "claude", "model": "haiku" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    },
    "tools": {
      "role": "agents/tools.md",
      "owns": ["Tools/*", "docs/DEVLOG.md"],
      "chain": [ { "provider": "codex", "model": "gpt-5.6-luna", "effort": "low" }, { "provider": "claude", "model": "haiku" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    },
    "reviewer": {
      "role": "agents/reviewer.md", "sandbox": "read-only", "owns": [],
      "chain": [ { "provider": "codex", "model": "gpt-5.6-luna" }, { "provider": "claude", "model": "sonnet" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    },
    "artcritic": {
      "role": "agents/artcritic.md", "sandbox": "read-only", "owns": [],
      "chain": [ { "provider": "claude", "model": "sonnet" }, { "provider": "agy", "model": "claude-sonnet-4-6" } ]
    }
  }
}
```
Notes:
- `content` is the new agent: it writes the CSVs with English text under `Content/_Game/Data/Text/` (headlines, chat, boss, anchor, endings) inside the caps of GAME_DESIGN §8. Needs `agents/content.md` (copy `gameplay.md`, replace the body with "write only CSV/MD text within the caps; short; fictional; all-ages; no real names; keep the ids from `Events.csv`").
- `world` replaces the template `physics` (owns `Source/*/World/*`: event player, patterns, city mood, hotspots, recon camera). Needs `agents/world.md`. Copy `physics.md` and adapt. Delete `agents/physics.md` from the project to avoid confusion.
- `gameplay` also owns `Tests/` (Automation tests of the rating calculator).
- The `Source/*/Physics/*` and `Content/_Game/{Physics,Economy,UI,...}` entries from the template are intentionally dropped: **workers cannot write binary assets anyway**.
- Model routing logic: Claude Sonnet (best at integration code + UMG-in-C++) for gameplay/ui; Codex for `world` (self-contained actor code, tends to be strong on algorithmic code), content/tools (cheap, low effort), review (cross-model on purpose). `artcritic` needs vision: Claude or agy.
- **When Claude is exhausted:** `dispatch.ps1` falls through automatically; add `-Skip claude` for speed. For main: `Tools\main.ps1 -Project Projects\LiveAtNine -With codex`. Codex main has the same MCP (§4.1) and the same files.
- `agy` is the third fallback only; it has had artifact-style outputs the hub cannot read: when agy is the provider, always tell it "write results into files in the worktree and summarise in the reply".

## 6. Art direction (proposal; main finalizes `docs/ART.md` sections 1–3 within hour 1, then it is LOCKED)
**Look statement:** *"A toy-box city seen through a retro TV: warm paper-toy colours, thick navy outlines, one hot red-orange for everything that matters."*
- **Palette (max 7):** Ink/outline `#1B1F3B` · Key light `#FFE3B0` · Shadow/fill `#7C8CFF` (cool, never black) · Accent 1 (rating/live) `#FF5A3C` · Accent 2 (cat/cute) `#FF8FB8` · Neutral light `#FFF6E5` · Ground `#A8D5BA` (use 3 value steps `#8FC4A4 / #A8D5BA / #C6E4CF`) · Glow `#FFF27A`. Everything else is a tint of these.
- **Shapes:** chunky, rounded, low-poly toys; figurines have no legs animation, they slide with squash-and-stretch on a base disc.
- **Rendering:** 1 directional light with shadows (few cascades), sky light fill, no Lumen (`r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`), **post-process outline** + colour grade + subtle bloom + vignette + fixed exposure, tinted height fog. Master material + instances; textures are flat colour or tiny palette textures; **no photo textures**.
- **UI look:** dark navy panels, cream cards with thick outline, accent red only for rating/live. CRT frame (procedural scanlines + slight curvature) around the Broadcast phase only (do not hurt readability in Edit).
- **Shot list (ART.md §5):** S1 title/hero (diorama + TV frame) · S2 Edit screen · S3 Broadcast mid-hurricane · S4 city at high Fear · S5 city at high Catness · S6 Debrief. Capture with `cap.py`/`pie.sh` into `docs/art/<date>/`; run `artcritic`; max 3 rounds per milestone; **keep before/after images for the dev log**.

## 7. Asset list (what to get, from where, how many)
Source priority for every row: **(1) already ours** → **(2) Kenney/Quaternius CC0** → **(3) Sketchfab CC0/CC-BY via `sfsearch.py`** → **(4) Fab free (human adds)** → **(5) Meshy/fal generation** → **(6) other open sites (Poly Pizza, OpenGameArt, Itch asset packs)**. Check the licence per item; log it in THIRD_PARTY.md; credit CC-BY. Poly budget: props ≤ 2k tris, buildings ≤ 5k, figurines ≤ 1.5k; total scene ≤ ~1500 draw calls (use ISM/HISM for crowds and rain).
### 7.1 3D models
| Need | Qty | First try | Fallback |
|---|---|---|---|
| City buildings + roads (3 districts, toy look) | ~25 pieces | Kenney City Kits (Commercial/Suburban/Roads: **already in the prototype's `RawAssets`/ThirdParty, CC0**) + Kenney Industrial/Harbor-like pieces | Sketchfab low-poly buildings CC-BY |
| Trees, bushes, rocks | ~6 | Kenney Nature Kit (CC0) | Quaternius |
| Vehicles | 4–5 | Kenney Car Kit (CC0, already ours) | Sketchfab |
| **Figurines (people)** | 4–6 variants | Kenney "Blocky/Mini Characters" (CC0) as static meshes on a disc | Meshy "toy figurine, chibi, flat colours" |
| **Cats** (normal, sitting-on-roof, parade, giant uses scale) | 3 variants | Quaternius animal packs / Poly Pizza low-poly cats (CC0/CC-BY, verify) | Meshy |
| Event props: fish, pigeons, debris (chairs, barrels, bikes, signs), water plane, UFO saucer, light cone | ~10 | Kenney Space Kit (UFO) + Kenney props; fish/pigeon from Quaternius | Meshy |
| TV studio set (desk, CRT TV frame, camera, mic) | 4 | Sketchfab CC-BY | Meshy |
| ZoomPop can + billboard + blimp | 3 | Meshy (can) + fal texture | primitive + label texture |
| Sky/background (TV-frame backdrop) | 1 | procedural sky colour | fal 2D |
### 7.2 2D / UI art
| Need | Qty | Source |
|---|---|---|
| Event icons (16) + tone icons (4) + segment portraits (3) + stat icons (4) | 27 | **fal** image model; one prompt prefix, flat 2-colour icons on transparent/plain bg → palette-tint in a script |
| Portraits: Chip (anchor), Dolores (boss), Mr. Mittens | 3 | fal |
| Logos: KRZY-TV, ZoomPop, Channel 3 | 3 | fal (check they do not resemble real logos) |
| Card frame, buttons, bars | ~10 | **built in UMG code (rounded boxes)**, no art needed |
| CRT scanline/curvature, outline, vignette | 3 | **procedural materials** (main builds) |
| Fonts | 2 | Google Fonts (OFL): Bungee (display) + Nunito (body). **OPEN** |
### 7.3 Audio
| Need | Qty | Source |
|---|---|---|
| News jingle (title/debrief), tension bed (edit), broadcast bed, win/lose stingers | 5 | WeLoveIndies (non-commercial licence, listed) or Freesound CC0; or short loops generated by fal audio models (verify licence terms) |
| SFX: UI click/place/slot, shutter, whoosh, splash, meow (3), crowd murmur, rain, wind, UFO hum, applause, ticker beep, strike | ~25 | Freesound CC0, Kenney Audio (CC0), prototype's `StationAudio` synth for UI |
| Voices | babble | `StationAudio::Speak` (babble per seed) + on-screen captions. TTS = stretch S3 |
### 7.4 Textures/materials
Flat colours + one small noise/dither texture. PBRgen only if a tileable ground is needed.

## 8. Schedule (CDMX). Gates are pass/fail; if a gate fails, apply the cut list (§10) immediately, do not negotiate.
**Humans** decide look/fun, playtest, do Fab/web downloads, and submit. **Main** integrates, owns the editor. **Workers** do parallel code/text/tools. Playtest by a human at every gate: *is it fun, is the first minute clear, does anything look broken*.

### Day 1 (Nov 11 23:00 → Nov 12): "ugly but fun"
| When | Who | What | Gate |
|---|---|---|---|
| 23:00–00:00 | humans + main | §2 project setup; main reads this plan, loads skills, writes `DECISIONS.md` (D1–D4), `ART.md` §1–3, CONTRACTS v1 (GAME_DESIGN §15), TASKS.md; `EDITOR_NOTES.md` stub; compile check | project opens, MCP answers, git has `init` commit |
| 00:00–01:00 | main | Dispatch **T1, T2, T3, T4** in parallel (below); meanwhile main builds the gray-box diorama level `L_Fernwick` (3 districts as boxes, 4 hotspot spheres, studio desk) and the orbit camera pawn stub | all four branches committed |
| 01:00–02:30 | main | Review (T-rev1) + merge T1–T4; import DataTables from CSVs; wire GameMode → `ULanRunSubsystem` → UI | first **cube playthrough of one day** |
| — sleep slot (humans) — | agents may continue only reviewed tasks: **T5, T6** | | |
| 09:00–13:00 | main + humans | Fix list from playtest; connect World patterns to Broadcast; first real asset pass (kits) | **GATE G1 (~13:00): one full day playable with placeholders; the Hurricane+Cute vs Rain+Fear test (§10 first-hour rule) produces visibly different diorama + rating.** If NOT: stop, retune/redesign for 1 hour max, else apply §10 cut 1. |
| 13:00–19:00 | workers | **T7 (7 days data), T8 (text content), T9 (assets import list), T10 (city mood)** in parallel | |
| 19:00–23:00 | main | Integrate, **Shipping package #1**, fps via F3 overlay, upload with butler to the (draft) itch page | **GATE G2: a Shipping zip launches on the dev laptop** |

### Day 2 (Nov 13): "7 days + pretty"
- Morning: 7-day progression complete, contract/ending logic, strikes, quotas (T11), pause/settings, title/contract screens (T12).
- Midday: art pass v1: palette materials, outline PP, lighting, kits placed, figurines/cats, UI restyle. `artcritic` loop round 1–2 (ART.md §7).
- Afternoon: audio import + hooks (T13); anchor babble + captions.
- Evening: **GATE G3: full 7-day run playable start to finish, ugly allowed, no crash; Shipping package #2.** Humans play it twice and write down all complaints; main triages into TASKS.md.

### Day 3 (Nov 14): "content + polish"
- Morning: fixes from G3, tuning of the rating numbers from playtests (only CSV edits).
- Midday: juice pass (squash-and-stretch, screen shake, feedback sounds, transitions), tutorial overlay Day 1, Debrief polish (T14).
- Afternoon: **optional Spanish pass** (`content` translates the `es` column, humans proofread, enable the Settings toggle only if complete and the accents render), art round 3, credits screen, video capture plan (record in-engine, 30–60 s, gameplay in first 5 s).
- Evening: **GATE G4 (≈ 20:00): content complete + Shipping package #3 + first draft dev log + itch page text/screenshots.** After G4 only bug fixes and polish, no new features. Stretch list only if everything else is green.

### Day 4 (Nov 15): "ship"
| When | What |
|---|---|
| 00:00–08:00 | bug-fix only; humans sleep; agents may run `reviewer` over the diff of the last day |
| 08:00 | **FEATURE FREEZE.** Only crashers, soft-locks, and text/UI glitches |
| 10:00 | Final Shipping build (`Tools\package.ps1`), clean-machine test if possible (run from a different folder; no editor open) |
| 12:00 | Zip `TeamName_LiveAtNine.zip` (< 1 GB), upload by butler + web form; record the 30–60 s video (gameplay in first 5 s) |
| 13:00 | DEVLOG final + `devlog2html.py` → publish as an itch devlog; itch page complete (English, credits, tools used, AI usage) |
| 15:00 | **Submit on the jam page** (target 4+ hours before deadline; deadline 19:59). Spare time only for re-download and test the submitted zip |

## 9. Task briefs (how `main` dispatches; every brief is self-contained)
**Brief format (copy into every `docs/tasks/T##-*.md`):**
```
# T## <name> (agent: <agent>)
Context: read AGENTS.md, docs/GAME_DESIGN.md (sections: ...), docs/CONTRACTS.md (contracts: ...). Do not read other files unless needed.
Goal: <one paragraph>
Files you may create/edit: <paths, must match owns>
Interfaces you implement / consume: <exact names from CONTRACTS.md>
Data: <CSV names and columns, if any>
Done when: <observable checks, including the automation test or compile>
Do not: <explicit non-goals>
Report: files changed, assumptions about contracts, what main must do in the editor (assets, DataTable imports, level placement), open questions.
```
**Initial tasks (Day 1):**
| ID | Agent | Task | Depends | Done when |
|---|---|---|---|---|
| T1 | gameplay | `FLanEventRow`, `FLanStats`, enums (`EDayPhase`, `ETone`, `EEventPattern`), `URatingCalculator::Evaluate/Preview` as **pure C++**, exactly GAME_DESIGN §10; Automation test `LiveAtNine.Rating` with ≥ 8 cases (escalation, repeat, cat decay, truth factor, clamp, determinism with seed) | contracts v1 | compiles; test cases written; CSV column list in report |
| T2 | gameplay→(same agent, 2nd dispatch after T1 merge) | `ULanRunSubsystem` state machine (§5), delegates and API of CONTRACTS "RunState"; hand dealing from a deck with seed; strikes/quota/contract check/ending selection | T1 | compiles; a headless Automation test steps a full 7-day run with scripted picks |
| T3 | ui | (all text through `LanText::T(Key)`, never literals; add a `LanText` registry with `en`/`es` lookup and fallback to `en`; Settings language toggle) Code-built UMG: Brief, Edit (storyboard 3 slots, hand, jokers row, tone buttons, preview bar, click-to-place AND drag-and-drop), Debrief, minimal HUD. Use `UIBuild.h` helpers; no `.uasset` | CONTRACTS RunState (mock the subsystem behind an interface for compile) | compiles; one `ULanUiPreviewComponent` that shows each screen with fake data for main's screenshot test |
| T4 | tools | `Tools\gen3d.py` (Meshy REST: text→3D, poll, download GLB to `RawAssets/meshy/`), `Tools\genimg.py` (fal REST: prompt prefix from `docs/ART.md`, N images to `RawAssets/fal/`), both log to `docs/TOOLS.md` format, read keys from env; `Tools\credits.py` builds the Credits text from `docs/THIRD_PARTY.md` | – | each script runs `--help`; a dry-run mode prints the request without spending credits |
| T5 | world | `ALanHotspot`, `ALanReconPawn` (orbit/pan/zoom clamped, click raycast), `ALanEventPlayer` with the 8 patterns of §7 driven by `FLanEventRow` (ISM-based, pooled, no skeletal) | T1 types | compiles; `PlayBeat` fires `OnBeatFinished` |
| T6 | content | Seed CSVs under `Content/_Game/Data/Text`: `Events.csv`, `Tones.csv`, `Segments.csv`, `Days.csv` EXACTLY from GAME_DESIGN §6/§9 (column names = struct fields) | T1 struct fields | CSVs parse; row counts match |
| T7 | content | (text files use columns `Key,en,es`; fill only `en`, leave `es` empty for now) Text caps §8: headlines, chat, boss, anchor, fact lines, endings | T6 | counts within caps; no real names |
| T8 | world | `ALanCityMood` thresholds and pooled spawns (§7) | T5 | `Apply(Stats)` unit-testable pure helpers |
| T9 | tools | `Tools\import_assets.py`-style script (wraps `ue_import_glb.py`/`sfpipe.py`) driven by `docs/ASSETS.csv` (name, source, license, url, target path) so imports and THIRD_PARTY rows come from one file | – | one CSV row imports one asset (dry run) |
| T10 | reviewer | cross-model review of each merged branch before merge; checklist: contracts honoured, iGPU rules, no gameplay literals in code, text caps | – | numbered findings |
(Day 2+ tasks T11–T14 are written by main from the gate results; keep each ≤ 1 file area.)
**Parallelism rule:** one agent per set of files; ≤ 4 workers at once (quota and review bandwidth). Main reviews each worker report before merging: `git -C _worktrees\LiveAtNine-<agent> log -1 --stat`, compile, run the test, **then** `dispatch reviewer`, then merge.

## 10. Cut list (in this order, when behind) and first-hour rule
0. **Spanish translation** (keep the English-only game; hide the toggle).
1. 7 days → 5 days (GAME_DESIGN §4).
2. Drag-and-drop → click-to-place only.
3. Jokers → ZoomPop only.
4. Chat bubbles → rating meter only (keep stat changes).
5. Rival complication, live-interview complication.
6. Ending count 6 → 3.
7. City mood: keep only Cat + Fear.
8. Title screen contract select → fixed contract.
Never cut: rating preview bar, diorama reactions to the broadcast, Shipping package, credits, dev log.
**First-hour rule (Day 1, after T1–T3 merge):** one day playable in cubes + text. If a human cannot predict roughly what a card+tone does from the preview bar, the model is too opaque: fix the UI/numbers first.

## 11. Context-loss protocol (long session)
- `main` writes to `docs/TASKS.md` after every dispatch/merge, and to `docs/DECISIONS.md` for every non-obvious choice (format: `D# date | decision | why | alternatives rejected`). Keep both short; they are the memory.
- `docs/EDITOR_NOTES.md`: every MCP quirk, asset path pattern, or script command that took >10 minutes to discover.
- **DEVLOG cadence (decided by the humans): one HTML dev log PER DAY, plus an extra one whenever something notable happens** (a gate passed/failed, a big pivot, a notable AI failure, a first Shipping build). Rules for `main`:
  1. `docs/DEVLOG.md` is the single source. Sections: `## Day 0 (pre-jam, Nov 11)` (declares: concept brainstorm, `_prejam` plan + design docs, reused generic tools from the prototype, no game code/assets), then `## Day 1 (Nov 12)`, `## Day 2 (Nov 13)`, `## Day 3 (Nov 14)`, `## Day 4 (Nov 15)`, and `## Extra: <topic>` for ad-hoc entries. Write the entry **as the day progresses** (append after each merge/gate), not from memory at the end.
  2. At the end of each day (and at each Extra), run: `python <hub>\Tools\devlog2html.py docs\DEVLOG.md docs\devlog\day1.html --title "Live at Nine - Day 1" --section "Day 1"` (`--section` emits only that block). Also regenerate the cumulative `docs\DEVLOG.html` (no `--section`). Files go in `docs/devlog/` (`day0.html`, `day1.html`, …, `extra-<slug>.html`) and are committed.
  3. Screenshots referenced in the log are copied to `docs/devlog/img/` and linked relatively; before posting on itch, main tells the humans which images to upload (itch devlogs need hosted images) or inlines small ones.
  4. The humans post each day's HTML as an itch devlog post (English). Keep a line "devlog posted: yes/no + URL" in TASKS.md. Day 4's post is the one linked in the submission (Glass Box).
  5. If a day is missed, write the entry at the next gate marking it as such; never leave a day empty.
- `docs/DEVLOG.md` (Glass Box): one entry per milestone, template: `## <date> <gate or milestone>` · *What the humans decided* · *What the AI agents did (which model, which task)* · *What failed or surprised us* · *Numbers (fps, build size, rating tests)* · *Screens (before/after paths)*. Be honest about AI failures: that is what the prize judges. Regenerate `DEVLOG.html` at each gate.
- When a context grows, **do not summarise in chat**; write the summary into TASKS.md "Next actions" (≤ 10 lines) and keep working. Fresh session = read AGENTS.md, TASKS.md, CONTRACTS.md, DECISIONS.md, then `git log --oneline -15` and `git branch --list "agent/*"`.
- `Tools\main.ps1` handoff prompt reads those files automatically (it has been updated to include `JAM_PLAN.md`, `GAME_DESIGN.md`, `DECISIONS.md`).

## 12. Kickoff prompt for `main` (paste after §2 step 5; Spanish chat)
```
Eres main. Lee en este orden: AGENTS.md, docs/JAM_PLAN.md (completo), docs/GAME_DESIGN.md (completo), docs/TASKS.md, docs/CONTRACTS.md, docs/TOOLS.md, docs/ART.md. Carga los skills unreal-mcp y unreal-skill. Luego, SIN preguntarme nada que ya esté decidido en esos documentos:
1) Verifica el MCP de Unreal (una llamada a la vez) y que el proyecto compila.
2) Crea docs/DECISIONS.md con lo ya decidido (D1: el jugador elige 1 de 3 contratos; D2: tonos se desbloquean por día: Fear+Cute día 1, Humor día 2, Outrage día 3; D3: fuentes Bungee + Nunito; D4: reconocimiento del día 1 con cámara orbital; D5: "Live at Nine" es título provisional y LiveAtNine solo el nombre en clave del proyecto, título final antes del día 3; D6: el juego es 100% en inglés por defecto y para todo lo público, con español opcional mediante un ajuste en Settings, sin literales de texto en C++, claves vía LanText::T y CSV con columnas Key,en,es), crea docs/EDITOR_NOTES.md y completa docs/ART.md secciones 1-3 con la propuesta del plan (hex incluidos). Abre docs/DEVLOG.md con la sección "Day 0 (pre-jam, Nov 11)" que declara el plan, el diseño y las herramientas reutilizadas, y genera docs/devlog/day0.html.
3) Escribe CONTRACTS v1 copiando GAME_DESIGN §15, crea agents/world.md y agents/content.md, sustituye agents.json por el del plan §5 y borra agents/physics.md.
4) Crea docs/tasks/T1..T6 con el formato del plan §9 y despacha T1, T3, T4, T5 en paralelo (en segundo plano). Mientras tanto construye el nivel gris L_Fernwick.
5) Actualiza docs/TASKS.md antes y después de cada paso. Responde en español, todo lo demás en inglés.
6) Al final de cada día (y en hitos importantes) genera el devlog en HTML según JAM_PLAN §11 y dime qué imágenes subir a itch.
Pregúntame solo lo que no esté decidido en DECISIONS.md / GAME_DESIGN.md.
```

## 13. Recommendations to main (things easy to miss)
1. **Decisions already taken by the humans (Nov 11), copy to DECISIONS.md:** D1 player picks 1 of 3 contracts · D2 tones unlock by day (Fear+Cute D1, Humor D2, Outrage D3) · D3 fonts Bungee + Nunito · D4 recon = orbit camera on all days · D5 "Live at Nine" provisional title, `LiveAtNine` = code name only, final title by Day 3. The humans delegated D1/D2 to main's judgement; if a gate shows they hurt the fun, change them and log why.
2. **Test the Shipping build on day 1** and keep a 10-line "Shipping checklist" in EDITOR_NOTES.md (editor-only guards, no `stat fps`, F3 overlay, audio, fullscreen toggle, Esc pause, DataTables cooked: check that CSV-imported DataTables are included in the cook via `DirectoriesToAlwaysCook` or are referenced by the map).
3. **Automation tests are free QA:** run them through `AutomationTestToolset` before every merge of gameplay code. The rating math must not regress silently.
4. **One screenshot per milestone** into `docs/art/<date>/`; they are the dev-log and the video storyboard.
5. **Keep frame cost visible:** F3 overlay (ms, draw calls if available) from Day 1; judge perf on the laptop, never on assumptions.
6. **Do not let agents invent content.** Anything that is not in GAME_DESIGN goes to DECISIONS.md as a proposal first.
7. **Do not spend credits blindly:** 1–3 candidates, look, then more. Log each use in TOOLS.md. Never export `ANTHROPIC_API_KEY`.
8. **Git hygiene:** commit after each merge; tag `g1`, `g2`, `g3`, `g4`, `submit`. The hub is not a repo: back up `Tools\` by copying into the project at Day 2 if it was changed.
9. **Quota:** switch main to `medium` effort for routine edits; keep `high` for architecture and debugging. If Claude hits its limit, run `Tools\main.ps1 -With codex` **in the project folder**, tell it to read TASKS.md, and continue. When Claude resets, switch back only at a clean task boundary (no half-merged branch).
10. **Fun test beats code:** at each gate hand the build to a human who has not seen it and watch their first 3 minutes silently. Their confusion goes into TASKS.md as bugs.
11. **Content safety:** all-ages, fictional, no hate/violence/real-person satire. If a joke needs a disclaimer, cut it.
12. **AI disclosure:** keep the list of every tool/model used (Claude Code, Codex, agy, Meshy, fal, Sketchfab assets…) in `docs/TOOLS.md`; the submission form asks for it.

## 14. Submission checklist (also in `docs/JAM_CHECKLIST.md`)
Zip `TeamName_GameName.zip` < 1 GB · video 30–60 s, gameplay in the first 5 s · devlog link (English; HTML version) · team name, members, **Epic account emails** · game name · **tools used (every AI tool)** · third-party assets (THIRD_PARTY.md) · itch page in English with controls (mouse only), credits and the AI/tool disclosure · re-download the uploaded zip and test it · submit ≥ 4 h before the deadline.
