"""Generate a GLB with Meshy text-to-3D."""
import argparse
import json
import os
import re
import sys
import time
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

from _log import log_use

API = "https://api.meshy.ai/openapi/v2/text-to-3d"


def request(url, method="GET", payload=None, headers=None):
    body = None if payload is None else json.dumps(payload).encode()
    req = Request(url, data=body, method=method, headers={"Content-Type": "application/json", **(headers or {})})
    with urlopen(req, timeout=60) as response:
        return json.loads(response.read().decode())


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--prompt", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--poly", choices=("low", "mid"), default="low")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()
    root = Path(__file__).resolve().parent.parent
    key = os.getenv("MESHY_API_KEY", "")
    preview = {"mode": "preview", "prompt": args.prompt, "topology": "triangle", "target_polycount": 3000 if args.poly == "low" else 7000}
    headers = {"Authorization": f"Bearer {key or '<MESHY_API_KEY>'}"}
    if args.dry_run:
        print(json.dumps({"POST": API, "headers": {"Authorization": "Bearer <redacted>"}, "json": preview}, indent=2))
        return 0
    if not key:
        raise SystemExit("MESHY_API_KEY is not set")
    task = request(API, "POST", preview, headers)
    preview_id = task.get("result") or task.get("id")
    if not preview_id:
        raise RuntimeError(f"Meshy response has no task id: {task}")
    while True:
        status = request(f"{API}/{preview_id}", headers=headers)
        if status.get("status") == "SUCCEEDED":
            break
        if status.get("status") in ("FAILED", "CANCELED"):
            raise RuntimeError(f"Meshy task failed: {status}")
        time.sleep(5)
    refined = request(API, "POST", {"mode": "refine", "preview_task_id": preview_id}, headers)
    refine_id = refined.get("result") or refined.get("id")
    while True:
        status = request(f"{API}/{refine_id}", headers=headers)
        if status.get("status") == "SUCCEEDED":
            break
        if status.get("status") in ("FAILED", "CANCELED"):
            raise RuntimeError(f"Meshy task failed: {status}")
        time.sleep(5)
    url = (status.get("model_urls") or {}).get("glb")
    if not url:
        raise RuntimeError("Meshy task did not return a GLB URL")
    out = root / "RawAssets" / "meshy" / (re.sub(r"[^A-Za-z0-9_.-]+", "_", args.name).strip("._") + ".glb")
    out.parent.mkdir(parents=True, exist_ok=True)
    with urlopen(Request(url), timeout=120) as response:
        out.write_bytes(response.read())
    log_use(root, "Meshy", f"text-to-3D: {args.prompt}", str(out.relative_to(root)))
    print(f"Wrote {out}")


if __name__ == "__main__":
    try:
        main()
    except (HTTPError, URLError) as exc:
        raise SystemExit(f"Network request failed: {exc}")
