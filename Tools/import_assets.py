"""Import assets listed in docs/ASSETS.csv into the Unreal project.

Stdlib --dry-run validates every CSV source and prints import/credit actions.
Real import uses unreal.AssetImportTask (Editor Python only). Existing assets
are skipped, never overwritten. Credit rows for docs/THIRD_PARTY.md come from
the same manifest without duplicates.

Manifest columns: name,source,license,url,target_path
"""
from __future__ import annotations

import argparse
import csv
import sys
import tempfile
from pathlib import Path
from urllib.parse import urlparse

REQUIRED = ("name", "source", "license", "url", "target_path")
CREDIT_HEADER = (
    "# Third-party assets\n\n"
    "| Name | Author | URL | License | Used-where |\n"
    "|---|---|---|---|---|\n"
)


class ManifestError(ValueError):
    pass


def project_root() -> Path:
    return Path(__file__).resolve().parent.parent


def load_manifest(path: Path) -> list[dict[str, str | int]]:
    if not path.is_file():
        raise ManifestError(f"manifest not found: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        if not reader.fieldnames:
            raise ManifestError("manifest has no header row")
        fields = [f.strip() for f in reader.fieldnames]
        missing = [c for c in REQUIRED if c not in fields]
        if missing:
            raise ManifestError(f"manifest missing columns: {', '.join(missing)}")
        rows: list[dict[str, str | int]] = []
        seen: set[str] = set()
        for line_no, raw in enumerate(reader, start=2):
            values = {k: (raw.get(k) or "").strip() for k in REQUIRED}
            empty = [k for k, v in values.items() if not v]
            if empty:
                raise ManifestError(f"line {line_no}: empty fields: {', '.join(empty)}")
            name = values["name"]
            if name in seen:
                raise ManifestError(f"line {line_no}: duplicate name '{name}'")
            seen.add(name)
            rows.append({**values, "line_no": line_no})
    return rows


def resolve_source(row: dict, root: Path) -> Path:
    source = Path(str(row["source"]))
    return source if source.is_absolute() else root / source


def dest_asset(row: dict) -> str:
    return f"{str(row['target_path']).rstrip('/')}/{row['name']}"


def author_of(url: str) -> str:
    host = (urlparse(url).hostname or "").removeprefix("www.")
    return host or "unknown"


def credit_line(row: dict) -> str:
    return (
        f"| {row['name']} | {author_of(str(row['url']))} | {row['url']} "
        f"| {row['license']} | {row['target_path']} |"
    )


def validate(rows: list[dict], root: Path) -> list[str]:
    problems: list[str] = []
    for row in rows:
        if not resolve_source(row, root).is_file():
            problems.append(f"line {row['line_no']}: source missing: {row['source']}")
        if not str(row["target_path"]).startswith("/Game/"):
            problems.append(
                f"line {row['line_no']}: target_path must start with /Game/: {row['target_path']}"
            )
    return problems


def existing_credits(path: Path) -> tuple[set[str], set[str]]:
    """Names and URLs already listed in THIRD_PARTY.md."""
    if not path.is_file():
        return set(), set()
    names: set[str] = set()
    urls: set[str] = set()
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip().startswith("|"):
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if not cells or cells[0].lower() == "name" or all(set(c) <= {"-", ":"} for c in cells):
            continue
        names.add(cells[0])
        if len(cells) >= 3 and cells[2]:
            urls.add(cells[2])
    return names, urls


def credit_listed(row: dict, names: set[str], urls: set[str]) -> bool:
    return str(row["name"]) in names or str(row["url"]) in urls


def plan_credits(rows: list[dict], third_party: Path) -> list[str]:
    names, urls = existing_credits(third_party)
    actions: list[str] = []
    for row in rows:
        if credit_listed(row, names, urls):
            actions.append(f"CREDIT skip (already listed): {row['name']}")
        else:
            actions.append(f"CREDIT add: {credit_line(row)}")
            names.add(str(row["name"]))
            urls.add(str(row["url"]))
    return actions


def apply_credits(rows: list[dict], third_party: Path) -> None:
    if not third_party.exists():
        third_party.parent.mkdir(parents=True, exist_ok=True)
        third_party.write_text(CREDIT_HEADER, encoding="utf-8")
        print(f"Created {third_party}")
    names, urls = existing_credits(third_party)
    text = third_party.read_text(encoding="utf-8")
    if not text.endswith("\n"):
        text += "\n"
    added = 0
    for row in rows:
        if credit_listed(row, names, urls):
            print(f"CREDIT skip (already listed): {row['name']}")
            continue
        line = credit_line(row)
        text += line + "\n"
        names.add(str(row["name"]))
        urls.add(str(row["url"]))
        added += 1
        print(f"CREDIT add: {line}")
    if added:
        third_party.write_text(text, encoding="utf-8")
        print(f"Updated {third_party} (+{added} row(s))")
    else:
        print(f"No credit changes for {third_party}")


def import_one(row: dict, root: Path) -> str:
    import unreal  # type: ignore

    dest = dest_asset(row)
    if unreal.EditorAssetLibrary.does_asset_exist(dest):
        return f"IMPORT skip (exists): {dest}"

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(resolve_source(row, root)))
    task.set_editor_property("destination_path", str(row["target_path"]).rstrip("/"))
    task.set_editor_property("destination_name", str(row["name"]))
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    if unreal.EditorAssetLibrary.does_asset_exist(dest):
        return f"IMPORT ok: {dest}"
    imported = list(task.get_editor_property("imported_object_paths") or [])
    if imported:
        return f"IMPORT ok: {imported[0]}"
    raise RuntimeError(f"AssetImportTask produced no asset for {row['name']} -> {dest}")


