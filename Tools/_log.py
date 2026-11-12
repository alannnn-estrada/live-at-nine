"""Small, dependency-free logging helper for asset API scripts."""
from datetime import date
from pathlib import Path


def log_use(root: Path, tool: str, purpose: str, asset_file: str) -> None:
    path = root / "docs" / "TOOLS.md"
    text = path.read_text(encoding="utf-8")
    row = f"| {date.today().isoformat()} | {tool} | {purpose} | {asset_file} |"
    if row not in text:
        path.write_text(text.rstrip() + "\n" + row + "\n", encoding="utf-8")
