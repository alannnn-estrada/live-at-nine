"""Report expected voice clips, durations, and reporter intro-window violations."""
import csv, wave
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
def main():
    expected = []
    for source in ("Reporter.csv", "Anchor.csv", "Studio.csv", "Events.csv"):
        with (ROOT / "Content/_Game/Data/Text" / source).open(encoding="utf-8-sig", newline="") as f:
            for row in csv.DictReader(f):
                key = row["Key"]
                if key.endswith((".name", ".title")) or not row.get("en") or not row.get("es") or (source == "Events.csv" and not key.endswith(".anchor")): continue
                for lang in ("en", "es"): expected.append((key, lang))
    for key, lang in expected:
        path = ROOT / "RawAssets/fal_audio/voice" / f"voice_{lang}_{key.replace('.', '_')}.wav"
        if not path.exists(): print(f"MISSING {path.name}"); continue
        with wave.open(str(path)) as audio: duration = audio.getnframes() / audio.getframerate()
        warning = " WARNING: reporter intro exceeds 8 s" if key.endswith(".intro") and duration > 8 else ""
        print(f"OK {path.name} {duration:.2f}s{warning}")
if __name__ == "__main__": main()
