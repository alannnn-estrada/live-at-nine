# Art bible

Single source of truth for how the game looks. `main` owns it; workers read it; every visual change is judged against it. **Fill sections 1-3 in the first hour of the jam, before any mechanic.**

**Look statement (one sentence):** *A toy-box city seen through a retro TV: warm paper-toy colours, thick navy outlines, one hot red-orange for everything that matters.* **LOCKED (sections 1-3) on 2026-11-11.**

## 1. Palette (max 7 colours + neutrals)
| Role | Hex | Use |
|---|---|---|
| Ink / outline | `#1B1F3B` | outlines, UI navy panels, text |
| Key light | `#FFE3B0` | directional light tint, highlights |
| Shadow / fill | `#7C8CFF` | skylight/shadow tint (cool, never black) |
| Accent 1 (rating / live) | `#FF5A3C` | rating meter, LIVE, anything that matters |
| Accent 2 (cat / cute) | `#FF8FB8` | cats, Cute tone |
| Neutral light | `#FFF6E5` | cards, paper, UI cream |
| Ground | `#A8D5BA` | 3 value steps: `#8FC4A4` / `#A8D5BA` / `#C6E4CF` |
| Glow | `#FFF27A` | lights/emissive only, Humor tone |
Anything else is a tint of these, never a new colour. Tone colours: Fear `#FF5A3C`, Cute `#FF8FB8`, Outrage orange (tint of Accent 1), Humor `#FFF27A`.

## 2. Asset policy (one style)
- Base kit: Kenney (CC0) City/Car/Nature kits + Quaternius animals; chunky, rounded, low-poly toys. Figurines have no leg animation: they slide with squash-and-stretch on a base disc.
- Surface feel: soft-touch rubber or coated vinyl, satin-matte with broad soft highlights and only subtle texture. Keep crisp toy silhouettes; avoid photoreal wear, pores, fingerprints, greasy gloss, and exaggerated clay/plasticine dents or seams. The result should feel softly molded without looking like modeling clay.
- Everything else must be re-tinted through the master material, have no baked photo/lighting, and match the kit's detail level, or be replaced. No photo textures: flat colours or tiny palette textures only.
- Poly budget: props <= 2k tris, buildings <= 5k, figurines <= 1.5k; scene <= ~1500 draw calls (ISM/HISM for crowds, rain).
- Characters: one style. Materials: one master + few instances. UI: same palette, fonts Bungee + Nunito (D3); selectable modes and contracts use clear, game-like pictograms built from palette shapes, with their text labels retained.
- UI look: dark navy panels, cream cards with thick outline, red-orange only for rating/live. CRT frame (procedural scanlines + slight curvature) around the Broadcast phase only.

## 3. Lighting and post (iGPU: no Lumen, Nanite, Virtual Shadow Maps)
- One directional key (tint `#FFE3B0`, shadows on, few cascades), cool skylight fill (`#7C8CFF`), no black shadows, <= 6 local lights without shadows.
- `r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`, `r.Shadow.Virtual.Enable=0`, no Nanite on any mesh.
- Post volume: post-process outline (ink `#1B1F3B`) + colour grade + subtle bloom + vignette + fixed exposure + tinted height fog.
- Target >= 30 fps in a Shipping build on the dev laptop iGPU.

## 4. Composition and density
One focal point per shot; no empty area > ~10 m; ground with 3 value steps; consistent human scale; readable silhouettes; foreground/mid/background layers.

## 5. Fixed shot list
1280x720, same pose every time (`Tools/shots.json`, captured by `Tools/shots.ps1` into `docs/art/<date>/<id>.png`).
| id | what | why |
|---|---|---|
| S1 | hero / first impression | |
| S2 | main gameplay view | |
| S3 | secondary gameplay | |
| S4 | wide composition | |
| S5 | lighting extreme (night/dusk) | |
| S6 | HUD overlay | |

## 6. Review rubric (1-5, per shot)
Style coherence · Focal point · Colour harmony · Lighting/atmosphere · Density/ground · Readability · UI legibility.
**Pass:** every criterion ≥ 3 on every shot and average ≥ 3.5. The `artcritic` agent (vision) returns scores plus ranked, concrete engine-level fixes (material/light/post value), never adjectives.

## 7. Loop
Capture shots -> `dispatch.ps1 -Agent artcritic` with the image paths -> apply the top fixes -> recapture. Max 3 rounds per milestone. Keep before/after images: they are the best material for the dev log (Glass Box).
