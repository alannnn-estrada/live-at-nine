"""Generate short SFX with fal (ElevenLabs sound-effects). Usage: python Tools/genaudio.py name="prompt"[|seconds] ...
Writes RawAssets/fal_audio/<name>.wav (pcm_44100) and logs each use in docs/TOOLS.md. Submits all, then polls (parallel)."""
import json, os, sys, time
from pathlib import Path
from urllib.request import Request, urlopen
sys.path.insert(0, os.path.dirname(__file__))
from _log import log_use

MODEL = "fal-ai/elevenlabs/sound-effects/v2"
root = Path(__file__).resolve().parent.parent
key = os.getenv("FAL_KEY", "")
if not key:
    raise SystemExit("FAL_KEY is not set")

def call(url, method="GET", payload=None):
    data = None if payload is None else json.dumps(payload).encode()
    req = Request(url, data=data, method=method, headers={"Authorization": f"Key {key}", "Content-Type": "application/json"})
    with urlopen(req, timeout=120) as r:
        return json.loads(r.read().decode())

jobs = {}
for arg in sys.argv[1:]:
    name, spec = arg.split("=", 1)
    prompt, _, secs = spec.partition("|")
    payload = {"text": prompt, "duration_seconds": max(0.5, float(secs or 2)), "output_format": "pcm_44100"}
    q = call(f"https://queue.fal.run/{MODEL}", "POST", payload)
    jobs[name] = (prompt, q)
    print("queued", name)
out_dir = root / "RawAssets" / "fal_audio"; out_dir.mkdir(parents=True, exist_ok=True)
pending = dict(jobs)
while pending:
    for name, (prompt, q) in list(pending.items()):
        st = call(q["status_url"])
        if st.get("status") == "COMPLETED":
            try:
                res = call(q["response_url"])
            except Exception as e:
                print("FAILED", name, e); del pending[name]; continue
            url = res["audio"]["url"]
            out = out_dir / f"{name}.wav"
            with urlopen(Request(url), timeout=120) as r:
                out.write_bytes(r.read())
            log_use(root, "fal", f"sound-effects ({MODEL}): {prompt}", str(out.relative_to(root)))
            print("wrote", out, out.stat().st_size)
            del pending[name]
        elif st.get("status") in ("FAILED", "CANCELED"):
            print("FAILED", name, st); del pending[name]
    time.sleep(2)
