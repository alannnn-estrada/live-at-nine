"""Tripo text-to-3D (textured), several assets in parallel.
Usage: python Tools/gen3d_tripo.py name="prompt" name2="prompt2" [--faces 12000]
Writes RawAssets/tripo/<name>.glb and logs each use in docs/TOOLS.md. Key: TRIPO_API_KEY (env)."""
import argparse, json, os, time
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.error import HTTPError
from _log import log_use

API = "https://api.tripo3d.ai/v2/openapi"


def call(path, key, payload=None):
    req = Request(f"{API}/{path}", data=None if payload is None else json.dumps(payload).encode(),
                  method="GET" if payload is None else "POST",
                  headers={"Content-Type": "application/json", "Authorization": f"Bearer {key}",
                           "User-Agent": "Mozilla/5.0", "Accept": "application/json"})
    with urlopen(req, timeout=60) as r:
        return json.loads(r.read().decode())


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("items", nargs="+", help='name="prompt"')
    ap.add_argument("--faces", type=int, default=12000)
    a = ap.parse_args()
    root = Path(__file__).resolve().parent.parent
    key = os.getenv("TRIPO_API_KEY", "")
    if not key:
        raise SystemExit("TRIPO_API_KEY is not set")
    prompts = dict(i.split("=", 1) for i in a.items)
    tasks = {}
    for n, p in prompts.items():
        try:
            tasks[n] = call("task", key, {"type": "text_to_model", "prompt": p, "face_limit": a.faces, "texture": True, "pbr": False})["data"]["task_id"]
            print(n, "submitted", flush=True)
        except HTTPError as e:
            print(n, "submit failed", e.code, e.read().decode()[:300])
    while tasks:
        time.sleep(8)
        for n, tid in list(tasks.items()):
            d = call(f"task/{tid}", key)["data"]
            if d["status"] == "success":
                out_dir = root / "RawAssets" / "tripo"
                out_dir.mkdir(parents=True, exist_ok=True)
                out = out_dir / f"{n}.glb"
                url = d["output"].get("model") or d["output"].get("pbr_model") or d["output"].get("base_model")
                with urlopen(Request(url, headers={"User-Agent": "Mozilla/5.0"}), timeout=180) as r:
                    out.write_bytes(r.read())
                log_use(root, "Tripo", f"text-to-3D (face_limit {a.faces}): {prompts[n]}", str(out.relative_to(root)))
                print("OK", n, out.stat().st_size // 1024, "KB", flush=True)
                del tasks[n]
            elif d["status"] in ("failed", "cancelled", "unknown"):
                print("FAIL", n, d.get("status")); del tasks[n]


if __name__ == "__main__":
    main()
