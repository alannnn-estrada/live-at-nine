"""Meshy text-to-3D with texture (preview then refine), many assets in parallel.
Usage: python Tools/gen3d_text.py name="prompt" name2="prompt2" [--poly 12000]
Writes RawAssets/meshy/city_<name>.glb and logs each use in docs/TOOLS.md."""
import argparse, json, os, time
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.error import HTTPError
from _log import log_use

API = "https://api.meshy.ai/openapi/v2/text-to-3d"


def call(url, key, payload=None):
    req = Request(url, data=None if payload is None else json.dumps(payload).encode(), method="GET" if payload is None else "POST",
                  headers={"Content-Type": "application/json", "Authorization": f"Bearer {key}"})
    with urlopen(req, timeout=60) as r:
        return json.loads(r.read().decode())


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("items", nargs="+", help='name="prompt"')
    ap.add_argument("--poly", type=int, default=12000)
    a = ap.parse_args()
    root = Path(__file__).resolve().parent.parent
    key = os.getenv("MESHY_API_KEY", "")
    if not key:
        raise SystemExit("MESHY_API_KEY is not set")
    prompts = dict(i.split("=", 1) for i in a.items)
    stage = {}  # name -> (phase, task id)
    for n, p in prompts.items():
        body = {"mode": "preview", "prompt": p, "ai_model": "latest", "topology": "triangle",
                "target_polycount": a.poly, "should_remesh": True}
        try:
            stage[n] = ("preview", call(API, key, body)["result"])
        except HTTPError as e:
            print(n, "submit failed", e.code, e.read().decode()[:300])
    while stage:
        time.sleep(8)
        for n, (ph, tid) in list(stage.items()):
            s = call(f"{API}/{tid}", key)
            if s["status"] == "SUCCEEDED":
                if ph == "preview":
                    stage[n] = ("refine", call(API, key, {"mode": "refine", "preview_task_id": tid, "enable_pbr": False})["result"])
                    print(n, "preview ok -> refine", flush=True)
                else:
                    out = root / "RawAssets" / "meshy" / f"city_{n}.glb"
                    with urlopen(Request(s["model_urls"]["glb"]), timeout=180) as r:
                        out.write_bytes(r.read())
                    log_use(root, "Meshy", f"text-to-3D (preview+refine, poly {a.poly}): {prompts[n]}", str(out.relative_to(root)))
                    print("OK", n, out.stat().st_size // 1024, "KB", flush=True)
                    del stage[n]
            elif s["status"] in ("FAILED", "CANCELED"):
                print("FAIL", n, s.get("task_error")); del stage[n]


if __name__ == "__main__":
    main()
