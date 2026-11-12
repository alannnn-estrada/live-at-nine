"""Generate images with fal's queue API."""
import argparse
import json
import os
import re
import time
from pathlib import Path
from urllib.request import Request, urlopen

from _log import log_use

DEFAULT_MODEL = "fal-ai/flux/schnell"
DEFAULT_PREFIX = "Toy-box city illustration, warm paper-toy colours, thick navy outlines, flat low-detail shapes, hot red-orange accent, no text. "


def call(url, method="GET", payload=None, key=""):
    data = None if payload is None else json.dumps(payload).encode()
    req = Request(url, data=data, method=method, headers={"Authorization": f"Key {key}", "Content-Type": "application/json"})
    with urlopen(req, timeout=120) as response:
        return json.loads(response.read().decode())


def prefix_from_art(path):
    text = path.read_text(encoding="utf-8")
    match = re.search(r"```style-prefix\s*\n(.*?)\n```", text, re.DOTALL)
    return match.group(1).strip() + " " if match else DEFAULT_PREFIX


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--prompt", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--count", type=int, default=1)
    ap.add_argument("--model", default=DEFAULT_MODEL)
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()
    if args.count < 1:
        ap.error("--count must be positive")
    root = Path(__file__).resolve().parent.parent
    key = os.getenv("FAL_KEY", "")
    payload = {"prompt": prefix_from_art(root / "docs" / "ART.md") + args.prompt, "num_images": args.count}
    endpoint = f"https://queue.fal.run/{args.model}"
    if args.dry_run:
        print(json.dumps({"POST": endpoint, "headers": {"Authorization": "Key <redacted>"}, "json": payload}, indent=2))
        return 0
    if not key:
        raise SystemExit("FAL_KEY is not set")
    queued = call(endpoint, "POST", payload, key)
    request_id = queued["request_id"]
    status_url = queued.get("status_url", f"https://queue.fal.run/{args.model}/requests/{request_id}/status")
    result_url = queued.get("response_url", f"https://queue.fal.run/{args.model}/requests/{request_id}")
    while True:
        status = call(status_url, key=key)
        if status.get("status") == "COMPLETED":
            break
        if status.get("status") in ("FAILED", "CANCELED"):
            raise RuntimeError(f"fal task failed: {status}")
        time.sleep(3)
    result = call(result_url, key=key)
    images = result.get("images", [])
    out_dir = root / "RawAssets" / "fal"
    out_dir.mkdir(parents=True, exist_ok=True)
    safe = re.sub(r"[^A-Za-z0-9_.-]+", "_", args.name).strip("._")
    for index, image in enumerate(images, 1):
        url = image["url"]
        ext = Path(url.split("?")[0]).suffix or ".png"
        out = out_dir / f"{safe}_{index}{ext}"
        with urlopen(Request(url), timeout=120) as response:
            out.write_bytes(response.read())
        log_use(root, "fal", f"text-to-image: {args.prompt}", str(out.relative_to(root)))
        print(f"Wrote {out}")


if __name__ == "__main__":
    main()
