#!/usr/bin/env bash
# CPU profile of one scenario: profile.sh NAME [frames]
here=$(cd "$(dirname "$0")" && pwd); cd "$here/run"
sudo perf record -q -e cpu-clock -F 999 -g -o "${PERF:-perf.data}" -- "$here/bench" --only "$1" --frames "${2:-500}"
sudo perf report -i "${PERF:-perf.data}" --no-children -g none --percent-limit 1 --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -30
