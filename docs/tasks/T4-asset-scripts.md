# T4 Asset-generation scripts (agent: tools)
Context: read AGENTS.md, docs/TOOLS.md, docs/ART.md (sections 1-2), docs/JAM_PLAN.md section 4.3 only. Python 3 stdlib only (no pip installs). Keys come from environment variables only (`MESHY_API_KEY`, `FAL_KEY`); never print or write a key.

Goal: three small scripts under `Tools/` plus a shared log helper.
- `Tools/gen3d.py`: Meshy REST text->3D (`POST https://api.meshy.ai/openapi/v2/text-to-3d` preview then refine, poll the task, download the GLB to `RawAssets/meshy/<name>.glb`). Args: `--prompt`, `--name`, `--poly low|mid`, `--dry-run`. Appends a row to the "Used" table in `docs/TOOLS.md` (date, tool, what for, file). `--dry-run` prints the exact request (key redacted) and spends nothing.
- `Tools/genimg.py`: fal REST text->image (use the queue API `https://queue.fal.run/<model>`, default a fast flux-style model, make the model an arg). The prompt prefix is read from a fenced block tagged `style-prefix` in `docs/ART.md` if present, else a built-in default describing the look statement; N images to `RawAssets/fal/`. Same logging and `--dry-run`.
- `Tools/credits.py`: builds the Credits text from `docs/THIRD_PARTY.md` (table: name, author, URL, license, used-where) into `Content/_Game/Data/Text/Credits.csv` (columns `Key,en,es`, `es` empty) and `docs/CREDITS.md`; creates `docs/THIRD_PARTY.md` with the header row and Bungee + Nunito (OFL, Google Fonts) as the first two rows if it does not exist.
- `Tools/_log.py`: shared helper used by the first two.
Files you may create/edit: `Tools/*` and `docs/DEVLOG.md` ONLY. (`docs/TOOLS.md` Used-table rows are appended by the scripts at runtime, not by you now.)
Done when: each script runs `--help`; `gen3d.py` and `genimg.py` `--dry-run` print a request without network; `credits.py` runs on an empty-table THIRD_PARTY.md. Run them yourself to check.
Do not: spend credits, make network calls, read `.env`, touch `Source/` or `Content/`.
Report: files changed, how to call each script, open questions. Short.
