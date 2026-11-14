# Tools available (jam perks). Agents may use these without asking the human, within the rules below.

Keys live in `<hub>\.env` (loaded by `Tools\dispatch.ps1` / `Tools\main.ps1` as environment variables). Never write a key into a repo file, chat, log or DEVLOG. If a variable is empty, the tool is not available: say so, do not guess.

## Rules
1. **Log every use** in the "Used" table at the bottom (tool, what for, date). The submission form has a "Tools you used" field and some prizes depend on it (Hyper3D Rodin cash pool, NVIDIA).
2. **Credits are limited.** Generate in small batches (1-3 candidates), look at the result, then spend more. Prefer low-poly / small texture settings: target is a laptop iGPU.
3. **Only `main` imports into the editor.** Workers may call web APIs or scripts to generate files into `RawAssets/<tool>/`, never `Content/`. main imports, re-tints through the master material (ART.md) and lists them in `docs/THIRD_PARTY.md`.
4. Generated assets must match `docs/ART.md` (palette, detail level). If they do not, re-tint or reject.
5. No personal data or unreleased IP in prompts or uploads.

## Tool table
| Tool | Use | Programmatic access | Env var | Notes |
|---|---|---|---|---|
| Meshy | text/image -> 3D, texture, rig, animate | REST API + official MCP (`@meshy-ai/meshy-mcp-server`, npm) | `MESHY_API_KEY` | Pro 1 month / 1000 credits; auto-renews, cancel after the jam |
| Tripo | text/image -> 3D, auto-rig | REST API (platform.tripo3d.ai); only community MCP servers found | `TRIPO_API_KEY` | Perk valid until Nov 17; official Unreal plugin unverified |
| Hyper3D Rodin | image/text -> 3D, smart low-poly | REST API (`api.hyper3d.com/api/v2/rodin`); a DeemosTech Rodin3D skill and Rodin MCP exist (unverified) | `HYPER3D_API_KEY` | Perk expires Nov 20; list "Rodin" in Tools used |
| fal | image, video, audio, 3D models via one API | REST API + official MCP (`https://mcp.fal.ai/mcp`, Bearer `FAL_KEY`) | `FAL_KEY` | Personal account, $30 |
| PBRgen | tileable PBR materials from text/image | web app only (no API/MCP found) | - | Valid until Nov 15; human downloads maps into `RawAssets/pbrgen/` |
| WeLoveIndies | sound + music | web download only (account needed; no API/MCP) | - | Project-based licence, see `docs/AUDIO.md` for the flow; list in THIRD_PARTY.md |
| Claude API credits | extra LLM budget ($25) | Anthropic API | `ANTHROPIC_API_KEY_RESERVE` | Emergency only; setting `ANTHROPIC_API_KEY` makes Claude Code bill the API instead of the subscription |
| Cursor CLI (`cursor-agent`) | extra coding agent ($50 credits, 7 days, free plan) | installed, logged in (verified), provider `cursor` in `dispatch.ps1` | - (uses the logged-in account) | LAST in every worker chain, model `auto`; costs credits |
| iClone Personal / Rokoko | animation tools | desktop apps | - | only if the game needs mocap |
| Diversion | cloud version control | plugin | - | not used: project is git + LFS |

## MCP servers (optional, add to the project's `.mcp.json`, which is gitignored)
Only add one when its key is set, otherwise Claude Code logs a failing server. Template: `docs/mcp.tools.example.json`. Claude Code expands `${VAR}` from the environment, so main must be started via `Tools\main.ps1`.

## Used (fill in)
| Date | Tool | What for | Asset / file |
|---|---|---|---|

## Smoke test
Run `python <hub>\Tools\test_tools.py` after filling `<hub>\.env`; paste the result here.

