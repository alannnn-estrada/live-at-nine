# T9 asset importer (tools)

Read `AGENTS.md`, `docs/JAM_PLAN.md` T9, and `docs/TOOLS.md`.

Implement `Tools/import_assets.py`, driven by `docs/ASSETS.csv` (`name,source,license,url,target_path`). Provide a standard-library-only `--dry-run` that validates every source and prints deterministic import/credit actions. For actual import, use Unreal's Python `AssetImportTask` API and fail clearly outside the Unreal Python runtime. Keep repeated runs idempotent; do not overwrite an existing asset silently. Update/generate the corresponding `docs/THIRD_PARTY.md` rows from the same manifest without duplicates. Do not run an actual import; main owns editor imports. Add an assert-based check or a small test for malformed/duplicate rows and dry-run behavior.

Own only `Tools/*`; do not edit the manifest, `Content/`, `docs/THIRD_PARTY.md`, or editor assets. Run `--help` and the dry-run against the current manifest. Report editor/plugin requirements and any missing importer API.
