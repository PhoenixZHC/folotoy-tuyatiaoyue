#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
pids=()
for start in 1 5 9; do
  CAMPAIGN=1 DUELS=$start RESULT=".work/duels$start" node tests/sim.mjs >".work/duels$start.log" 2>&1 &
  pids+=($!)
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
exit "$failed"