## Cursor
Free plan + $50 in credits that expire 7 days after claiming. Treat it as a human-driven burst tool (big refactors, a second opinion) and it is the LAST provider in every worker chain (agents.json), so credits are spent only when claude/codex/agy fail. Skip it with `-Skip cursor`.
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a sitting cat figurine, pink and cream | RawAssets\meshy\toy_cat_sit.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a tall downtown office tower with a grid of windows | RawAssets\meshy\toy_tower_a.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a small suburban house with a pitched roof and a chimney | RawAssets\meshy\toy_house_a.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a small round person figurine on a disc base, waving | RawAssets\meshy\toy_figurine_a.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a chunky toy taxi car | RawAssets\meshy\toy_car_a.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a small flying saucer with a dome and three lights | RawAssets\meshy\toy_ufo_a.glb |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon of a raincloud with raindrops, thick navy outline, cream and red-orange, centered, plain solid background, no text | RawAssets\fal\icon_rain_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a row of toy cars stuck in a jam | RawAssets\fal\icon_traffic_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a group of small round people cheering | RawAssets\fal\icon_crowd_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a lightbulb switched off with a spark | RawAssets\fal\icon_blackout_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a street under rising water waves | RawAssets\fal\icon_flood_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a cat sitting on a rooftop | RawAssets\fal\icon_cat_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: three cats marching in a line | RawAssets\fal\icon_catparade_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a swarm of pigeons flying | RawAssets\fal\icon_pigeons_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a swirling spiral hurricane | RawAssets\fal\icon_hurricane_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: fish falling from a cloud | RawAssets\fal\icon_fishrain_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a round hole in the ground | RawAssets\fal\icon_sinkhole_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: flying chairs and boxes in the air | RawAssets\fal\icon_flying_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a flying saucer with a beam | RawAssets\fal\icon_ufo_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a giant cat face | RawAssets\fal\icon_giantcat_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a soda can with a lightning bolt | RawAssets\fal\icon_zoompop_1.jpg |
| 2026-11-12 | fal | text-to-image: flat 2-colour sticker icon, thick navy outline, cream and red-orange, ONE single centered object only, isolated on a plain solid pure white background, no scenery, no text: a person in a suit with glasses holding a microphone | RawAssets\fal\icon_expert_1.jpg |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a tall TV broadcast tower with a big round dish near the top and a small red light on the very top | RawAssets\meshy\landmark_tv_tower.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a harbor lighthouse next to a toy cargo crane and a tiny sailboat | RawAssets\meshy\landmark_harbor.glb |
| 2026-11-12 | Meshy | text-to-3D: chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, warm cream navy red-orange pink palette, no text, on a plain base: a small schoolhouse with a bell tower, a front door and a little flag | RawAssets\meshy\landmark_school.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/van.png (poly 12000) | RawAssets\meshy\city_van.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/cafe.png (poly 12000) | RawAssets\meshy\city_cafe.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/hq.png (poly 12000) | RawAssets\meshy\city_hq.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/bench.png (poly 12000) | RawAssets\meshy\city_bench.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/tower.png (poly 12000) | RawAssets\meshy\city_tower.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/shop.png (poly 12000) | RawAssets\meshy\city_shop.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/tree_big.png (poly 12000) | RawAssets\meshy\city_tree_big.glb |
| 2026-11-13 | Meshy | image-to-3D from concept crop ref/tree_small.png (poly 12000) | RawAssets\meshy\city_tree_small.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A street lamp post with a navy pole, a glowing warm lantern on a curved arm and a small colourful banner flag. stylized 3D game-ready prop, no ground base | RawAssets\meshy\city_lamp.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A mid-rise office tower with cream stone walls and rows of glass windows with navy frames, coral accent stripe, rooftop air conditioners and a water tank. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, small rooftop details, clean clay-free finish, no ground base | RawAssets\meshy\city_office1.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A tall slim glass skyscraper with teal blue glass, navy steel frame, a lit lobby entrance and a small antenna on the roof. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, small rooftop details, clean clay-free finish, no ground base | RawAssets\meshy\city_office2.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A five storey apartment building with balconies, plants on balconies, a green striped awning shop on the ground floor, pastel walls. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, small rooftop details, clean clay-free finish, no ground base | RawAssets\meshy\city_apartment.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A cosy suburban house with a coral pitched roof, brick chimney, front porch, white window frames and a small garden hedge. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, small rooftop details, clean clay-free finish, no ground base | RawAssets\meshy\city_house.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A harbor warehouse with corrugated metal roof, big sliding door, stacked red and teal shipping containers beside it, navy trim. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, small rooftop details, clean clay-free finish, no ground base | RawAssets\meshy\city_warehouse.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A cute schoolhouse with warm brick walls, white window frames, a small bell tower with a clock, a front staircase and a flag pole. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, clean clay-free finish, no ground base | RawAssets\meshy\city_school.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A red and white striped harbor lighthouse next to a small teal cargo crane and a wooden pier with barrels. stylized 3D game-ready diorama building, warm colourful hand-painted textures, navy window frames, coral and cream accents, clean clay-free finish, no ground base | RawAssets\meshy\city_lighthouse.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A town square fountain with a round stone basin, a tiered centre spout and a ring of small flower beds. stylized 3D game-ready diorama prop, warm colourful hand-painted textures, navy and cream and coral accents, clean clay-free finish, no ground base | RawAssets\meshy\city_fountain.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A bus stop shelter with glass walls, a bench inside, a route sign post and a small trash bin. stylized 3D game-ready diorama prop, warm colourful hand-painted textures, navy and cream and coral accents, clean clay-free finish, no ground base | RawAssets\meshy\city_busstop.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): A stack of colourful shipping containers in red, teal and cream with a small yellow forklift. stylized 3D game-ready diorama prop, warm colourful hand-painted textures, navy and cream and coral accents, clean clay-free finish, no ground base | RawAssets\meshy\city_containers.glb |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): soft toy button click, short plastic pop | RawAssets\fal_audio\ui_click.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): wooden toy block placed on a table, soft thud | RawAssets\fal_audio\card_place.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): magnetic snap click of a toy piece locking in | RawAssets\fal_audio\slot_snap.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): retro news camera shutter click with a short flash | RawAssets\fal_audio\shutter.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): soft cartoon whoosh transition | RawAssets\fal_audio\whoosh.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): short digital news ticker beep, two tones | RawAssets\fal_audio\ticker_beep.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cartoon wrong-answer buzzer, comedic | RawAssets\fal_audio\strike.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small crowd cheering and clapping, cartoon | RawAssets\fal_audio\cheer.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small crowd cartoon boo, disappointed groan | RawAssets\fal_audio\boo.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): bright upbeat TV news theme sting, brass and synth | RawAssets\fal_audio\jingle_title.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): triumphant short playful fanfare win stinger | RawAssets\fal_audio\stinger_win.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): sad trombone wah wah wah lose stinger, cartoon | RawAssets\fal_audio\stinger_lose.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cute cartoon cat meow, short | RawAssets\fal_audio\meow_1.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cute kitten meow, higher pitch | RawAssets\fal_audio\meow_2.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): grumpy cat meow, low | RawAssets\fal_audio\meow_3.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small cartoon water splash | RawAssets\fal_audio\splash.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): gentle rain on a rooftop, seamless loop | RawAssets\fal_audio\rain_loop.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): audience applause in a TV studio | RawAssets\fal_audio\applause.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cartoon UFO hovering hum, wobbly sci-fi | RawAssets\fal_audio\ufo_hum.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): crowd murmur in a city plaza, background loop | RawAssets\fal_audio\crowd_murmur.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): rubber stamp thump on paper | RawAssets\fal_audio\stamp.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): TV camera record start beep | RawAssets\fal_audio\record_beep.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small desk bell ding | RawAssets\fal_audio\bell.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cute bubble pop | RawAssets\fal_audio\pop.mp3 |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): soft toy button click, short plastic pop | RawAssets\fal_audio\ui_click.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): wooden toy block placed on a table, soft thud | RawAssets\fal_audio\card_place.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): magnetic snap click of a toy piece locking in | RawAssets\fal_audio\slot_snap.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): retro news camera shutter click with a short flash | RawAssets\fal_audio\shutter.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): soft cartoon whoosh transition | RawAssets\fal_audio\whoosh.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): short digital news ticker beep, two tones | RawAssets\fal_audio\ticker_beep.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cartoon wrong-answer buzzer, comedic | RawAssets\fal_audio\strike.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small crowd cheering and clapping, cartoon | RawAssets\fal_audio\cheer.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small crowd cartoon boo, disappointed groan | RawAssets\fal_audio\boo.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): bright upbeat TV news theme sting, brass and synth | RawAssets\fal_audio\jingle_title.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): triumphant short playful fanfare win stinger | RawAssets\fal_audio\stinger_win.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): sad trombone wah wah wah lose stinger, cartoon | RawAssets\fal_audio\stinger_lose.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cute cartoon cat meow, short | RawAssets\fal_audio\meow_1.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cute kitten meow, higher pitch | RawAssets\fal_audio\meow_2.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): grumpy cat meow, low | RawAssets\fal_audio\meow_3.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small cartoon water splash | RawAssets\fal_audio\splash.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): gentle rain on a rooftop, seamless loop | RawAssets\fal_audio\rain_loop.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): audience applause in a TV studio | RawAssets\fal_audio\applause.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cartoon UFO hovering hum, wobbly sci-fi | RawAssets\fal_audio\ufo_hum.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): crowd murmur in a city plaza, background loop | RawAssets\fal_audio\crowd_murmur.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): rubber stamp thump on paper | RawAssets\fal_audio\stamp.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): TV camera record start beep | RawAssets\fal_audio\record_beep.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): small desk bell ding | RawAssets\fal_audio\bell.wav |
| 2026-11-13 | fal | sound-effects (fal-ai/elevenlabs/sound-effects/v2): cute bubble pop | RawAssets\fal_audio\pop.wav |
| 2026-11-13 | fal | text-to-audio (fal-ai/stable-audio-25/text-to-audio): playful upbeat instrumental TV news background music, light synth pizzicato and soft drums, loopable, no vocals, 110 bpm | RawAssets\fal_audio\music\bed_broadcast.wav |
| 2026-11-13 | fal | text-to-audio (fal-ai/stable-audio-25/text-to-audio): quirky suspenseful instrumental bed, ticking clock, plucked bass and light percussion, loopable, no vocals, 90 bpm | RawAssets\fal_audio\music\bed_tension.wav |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.1.intro en voice=Rachel | RawAssets\fal_audio\voice\voice_en_reporter_1_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.1.intro es voice=Rachel | RawAssets\fal_audio\voice\voice_es_reporter_1_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.2.intro en voice=Sarah | RawAssets\fal_audio\voice\voice_en_reporter_2_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.2.intro es voice=Sarah | RawAssets\fal_audio\voice\voice_es_reporter_2_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.3.intro en voice=Charlie | RawAssets\fal_audio\voice\voice_en_reporter_3_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.3.intro es voice=Charlie | RawAssets\fal_audio\voice\voice_es_reporter_3_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.4.intro en voice=Laura | RawAssets\fal_audio\voice\voice_en_reporter_4_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.4.intro es voice=Laura | RawAssets\fal_audio\voice\voice_es_reporter_4_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.5.intro en voice=George | RawAssets\fal_audio\voice\voice_en_reporter_5_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.5.intro es voice=George | RawAssets\fal_audio\voice\voice_es_reporter_5_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.6.intro en voice=Jessica | RawAssets\fal_audio\voice\voice_en_reporter_6_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.6.intro es voice=Jessica | RawAssets\fal_audio\voice\voice_es_reporter_6_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.7.intro en voice=Brian | RawAssets\fal_audio\voice\voice_en_reporter_7_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.7.intro es voice=Brian | RawAssets\fal_audio\voice\voice_es_reporter_7_intro.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.1 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_anchor_generic_1.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.1 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_anchor_generic_1.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.2 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_anchor_generic_2.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.2 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_anchor_generic_2.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.3 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_anchor_generic_3.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.3 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_anchor_generic_3.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.4 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_anchor_generic_4.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.4 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_anchor_generic_4.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.5 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_anchor_generic_5.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.5 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_anchor_generic_5.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.6 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_anchor_generic_6.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) anchor.generic.6 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_anchor_generic_6.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.rain.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_rain_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.rain.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_rain_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.traffic.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_traffic_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.traffic.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_traffic_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.crowd.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_crowd_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.crowd.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_crowd_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.blackout.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_blackout_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.blackout.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_blackout_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flood.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_flood_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flood.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_flood_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.cat.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_cat_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.cat.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_cat_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.catparade.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_catparade_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.catparade.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_catparade_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.pigeons.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_pigeons_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.pigeons.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_pigeons_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.hurricane.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_hurricane_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.hurricane.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_hurricane_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.fishrain.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_fishrain_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.fishrain.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_fishrain_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.sinkhole.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_sinkhole_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.sinkhole.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_sinkhole_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flying.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_flying_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flying.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_flying_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.ufo.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_ufo_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.ufo.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_ufo_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.giantcat.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_giantcat_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.giantcat.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_giantcat_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.zoompop.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_zoompop_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.zoompop.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_zoompop_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.expert.anchor en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_expert_anchor.mp3 |
| 2026-11-13 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.expert.anchor es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_expert_anchor.mp3 |
| 2026-11-13 | fal | text-to-audio (fal-ai/stable-audio-25/text-to-audio): warm, playful, light jazzy pop for a quirky TV-news game title screen, gentle, 100 bpm, instrumental, no vocals, loopable | RawAssets\fal_audio\music\bed_menu.wav |
| 2026-11-13 | fal | text-to-audio (fal-ai/stable-audio-25/text-to-audio): curious, bouncy instrumental with light percussion and pizzicato, exploring a toy city, 110 bpm, no vocals, loopable | RawAssets\fal_audio\music\bed_recon.wav |
| 2026-11-13 | fal | text-to-audio (fal-ai/stable-audio-25/text-to-audio): classic TV news theme, confident brass and snare, energetic but not loud, newsroom, 120 bpm, instrumental, no vocals, loopable | RawAssets\fal_audio\music\bed_news.wav |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, a grey pigeon flying with both wings spread wide open in a gliding pose, purple-green neck, small orange beak, tiny feet tucked, no base, no stand | RawAssets\meshy\city_pigeon.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, a chubby orange and white fish with a big tail fin, side view, no base, no stand | RawAssets\meshy\city_fish.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): chunky toy pigeon flying, wings spread (2 variants generated by a retried run; city_pigeon.glb used) | RawAssets/meshy/city_pigeon.glb |
| 2026-11-13 | Meshy | text-to-3D (preview+refine, poly 12000): chunky toy fish, orange and white, big tail fin | RawAssets/meshy/city_fish.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A chubby orange tabby cat walking on four legs, mid-stride, all four paws visible, tail raised, round head with pointed ears, big eyes, whiskers. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\cat_walk.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A friendly pedestrian walking, mid-stride, casual jacket and jeans, sneakers, arms swinging, big head small body chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\person_walk.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A TV news anchor sitting upright, navy suit, coral tie, neat hair, hands resting on a desk, friendly confident smile, chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\anchor.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A professor expert standing, white lab coat, round glasses, grey hair, holding a clipboard, thoughtful pose, chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\expert.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A street news reporter standing, red jacket, holding a microphone up to the front, eager expression, chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\reporter.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A TV cameraman standing holding a big shoulder-mounted video camera pointing forward, teal vest, cap, chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\cameraman.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A giant fizzy soda can with a bright pink and teal swirl label, silver top with a bendy straw, bubbling foam on top, no text. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\soda_can.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A pedestrian standing looking down at a smartphone, hoodie and shorts, relaxed pose, chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\person_phone.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A person sitting on a bench reading a newspaper, legs bent, relaxed, scarf, chibi proportions. stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, navy cream coral accents, clean finish, no ground base | RawAssets\tripo\person_sit.glb |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.1.line en voice=Bill | RawAssets\fal_audio\voice\voice_en_expert_1_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.1.line es voice=Bill | RawAssets\fal_audio\voice\voice_es_expert_1_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.2.line en voice=George | RawAssets\fal_audio\voice\voice_en_expert_2_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.2.line es voice=George | RawAssets\fal_audio\voice\voice_es_expert_2_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.3.line en voice=Callum | RawAssets\fal_audio\voice\voice_en_expert_3_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.3.line es voice=Callum | RawAssets\fal_audio\voice\voice_es_expert_3_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.4.line en voice=Alice | RawAssets\fal_audio\voice\voice_en_expert_4_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.4.line es voice=Alice | RawAssets\fal_audio\voice\voice_es_expert_4_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.5.line en voice=Matilda | RawAssets\fal_audio\voice\voice_en_expert_5_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.5.line es voice=Matilda | RawAssets\fal_audio\voice\voice_es_expert_5_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.6.line en voice=Will | RawAssets\fal_audio\voice\voice_en_expert_6_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) expert.6.line es voice=Will | RawAssets\fal_audio\voice\voice_es_expert_6_line.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.1 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.1 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.2 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.2 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.3 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.3 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.4 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.4 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.5 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.5 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.6 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.6 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.7 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_open_7.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.open.7 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_open_7.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.1 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_outro_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.1 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_outro_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.2 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_outro_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.2 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_outro_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.3 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_outro_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.3 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_outro_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.4 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_outro_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.4 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_outro_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.5 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_outro_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.5 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_outro_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.6 en voice=Daniel | RawAssets\fal_audio\voice\voice_en_studio_outro_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) studio.outro.6 es voice=Daniel | RawAssets\fal_audio\voice\voice_es_studio_outro_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.1 en voice=Aria | RawAssets\fal_audio\voice\voice_en_reporter_ask_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.1 es voice=Aria | RawAssets\fal_audio\voice\voice_es_reporter_ask_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.2 en voice=Aria | RawAssets\fal_audio\voice\voice_en_reporter_ask_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.2 es voice=Aria | RawAssets\fal_audio\voice\voice_es_reporter_ask_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.3 en voice=Aria | RawAssets\fal_audio\voice\voice_en_reporter_ask_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.3 es voice=Aria | RawAssets\fal_audio\voice\voice_es_reporter_ask_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.4 en voice=Aria | RawAssets\fal_audio\voice\voice_en_reporter_ask_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.4 es voice=Aria | RawAssets\fal_audio\voice\voice_es_reporter_ask_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.5 en voice=Aria | RawAssets\fal_audio\voice\voice_en_reporter_ask_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.5 es voice=Aria | RawAssets\fal_audio\voice\voice_es_reporter_ask_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.6 en voice=Aria | RawAssets\fal_audio\voice\voice_en_reporter_ask_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) reporter.ask.6 es voice=Aria | RawAssets\fal_audio\voice\voice_es_reporter_ask_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.1 en voice=Liam | RawAssets\fal_audio\voice\voice_en_street_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.1 es voice=Liam | RawAssets\fal_audio\voice\voice_es_street_1.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.2 en voice=Charlotte | RawAssets\fal_audio\voice\voice_en_street_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.2 es voice=Charlotte | RawAssets\fal_audio\voice\voice_es_street_2.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.3 en voice=River | RawAssets\fal_audio\voice\voice_en_street_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.3 es voice=River | RawAssets\fal_audio\voice\voice_es_street_3.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.4 en voice=Chris | RawAssets\fal_audio\voice\voice_en_street_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.4 es voice=Chris | RawAssets\fal_audio\voice\voice_es_street_4.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.5 en voice=Eric | RawAssets\fal_audio\voice\voice_en_street_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.5 es voice=Eric | RawAssets\fal_audio\voice\voice_es_street_5.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.6 en voice=Lily | RawAssets\fal_audio\voice\voice_en_street_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.6 es voice=Lily | RawAssets\fal_audio\voice\voice_es_street_6.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.7 en voice=Roger | RawAssets\fal_audio\voice\voice_en_street_7.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.7 es voice=Roger | RawAssets\fal_audio\voice\voice_es_street_7.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.8 en voice=Aria | RawAssets\fal_audio\voice\voice_en_street_8.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.8 es voice=Aria | RawAssets\fal_audio\voice\voice_es_street_8.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.9 en voice=Will | RawAssets\fal_audio\voice\voice_en_street_9.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.9 es voice=Will | RawAssets\fal_audio\voice\voice_es_street_9.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.10 en voice=Matilda | RawAssets\fal_audio\voice\voice_en_street_10.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.10 es voice=Matilda | RawAssets\fal_audio\voice\voice_es_street_10.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.11 en voice=Callum | RawAssets\fal_audio\voice\voice_en_street_11.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.11 es voice=Callum | RawAssets\fal_audio\voice\voice_es_street_11.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.12 en voice=Sarah | RawAssets\fal_audio\voice\voice_en_street_12.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) street.12 es voice=Sarah | RawAssets\fal_audio\voice\voice_es_street_12.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.rain.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_rain_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.rain.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_rain_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.traffic.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_traffic_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.traffic.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_traffic_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.crowd.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_crowd_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.crowd.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_crowd_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.blackout.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_blackout_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.blackout.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_blackout_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flood.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_flood_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flood.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_flood_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.cat.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_cat_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.cat.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_cat_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.catparade.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_catparade_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.catparade.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_catparade_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.pigeons.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_pigeons_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.pigeons.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_pigeons_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.hurricane.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_hurricane_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.hurricane.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_hurricane_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.fishrain.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_fishrain_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.fishrain.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_fishrain_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.sinkhole.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_sinkhole_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.sinkhole.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_sinkhole_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flying.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_flying_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.flying.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_flying_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.ufo.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_ufo_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.ufo.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_ufo_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.giantcat.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_giantcat_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.giantcat.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_giantcat_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.zoompop.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_zoompop_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.zoompop.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_zoompop_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.expert.outro en voice=Daniel | RawAssets\fal_audio\voice\voice_en_event_expert_outro.mp3 |
| 2026-11-14 | fal | tts (fal-ai/elevenlabs/tts/multilingual-v2) event.expert.outro es voice=Daniel | RawAssets\fal_audio\voice\voice_es_event_expert_outro.mp3 |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A woman walking mid-stride, long wavy brown hair, yellow sundress, white sneakers, small red shoulder bag, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_woman_dress.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A man walking mid-stride, grey business suit, teal tie, brown briefcase, short black hair, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_man_suit.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A child walking mid-stride, green raincoat hood down, blue backpack, red boots, big smile, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_kid.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): An elderly woman walking slowly with a wooden cane, lilac cardigan, white hair bun, long skirt, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_elder.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A jogger running mid-stride, orange tank top, black shorts, headband, running shoes, ponytail, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_jogger.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A woman walking carrying two big paper shopping bags, red coat, blue jeans, black bob haircut, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_woman_bags.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A teenager walking mid-stride, purple hoodie, ripped jeans, big headphones around neck, skateboard under arm, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_teen.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A bike courier walking mid-stride, yellow jacket, cargo shorts, big delivery backpack, cap, dark skin, chibi proportions, stylized 3D game-ready diorama figure, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\pw_courier.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A cozy red armchair with cushions, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_armchair.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A blue city bicycle with a basket, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_bicycle.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A wooden shipping crate with metal corners, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_crate.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): An orange and white striped traffic cone, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_cone.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): An open yellow umbrella with a curved wooden handle, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_umbrella.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A green metal street trash can with a lid, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_bin.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A big yellow rubber duck with an orange beak, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_duck.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A small red wooden rowing boat with two oars, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\fl_boat.glb |
| 2026-11-14 | Tripo | text-to-3D (face_limit 12000): A cute cream and coral advertising blimp airship with a small gondola and tail fins, no text, stylized 3D game-ready diorama prop, warm colourful hand-painted textures, chunky rounded shapes, clean finish, no ground base | RawAssets\tripo\mood_blimp.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_man | RawAssets/tripo/rg_man_walk.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_woman_dress | RawAssets/tripo/rg_woman_dress_walk.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_kid | RawAssets/tripo/rg_kid_walk.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_elder | RawAssets/tripo/rg_elder_walk.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_jogger | RawAssets/tripo/rg_jogger_walk.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_woman_bags | RawAssets/tripo/rg_woman_bags_walk.glb |
| 2026-11-14 | Tripo | text-to-3D A-pose + animate_rig + animate_retarget preset:walk (55 credits): rg_courier | RawAssets/tripo/rg_courier_walk.glb |
