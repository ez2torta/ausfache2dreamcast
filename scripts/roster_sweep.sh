#!/bin/bash
# Roster sweep: one scripted 1P leg per character slot, 3 at a time. Usage: scripts/roster_sweep.sh <slot>...
# Writes captures/p2-roster<slot>.log etc. Run from the host (starts containers).
set -uo pipefail
cd "$(dirname "$0")/.."
fail=0; n=0
for s in "$@"; do
  if [ "$n" -ge 3 ]; then wait -n || fail=1; n=$((n-1)); fi
  docker/run.sh --memory 900m --cpus 2 -e FLYCAST_START_AT="$(python3 scripts/press_plan.py play "$s")" \
    -e FLYCAST_SHOT_EVERY=120 -e LEG_FRAMES=3720 -- scripts/linux_leg.sh "p2-roster$s" 300 </dev/null &
  n=$((n+1))
done
while [ "$n" -gt 0 ]; do wait -n || fail=1; n=$((n-1)); done
exit $fail