def dry_run(rows: list[dict], root: Path, third_party: Path) -> int:
    print(f"DRY-RUN manifest rows: {len(rows)}")
    problems = validate(rows, root)
    for row in rows:
        src = resolve_source(row, root)
        print(
            f"IMPORT plan: {row['name']} | source={row['source']} "
            f"| exists={src.is_file()} | target={dest_asset(row)} | license={row['license']}"
        )
    for action in plan_credits(rows, third_party):
        print(action)
    if problems:
        print("VALIDATION FAILED:")
        for problem in problems:
            print(f"  - {problem}")
        return 1
    print("VALIDATION OK")
    print("NOTE: real import needs Unreal Editor Python + AssetImportTask")
    return 0


def run_import(rows: list[dict], root: Path, third_party: Path) -> int:
    try:
        import unreal  # type: ignore  # noqa: F401
    except ImportError:
        raise SystemExit(
            "ERROR: unreal module not available. "
            "Run inside Unreal Editor Python, or use --dry-run outside the editor."
        ) from None
    problems = validate(rows, root)
    if problems:
        for problem in problems:
            print(f"  - {problem}")
        return 1
    for row in rows:
        print(import_one(row, root))
    apply_credits(rows, third_party)
    return 0


def self_test() -> int:
    root = project_root()
    rows = load_manifest(root / "docs" / "ASSETS.csv")
    assert rows, "expected rows in docs/ASSETS.csv"

    with tempfile.TemporaryDirectory() as tmp:
        bad = Path(tmp) / "bad.csv"
        bad.write_text("name,source,license\nA,a,b\n", encoding="utf-8")
        try:
            load_manifest(bad)
            raise AssertionError("expected missing-columns error")
        except ManifestError as exc:
            assert "missing columns" in str(exc)

        dup = Path(tmp) / "dup.csv"
        dup.write_text(
            "name,source,license,url,target_path\n"
            "Same,a.ttf,OFL,https://example.com/a,/Game/A\n"
            "Same,b.ttf,OFL,https://example.com/b,/Game/B\n",
            encoding="utf-8",
        )
        try:
            load_manifest(dup)
            raise AssertionError("expected duplicate-name error")
        except ManifestError as exc:
            assert "duplicate name" in str(exc)

        tp = Path(tmp) / "THIRD_PARTY.md"
        assert plan_credits(rows, tp) == plan_credits(rows, tp)
        tp.write_text(CREDIT_HEADER + credit_line(rows[0]) + "\n", encoding="utf-8")
        assert plan_credits(rows, tp)[0].startswith("CREDIT skip")

    print("SELF-TEST OK")
    return 0


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--manifest", type=Path, default=None, help="CSV manifest path")
    ap.add_argument("--dry-run", action="store_true", help="Validate + print plan; no Unreal/writes")
    ap.add_argument("--self-test", action="store_true", help="Assert checks for manifest/credits")
    args = ap.parse_args(argv)

    if args.self_test:
        return self_test()

    root = project_root()
    manifest = args.manifest or (root / "docs" / "ASSETS.csv")
    third_party = root / "docs" / "THIRD_PARTY.md"
    print(f"Reading manifest: {manifest}")
    try:
        rows = load_manifest(manifest)
    except ManifestError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1
    print(f"Loaded {len(rows)} asset row(s)")
    if args.dry_run:
        return dry_run(rows, root, third_party)
    return run_import(rows, root, third_party)


if __name__ == "__main__":
    raise SystemExit(main())
