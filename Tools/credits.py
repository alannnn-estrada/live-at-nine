"""Build game credits from the project's third-party asset table."""
import csv
import io
import argparse
import re
from pathlib import Path

HEADER = "| Name | Author | URL | License | Used-where |\n|---|---|---|---|---|\n"
DEFAULT = HEADER + "| Bungee | Google Fonts | https://fonts.google.com/specimen/Bungee | OFL | Display font |\n| Nunito | Google Fonts | https://fonts.google.com/specimen/Nunito | OFL | Body font |\n"


def rows(path):
    lines = path.read_text(encoding="utf-8").splitlines()
    result = []
    for line in lines:
        if not line.strip().startswith("|"):
            continue
        cells = re.split(r"\s*\|\s*", line.strip())[1:-1]
        if cells and not all(set(cell) <= {"-", ":"} for cell in cells):
            result.append(cells)
    return result[1:] if result and result[0][0].lower() == "name" else result


def main():
    argparse.ArgumentParser(description=__doc__).parse_args()
    root = Path(__file__).resolve().parent.parent
    source = root / "docs" / "THIRD_PARTY.md"
    if not source.exists():
        source.write_text("# Third-party assets\n\n" + DEFAULT, encoding="utf-8")
    data = rows(source)
    csv_path = root / "Content" / "_Game" / "Data" / "Text" / "Credits.csv"
    csv_path.parent.mkdir(parents=True, exist_ok=True)
    with csv_path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(("Key", "en", "es"))
        for index, row in enumerate(data, 1):
            if len(row) >= 5:
                writer.writerow((f"credits.{index}", f"{row[0]} — {row[1]} ({row[3]}) — {row[4]}", ""))
    out = root / "docs" / "CREDITS.md"
    lines = ["# Credits", "", "Third-party assets used by Live at Nine:", ""]
    lines.extend(f"- **{r[0]}** — {r[1]} ({r[3]}); {r[4]} — {r[2]}" for r in data if len(r) >= 5)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {csv_path}")
    print(f"Wrote {out}")


if __name__ == "__main__":
    main()
