"""Generate GLBs with Meshy image-to-3D from reference crops (RawAssets/meshy/ref/<name>.png).
Usage: python Tools/gen3d_img.py hq cafe van   [--poly 12000] [--dry-run]
Submits all tasks first, then polls, so N assets take about as long as one."""
import argparse, base64, json, os, sys, time
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.error import HTTPError

from _log import log_use

API = "https://api.meshy.ai/openapi/v1/image-to-3d"


def call(url, key, payload=None):
    req = Request(url, data=None if payload is None else json.dumps(payload).encode(), method="GET" if payload is None else "POST",
                  headers={"Content-Type": "application/json", "Authorization": f"Bearer {key}"})
    with urlopen(req, timeout=60) as r:
        return json.loads(r.read().decode())


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("names", nargs="+")
    ap.add_argument("--poly", type=int, default=12000)
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    root = Path(__file__).resolve().parent.parent
    key = os.getenv("MESHY_API_KEY", "")
    if not key and not a.dry_run:
        raise SystemExit("MESHY_API_KEY is not set")
    tasks = {}
    for n in a.names:
        ref = root / "RawAssets" / "meshy" / "ref" / f"{n}.png"
        uri = "data:image/png;base64," + base64.b64encode(ref.read_bytes()).decode()
        body = {"image_url": uri, "ai_model": "latest", "topology": "triangle", "target_polycount": a.poly,
                "should_remesh": True, "should_texture": True, "enable_pbr": False, "image_enhancement": False, "remove_lighting": True}
        if a.dry_run:
            print(n, {k: v for k, v in body.items() if k != "image_url"}, len(uri))
            continue
        try:
            tasks[n] = call(API, key, body)["result"]
        except HTTPError as e:
            print(n, "submit failed", e.code, e.read().decode()[:300])
    pending = dict(tasks)
    while pending:
        time.sleep(8)
        for n, tid in list(pending.items()):
            s = call(f"{API}/{tid}", key)
            if s["status"] == "SUCCEEDED":
                out = root / "RawAssets" / "meshy" / f"city_{n}.glb"
                with urlopen(Request(s["model_urls"]["glb"]), timeout=180) as r:
                    out.write_bytes(r.read())
                log_use(root, "Meshy", f"image-to-3D from concept crop ref/{n}.png (poly {a.poly})", str(out.relative_to(root)))
                print("OK", n, out.stat().st_size // 1024, "KB")
                del pending[n]
            elif s["status"] in ("FAILED", "CANCELED"):
                print("FAIL", n, s.get("task_error"))
                del pending[n]
            else:
                print(n, s["status"], s.get("progress"), flush=True)


if __name__ == "__main__":
    main()
