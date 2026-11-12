# T16 Generated asset batch 1: 3D toys (agent: tools)
Context: read AGENTS.md, docs/TOOLS.md (rules: small batches, log every use), docs/ART.md (sections 1-2: toy-box look, flat colours, low poly), Tools/gen3d.py and Tools/credits.py, docs/JAM_PLAN.md section 7.1.
Goal: first batch of 6 low-poly toy-style models via Meshy (`python Tools/gen3d.py --prompt ... --name ... --poly low`), one candidate each, into `RawAssets/meshy/` (never Content/). Run `--dry-run` first and show the plan; then run for real ONE at a time, check the output file exists and its size is sane (<5 MB), and stop immediately on any API error (do not retry in a loop; report the error text, never the key).
Prompt style prefix for all: "chunky rounded low-poly toy figurine, flat solid colours, paper-toy look, single material palette of warm cream, navy, red-orange and pink, no text, no photo texture, on a plain base".
Items (name -> subject):
1. `toy_tower_a` -> a tall downtown office tower with a grid of windows
2. `toy_house_a` -> a small suburban house with a pitched roof and a chimney
3. `toy_cat_sit` -> a sitting cat figurine, pink and cream
4. `toy_figurine_a` -> a small round person figurine on a disc base, waving
5. `toy_car_a` -> a chunky toy taxi car
6. `toy_ufo_a` -> a small flying saucer with a dome and three lights
After each success: append a row to `docs/ASSETS.csv` (name,source,license,url,target_path; license = "Meshy (generated, commercial use per plan)", url = the task id/URL if returned, target_path /Game/_Game/ThirdParty/Meshy), add a line to the "Used" table in docs/TOOLS.md, and run `python Tools/credits.py` if it supports adding the entry (do not hand-edit THIRD_PARTY.md).
Hard limits: 6 generations total this task; no refine/texture/rig steps (low-poly preview only, if the script exposes it); do not read or print `.env`.
Report: files produced (path, size), any failures with the error text, credits used if the API reports it, open questions. Short.
