# Art bible

Single source of truth for how the game looks. `main` owns it; workers read it; every visual change is judged against it. **Fill sections 1-3 in the first hour of the jam, before any mechanic.**

**Look statement (one sentence):** _TODO: mood, shape language, colour, light, one focal point._

## 1. Palette (max 7 colours + neutrals)
| Role | Hex | Use |
|---|---|---|
| Key light | | |
| Shadow / fill | | |
| Accent 1 | | |
| Accent 2 | | |
| Neutral light | | |
| Ground | | needs 3+ value variations |
| Glow | | lights/emissive only |
Anything else is a tint of these, never a new colour.

## 2. Asset policy (one style)
- Base kit: _TODO (one pack)_. Everything else must be re-tinted through the master material, have no baked photo/lighting, and match the kit's detail level, or be replaced.
- Characters: one style. Textures: palette/Nearest. Materials: a master + few instances. UI: same palette, one font.

## 3. Lighting and post (iGPU: no Lumen, Nanite, Virtual Shadow Maps)
One directional key (shadows on, few cascades), cool skylight fill with no black shadows, ≤ 6 local lights without shadows, post volume with colour grade + subtle bloom + vignette + fixed exposure + tinted height fog. Target ≥ 30 fps on the dev laptop.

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
