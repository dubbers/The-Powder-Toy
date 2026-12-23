#!/usr/bin/env bash
# Builds the game's simulation code (optimised + debug symbols) and the benchmark.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); src=$(cd "${SRC:-$here/..}" && pwd); b=$here/${BUILD:-build}; out=$here/${OUT:-bench}
[ -f "$b/build.ninja" ] || CXX="${CXX:-$(command -v ccache >/dev/null && echo "ccache c++" || echo c++)}" meson setup "$b" "$src" --buildtype=release -Ddebug=true -Dbuild_powder=false -Dbuild_render=true
rm -f "$out" # never leave a stale binary behind if the build fails
ninja -C "$b" render
cd "$b"
# Reuse the exact compile and link commands of the headless renderer, swapping in bench.cpp
python3 - "$here" "$src" "$out" <<'PY'
import json, shlex, subprocess, sys
here = sys.argv[1]
c = next(e for e in json.load(open("compile_commands.json")) if e["file"].endswith("PowderToyRenderer.cpp"))
a = shlex.split(c["command"]); obj = c["output"]
srcroot = sys.argv[2] + "/src/"
extra = {"bench.o": here + "/bench.cpp", "bench_fft.o": srcroot + "simulation/gravity/Fft.cpp"}
have = [e["file"] for e in json.load(open("compile_commands.json"))]
if not any(f.endswith("prefs/Prefs.cpp") for f in have):
    extra["bench_prefs.o"] = srcroot + "prefs/Prefs.cpp"
extra["bench_x0.o"] = srcroot + "client/User.cpp"
extra["bench_x1.o"] = srcroot + "simulation/Editing.cpp"
extra["bench_x2.o"] = srcroot + "simulation/Snapshot.cpp"
ps = [subprocess.Popen([s if x == c["file"] else x.replace(obj, o) for x in a]) for o, s in extra.items()]
if any([p.wait() for p in ps]): sys.exit("compile failed")
l = subprocess.check_output(["ninja", "-t", "commands", "-s", "render"], text=True).strip()
l = [x for x in shlex.split(l)]
i = l.index("-o"); l[i + 1] = sys.argv[3]
# real FFT gravity instead of the stub the renderer uses
l = [x for x in l if "gravity_Null" not in x]
k = l.index(obj); l[k:k + 1] = list(extra)
subprocess.check_call(l + ["-lfftw3f"])
PY
echo "built $out"
