"""Import assets listed in docs/ASSETS.csv into the Unreal project.

Stdlib dry-run validates every CSV source and prints deterministic import and
credit actions. Real import uses Unreal's AssetImportTask API and must run
inside the Unreal Editor Python runtime (Editor Scripting Utilities /
Python Editor Script Plugin). Outside that runtime the script exits with a
clear error. Repeated runs are idempotent: existing destination assets are
skipped, never overwritten silently. Credit rows for docs/THIRD_PARTY.md are
derived from the same manifest without duplicates.

Manifest columns: name,source,license,url,target_path
"""
from __future__ import annotations

import argparse
import csv
import re
import sys
from dataclasses import dataclass
from pathlib import Path

REQUIRED_COLUMNS = ("name", "source", "license", "url", "target_path")
THIRD_PARTY_HEADER = (
    "# Third-party assets\n\n"
    "| Name | Author | URL | License | Used-where |\n"
    "|---|---|---|---|---|\n"
)

# Extension -> Unreal factory hint (report-only; factory classes live in-editor).
FACTORY_BY_EXT = {
    ".glb": "UglTFImporterFactory / Interchange (glTF)",
    ".gltf": "UglTFImporterFactory / Interchange (glTF)",
    ".fbx": "UFbxFactory",
    ".obj": "UFbxFactory / Interchange",
    ".png": "UTextureFactory",
    ".jpg": "UTextureFactory",
    ".jpeg": "UTextureFactory",
    ".tga": "UTextureFactory",
    ".wav": "USoundFactory",
    ".ogg": "USoundFactory",
    ".ttf": "UFontFileImportFactory / Font Face",
    ".otf": "UFontFileImportFactory / Font Face",
    ".mp3": "USoundFactory",
}


@dataclass(frozen=True)
class AssetRow:
    name: str
    source: str
    license: str
    url: str
    target_path: str
    line_no: int

    @property
    def source_path(self) -> Path:
        return Path(self.source)

    @property
    def extension(self) -> str:
        return self.source_path.suffix.lower()

    @property
    def factory_hint(self) -> str:
        return FACTORY_BY_EXT.get(self.extension, f"unknown factory for {self.extension or '(no ext)'}")

    @property
    def destination_asset_path(self) -> str:
        package = self.target_path.rstrip("/")
        return f"{package}/{self.name}"

    @property
    def author(self) -> str:
        """Best-effort author label from URL host; credit row still carries the URL."""
        host = re.sub(r"^https?://(www\.)?", "", self.url.strip(), flags=re.I).split("/")[0]
        if "fonts.google" in host:
            return "Google Fonts"
        if "kenney" in host:
            return "Kenney"
        if "sketchfab" in host:
            return "Sketchfab"
        if host:
            return host
        return "unknown"


class ManifestError(ValueError):
    """Raised when ASSETS.csv is malformed or has duplicate keys."""


def project_root() -> Path:
    return Path(__file__).resolve().parent.parent


