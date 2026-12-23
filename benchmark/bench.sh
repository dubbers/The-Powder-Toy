#!/usr/bin/env bash
# Run the benchmark on one build. Extra args go to bench (--only NAME, --frames N, --save FILE.cps with absolute path).
here=$(cd "$(dirname "$0")" && pwd); cd "$here/run" && exec "${BENCH:-$here/bench}" "$@"
