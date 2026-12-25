#!/bin/bash
# Every disc check in one go, three legs at a time: versus, practice, arcade stick, demo loop, composite/VGA, three full arcade runs.
# The disc must pass the pre-game menu by itself: make objclean && make loader CDI=1 MENU_SCRIPT=WS && make_cdi.py --out build/cdi-auto
# Usage: scripts/disc_regress.sh <leg prefix> [disc]      -> captures/<prefix>-*
set -uo pipefail
cd "$(dirname "$0")/.."
pre="$1"; disc="${2:-build/cdi-auto/disc.cdi}"; n=0; fail=0
plan(){ python3 scripts/press_plan.py "$@"; }
leg(){ # name, last frame, docker options..., --, flycast options...
  local name="$1" last="$2" opts=(); shift 2
  while [ "$1" != -- ]; do opts+=("$1"); shift; done; shift
  if [ "$n" -ge 3 ]; then wait -n || fail=1; n=$((n-1)); fi
  docker/run.sh --memory 900m --cpus 2.5 -e FLYCAST_BIN=/w/flycast4naomi2dreamcast/build-linux-p2/flycast -e FLYCAST_NO_SQWR=1 \
    -e FLYCAST_SHOT_EVERY=300 -e LEG_FRAMES="$last" "${opts[@]}" -- \
    scripts/linux_leg.sh "$pre-$name" $((last / 15 + 120)) "$disc" "$@" </dev/null &
  n=$((n+1))
}
low="config:rend.Resolution=240"
leg vs 5400 -e FLYCAST_START_AT="$(plan dc vs1)" -e FLYCAST_START_AT2="$(plan dc vs2)" -- -config $low -config input:device2=0
leg practice 5400 -e FLYCAST_START_AT="$(plan dc practice)" -- -config $low
leg stick 4200 -e FLYCAST_START_AT="$(plan play 0)" -- -config input:device1=4        # stick: A Weak, B Medium, C Strong
leg comp 900 -- -config config:Dreamcast.Cable=3
leg vga 900 -- -config config:Dreamcast.Cable=0
leg attract 9000 -- -config $low
cap=0c196e94:90:1,0c19630c:90:0                 # CPU at 1 health, P1 full: shows loading and flow, not balance
for s in 12 9 0; do leg full$s 33000 -e FLYCAST_CAP=$cap -e FLYCAST_START_AT="$(plan dc long $s 1 33000)" -- -config $low; done
while [ "$n" -gt 0 ]; do wait -n || fail=1; n=$((n-1)); done
exit $fail