def load_manifest(path: Path) -> list[AssetRow]:
    if not path.is_file():
        raise ManifestError(f"manifest not found: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames is None:
            raise ManifestError("manifest has no header row")
        fields = [f.strip() for f in reader.fieldnames]
        missing = [c for c in REQUIRED_COLUMNS if c not in fields]
        if missing:
            raise ManifestError(f"manifest missing columns: {', '.join(missing)}")
        rows: list[AssetRow] = []
        seen_names: dict[str, int] = {}
        seen_targets: dict[str, int] = {}
        for index, raw in enumerate(reader, start=2):
            values = {key: (raw.get(key) or "").strip() for key in REQUIRED_COLUMNS}
            empty = [key for key, value in values.items() if not value]
            if empty:
                raise ManifestError(f"line {index}: empty fields: {', '.join(empty)}")
            name = values["name"]
            if name in seen_names:
                raise ManifestError(
                    f"line {index}: duplicate name '{name}' (also line {seen_names[name]})"
                )
            dest = f"{values['target_path'].rstrip('/')}/{name}"
            if dest in seen_targets:
                raise ManifestError(
                    f"line {index}: duplicate target '{dest}' (also line {seen_targets[dest]})"
                )
            seen_names[name] = index
            seen_targets[dest] = index
            rows.append(AssetRow(line_no=index, **values))
    return rows


def validate_sources(rows: list[AssetRow], root: Path) -> list[str]:
    """Return human-readable validation problems; empty list means OK."""
    problems: list[str] = []
    for row in rows:
        source = row.source_path
        resolved = source if source.is_absolute() else (root / source)
        if not resolved.is_file():
            problems.append(f"line {row.line_no}: source missing: {source.as_posix()}")
        if not row.target_path.startswith("/Game/"):
            problems.append(
                f"line {row.line_no}: target_path must start with /Game/: {row.target_path}"
            )
        if row.extension and row.extension not in FACTORY_BY_EXT:
            problems.append(
                f"line {row.line_no}: no known importer for extension {row.extension}"
            )
    return problems


def credit_row(row: AssetRow) -> str:
    used = row.target_path
    return (
        f"| {row.name} | {row.author} | {row.url} | {row.license} | {used} |"
    )


def existing_credit_keys(path: Path) -> tuple[set[str], set[str]]:
    """Return (names, urls) already listed in THIRD_PARTY.md."""
    if not path.is_file():
        return set(), set()
    names: set[str] = set()
    urls: set[str] = set()
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip().startswith("|"):
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if not cells or cells[0].lower() == "name":
            continue
        if all(set(c) <= {"-", ":"} for c in cells):
            continue
        names.add(cells[0])
        if len(cells) >= 3 and cells[2]:
            urls.add(cells[2])
    return names, urls


def credit_already_listed(row: AssetRow, names: set[str], urls: set[str]) -> bool:
    if row.name in names or row.url in urls:
        return True
    # Treat "Bungee-Regular" as covered by an existing "Bungee" row (prefix before '-').
    stem = row.name.split("-", 1)[0]
    return bool(stem) and stem in names


def plan_credit_actions(rows: list[AssetRow], third_party: Path) -> list[str]:
    names, urls = existing_credit_keys(third_party)
    actions: list[str] = []
    planned_names: set[str] = set()
    planned_urls: set[str] = set()
    for row in rows:
        if credit_already_listed(row, names | planned_names, urls | planned_urls):
            actions.append(f"CREDIT skip (already listed): {row.name}")
        else:
            actions.append(f"CREDIT add: {credit_row(row)}")
            planned_names.add(row.name)
            planned_urls.add(row.url)
    return actions


def apply_credit_actions(rows: list[AssetRow], third_party: Path) -> list[str]:
    """Append missing credit rows. Creates the file with header if absent."""
    if not third_party.exists():
        third_party.parent.mkdir(parents=True, exist_ok=True)
        third_party.write_text(THIRD_PARTY_HEADER, encoding="utf-8")
        print(f"Created {third_party}")
    names, urls = existing_credit_keys(third_party)
    added: list[str] = []
    text = third_party.read_text(encoding="utf-8")
    if not text.endswith("\n"):
        text += "\n"
    for row in rows:
        if credit_already_listed(row, names, urls):
            print(f"CREDIT skip (already listed): {row.name}")
            continue
        line = credit_row(row)
        text += line + "\n"
        names.add(row.name)
        urls.add(row.url)
        added.append(row.name)
        print(f"CREDIT add: {line}")
    if added:
        third_party.write_text(text, encoding="utf-8")
        print(f"Updated {third_party} (+{len(added)} row(s))")
    else:
        print(f"No credit changes for {third_party}")
    return added


def unreal_asset_exists(destination_asset_path: str) -> bool:
    import unreal  # type: ignore

    return bool(unreal.EditorAssetLibrary.does_asset_exist(destination_asset_path))


def import_with_asset_import_task(row: AssetRow, root: Path) -> str:
    """Import one file via unreal.AssetImportTask. Requires Unreal Python."""
    import unreal  # type: ignore

    source = row.source_path if row.source_path.is_absolute() else (root / row.source_path)
    dest_path = row.destination_asset_path
    if unreal_asset_exists(dest_path):
        return f"IMPORT skip (exists): {dest_path}"

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", row.target_path.rstrip("/"))
    task.set_editor_property("destination_name", row.name)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if unreal_asset_exists(dest_path):
        return f"IMPORT ok: {dest_path}"
    imported = list(task.get_editor_property("imported_object_paths") or [])
    if imported:
        return f"IMPORT ok: {imported[0]}"
    raise RuntimeError(
        f"AssetImportTask produced no asset for {row.name} "
        f"(source={source}, target={row.target_path}). "
        f"Factory hint: {row.factory_hint}"
    )


def in_unreal_runtime() -> bool:
    try:
        import unreal  # type: ignore  # noqa: F401

        return True
    except ImportError:
        return False


def dry_run(rows: list[AssetRow], root: Path, third_party: Path) -> int:
    print(f"DRY-RUN manifest rows: {len(rows)}")
    problems = validate_sources(rows, root)
    for row in rows:
        source = row.source_path if row.source_path.is_absolute() else (root / row.source_path)
        exists = source.is_file()
        print(
            f"IMPORT plan: {row.name} | source={row.source} "
            f"| exists={exists} | target={row.destination_asset_path} "
            f"| license={row.license} | factory={row.factory_hint}"
        )
    for action in plan_credit_actions(rows, third_party):
        print(action)
    if problems:
        print("VALIDATION FAILED:")
        for problem in problems:
            print(f"  - {problem}")
        return 1
    print("VALIDATION OK: all sources present, targets under /Game/, extensions known")
    print(
        "NOTE: real import requires Unreal Editor Python "
        "(Editor Scripting Utilities + Python Editor Script Plugin) "
        "and unreal.AssetImportTask"
    )
    return 0


def run_import(rows: list[AssetRow], root: Path, third_party: Path) -> int:
    if not in_unreal_runtime():
        raise SystemExit(
            "ERROR: unreal module not available. "
            "Run Tools/import_assets.py inside Unreal Editor Python "
            "(Python Editor Script Plugin + Editor Scripting Utilities enabled). "
            "Outside the editor use --dry-run only; main owns editor imports."
        )
    problems = validate_sources(rows, root)
    if problems:
        for problem in problems:
            print(f"  - {problem}")
        return 1
    for row in rows:
        print(import_with_asset_import_task(row, root))
    apply_credit_actions(rows, third_party)
    return 0


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    ap.add_argument(
        "--manifest",
        type=Path,
        default=None,
        help="CSV manifest (default: <project>/docs/ASSETS.csv)",
    )
    ap.add_argument(
        "--dry-run",
        action="store_true",
        help="Validate sources and print import/credit actions; no Unreal, no writes",
    )
    ap.add_argument(
        "--self-test",
        action="store_true",
        help="Run assert-based checks for malformed/duplicate rows and dry-run planning",
    )
    return ap


def _self_test() -> int:
    """Assert-based checks; no network, no Unreal, no project writes."""
    import tempfile

    root = project_root()
    manifest = root / "docs" / "ASSETS.csv"
    rows = load_manifest(manifest)
    assert len(rows) >= 1, "expected at least one row in docs/ASSETS.csv"
    assert rows[0].name, "first row must have a name"

    # Malformed: missing column
    try:
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "bad.csv"
            bad.write_text("name,source,license\nA,a,b\n", encoding="utf-8")
            load_manifest(bad)
        raise AssertionError("expected ManifestError for missing columns")
    except ManifestError as exc:
        assert "missing columns" in str(exc)

    # Malformed: empty field
    try:
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "empty.csv"
            bad.write_text(
                "name,source,license,url,target_path\n"
                "A,RawAssets/x.glb,CC0,https://example.com,/Game/_Game/X\n"
                ",RawAssets/y.glb,CC0,https://example.com,/Game/_Game/X\n",
                encoding="utf-8",
            )
            load_manifest(bad)
        raise AssertionError("expected ManifestError for empty fields")
    except ManifestError as exc:
        assert "empty fields" in str(exc)

    # Duplicate name
    try:
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "dup.csv"
            bad.write_text(
                "name,source,license,url,target_path\n"
                "Same,RawAssets/a.glb,CC0,https://example.com/a,/Game/_Game/A\n"
                "Same,RawAssets/b.glb,CC0,https://example.com/b,/Game/_Game/B\n",
                encoding="utf-8",
            )
            load_manifest(bad)
        raise AssertionError("expected ManifestError for duplicate name")
    except ManifestError as exc:
        assert "duplicate name" in str(exc)

    # Duplicate destination asset path (same name + same folder already covered by name;
    # keep an explicit destination collision message path for future column changes)
    try:
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "dup_dest.csv"
            # Force collision by reusing name (destination = target_path/name)
            bad.write_text(
                "name,source,license,url,target_path\n"
                "Prop,RawAssets/a.glb,CC0,https://example.com/a,/Game/_Game/Shared\n"
                "Prop,RawAssets/b.glb,CC0,https://example.com/b,/Game/_Game/Shared\n",
                encoding="utf-8",
            )
            load_manifest(bad)
        raise AssertionError("expected ManifestError for duplicate row")
    except ManifestError as exc:
        assert "duplicate" in str(exc)

    # Dry-run planning is deterministic and includes CREDIT lines
    with tempfile.TemporaryDirectory() as tmp:
        tp = Path(tmp) / "THIRD_PARTY.md"
        actions = plan_credit_actions(rows, tp)
        assert actions == plan_credit_actions(rows, tp), "credit plan must be deterministic"
        assert all(a.startswith("CREDIT ") for a in actions)
        # Simulate existing credit by exact name -> skip
        tp.write_text(
            THIRD_PARTY_HEADER + credit_row(rows[0]) + "\n",
            encoding="utf-8",
        )
        actions2 = plan_credit_actions(rows, tp)
        assert actions2[0].startswith("CREDIT skip"), actions2[0]
        # Simulate existing credit by URL / stem (Bungee vs Bungee-Regular)
        tp.write_text(
            THIRD_PARTY_HEADER
            + "| Bungee | Google Fonts | https://fonts.google.com/specimen/Bungee | OFL | Display font |\n",
            encoding="utf-8",
        )
        bun = next(r for r in rows if "Bungee" in r.name)
        actions3 = plan_credit_actions([bun], tp)
        assert actions3[0].startswith("CREDIT skip"), actions3[0]

    # Destination path helper
    sample = AssetRow(
        name="Widget",
        source="RawAssets/meshy/Widget.glb",
        license="CC0",
        url="https://example.com",
        target_path="/Game/_Game/ThirdParty/Meshy",
        line_no=2,
    )
    assert sample.destination_asset_path == "/Game/_Game/ThirdParty/Meshy/Widget"
    assert "glTF" in sample.factory_hint or "glb" in sample.factory_hint.lower()

    print("SELF-TEST OK")
    return 0


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if args.self_test:
        return _self_test()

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
