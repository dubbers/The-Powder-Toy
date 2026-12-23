#!/usr/bin/env python3
"""Compare bench.baseline with bench. Usage: compare.py [--rounds N] [--frames N] [--only NAME] [--save /abs/FILE.cps]
Frames are deterministic, so each frame's cost is its fastest time over all rounds; that filters out interference.
Exits 1 if the simulation result differs."""
import argparse, os, subprocess, sys
ap = argparse.ArgumentParser(); ap.add_argument("--rounds", type=int, default=5); ap.add_argument("--frames", type=int, default=22)
ap.add_argument("--only"); ap.add_argument("--save"); o = ap.parse_args()
BASE = os.environ.get("BASE", "bench.baseline"); NEW = os.environ.get("NEW", "bench"); here = os.path.dirname(os.path.abspath(__file__)); env = dict(os.environ, BENCH_RAW="1")
names = ["save", "save_render"] if o.save else "empty powder water gas solid_heat fire photons newtonian ambient_heat all_elements reactions legacy newton_aheat mixed mixed_render".split()
if o.only: names = [o.only]
def run(exe, n):
    cmd = [f"{here}/{exe}", "--only", n, "--frames", str(o.frames), "--warmup", "10"] + (["--save", o.save] if o.save else [])
    out = subprocess.run(cmd, cwd=here + "/run", env=env, check=True, capture_output=True, text=True).stdout.splitlines()
    raw = next(l for l in out if l.startswith("raw ")); return [float(x) for x in raw.split()[1:]], out[-1].split()[-1]
print(f"{'scenario':14} {'base_ms':>8} {'new_ms':>8} {'change':>8}  result"); bad = False
for n in names:
    t = {BASE: [], NEW: []}; hashes = set()
    for r in range(o.rounds):
        for exe in (list(t) if r % 2 == 0 else list(t)[::-1]):
            ms, h = run(exe, n); t[exe].append(ms); hashes.add(h)
    b, c = (sum(map(min, zip(*t[e]))) / o.frames for e in t)
    bad |= len(hashes) != 1
    print(f"{n:14} {b:8.3f} {c:8.3f} {(c / b - 1) * 100:+7.1f}%  {'identical' if len(hashes) == 1 else 'STATE DIFFERS'}", flush=True)
sys.exit(bad)
