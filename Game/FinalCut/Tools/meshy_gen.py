"""Meshy text-to-3D preview generator. Key read from repo-root .env at runtime (never printed).
Usage: python meshy_gen.py [name ...]   (default: all props)"""
import json, os, sys, time, urllib.request, urllib.error
ROOT = r"C:\Dev\UnrealItchJam"
HOST = "https://api.meshy.ai"
STYLE = "low poly, stylized, simple, single object, no base, no ground plane, "
PROPS = {
 "tophat": STYLE + "a magician's black top hat with a single playing card tucked into the hat band",
 "trunk": STYLE + "an old steamer trunk magician's prop trunk with leather straps and metal corners, lid slightly open",
 "lantern": STYLE + "a Korean traditional paper lantern (cheongsachorong) hanging from a short wooden pole",
}
def key():
    for l in open(os.path.join(ROOT, ".env"), encoding="utf-8"):
        if l.startswith("MESHY_API_KEY="): return l.split("=", 1)[1].strip().strip('"\'')
    raise SystemExit("no key")
H = {"Authorization": "Bearer " + key(), "Content-Type": "application/json", "User-Agent": "jam-tool"}
def call(method, path, body=None):
    r = urllib.request.Request(HOST + path, method=method, headers=H,
        data=json.dumps(body).encode() if body else None)
    try:
        with urllib.request.urlopen(r, timeout=60) as f: return json.load(f)
    except urllib.error.HTTPError as e:
        raise SystemExit(f"HTTP {e.code}: {e.read()[:300]!r}")
def main():
    names = sys.argv[1:] or list(PROPS)
    bal = call("GET", "/openapi/v1/balance")["balance"]
    print("balance", bal)
    if bal < 20 * len(names): raise SystemExit("insufficient credits")
    tasks = {}
    for n in names:
        tid = call("POST", "/openapi/v2/text-to-3d", {"mode": "preview", "prompt": PROPS[n],
            "ai_model": "latest", "should_remesh": True, "target_polycount": 4000,
            "target_formats": ["glb", "fbx"]})["result"]
        tasks[n] = tid; print(n, "task submitted")
    t0 = time.time(); pending = dict(tasks)
    while pending and time.time() - t0 < 600:
        time.sleep(10)
        for n, tid in list(pending.items()):
            t = call("GET", "/openapi/v2/text-to-3d/" + tid)
            print(n, t["status"], t.get("progress"))
            if t["status"] in ("FAILED", "CANCELED"): print(n, "failed", t.get("task_error")); del pending[n]
            elif t["status"] == "SUCCEEDED":
                d = os.path.join(ROOT, "RawAssets", "Meshy", n); os.makedirs(d, exist_ok=True)
                for fmt, url in t["model_urls"].items():
                    if fmt in ("glb", "fbx"):
                        urllib.request.urlretrieve(url, os.path.join(d, f"{n}.{fmt}"))
                print(n, "downloaded, credits", t.get("consumed_credits"), "secs", int(time.time() - t0)); del pending[n]
    print("balance after", call("GET", "/openapi/v1/balance")["balance"])
main()
