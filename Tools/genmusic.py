"""Generate the three loopable music beds with fal Stable Audio 2.5."""
import argparse, json, os, sys, time
from pathlib import Path
from urllib.request import Request, urlopen
sys.path.insert(0, os.path.dirname(__file__))
from _log import log_use

MODEL = "fal-ai/stable-audio-25/text-to-audio"
ROOT = Path(__file__).resolve().parent.parent
BEDS = {
    "bed_menu": "warm, playful, light jazzy pop for a quirky TV-news game title screen, gentle, 100 bpm, instrumental, no vocals, loopable",
    "bed_recon": "curious, bouncy instrumental with light percussion and pizzicato, exploring a toy city, 110 bpm, no vocals, loopable",
    "bed_news": "classic TV news theme, confident brass and snare, energetic but not loud, newsroom, 120 bpm, instrumental, no vocals, loopable",
}
def call(url, key, method="GET", payload=None):
    data = None if payload is None else json.dumps(payload).encode()
    with urlopen(Request(url, data=data, method=method, headers={"Authorization": f"Key {key}", "Content-Type": "application/json"}), timeout=120) as r: return json.loads(r.read().decode())
def main():
    p = argparse.ArgumentParser(); p.add_argument("--dry", action="store_true"); p.add_argument("--force", action="store_true"); args = p.parse_args()
    out = ROOT / "RawAssets/fal_audio/music"; out.mkdir(parents=True, exist_ok=True)
    jobs = [(name, prompt, out / f"{name}.wav") for name, prompt in BEDS.items() if args.force or not (out / f"{name}.wav").exists()]
    for name, prompt, path in jobs: print(f"{path} | {prompt} | estimated cost: $0.20")
    if args.dry: return
    key = os.getenv("FAL_KEY", "");
    if not key: raise SystemExit("FAL_KEY is not set")
    pending = {}
    for name, prompt, path in jobs: pending[name] = (prompt, path, call(f"https://queue.fal.run/{MODEL}", key, "POST", {"prompt": prompt, "seconds_total": 30}))
    while pending:
        for name, (prompt, path, q) in list(pending.items()):
            status = call(q["status_url"], key)
            if status.get("status") in ("FAILED", "CANCELED"): print("FAILED", name, status); del pending[name]; continue
            if status.get("status") != "COMPLETED": continue
            result = call(q["response_url"], key); audio = result["audio"]; url = audio if isinstance(audio, str) else audio["url"]
            with urlopen(Request(url), timeout=120) as r: path.write_bytes(r.read())
            print("wrote", path); log_use(ROOT, "fal", f"text-to-audio ({MODEL}): {prompt}", str(path.relative_to(ROOT))); del pending[name]
        if pending: time.sleep(2)
if __name__ == "__main__": main()
