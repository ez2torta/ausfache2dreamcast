#!/bin/bash
# Up to three long scripted 1P arcade legs at once, rendered at 240 lines to go easy on the CPU. Usage: scripts/long_legs.sh <last frame> <slot>:<seed>...
# A leg still short of the last frame when its time cap hits is reported as STOPPED BEFORE.
# LONG_CAP=0c196e94:90:1,0c19630c:90:0 keeps the CPU at 1 health and P1 full (FLYCAST_CAP, changes the game): reaches the last stages.
# LONG_DC=1 plays build/cdi/disc.cdi instead (factory settings, legs named dc-*).
# Needs captures/easy.eeprom (scripts/make_eeprom.py) and the build-linux-p2 fork build.
set -uo pipefail
cd "$(dirname "$0")/.."
rom=roms/ausfache.zip; pre=p2; [ -n "${LONG_DC:-}" ] && { rom=build/cdi/disc.cdi; pre=dc; }
last="$1"; shift; fail=0; n=0
for x in "$@"; do
  if [ "$n" -ge 3 ]; then wait -n || fail=1; n=$((n-1)); fi
  slot="${x%:*}"; seed="${x#*:}"
  docker/run.sh --memory 900m --cpus 2.5 -e FLYCAST_BIN=/w/flycast4naomi2dreamcast/build-linux-p2/flycast \
    -e FLYCAST_NO_SQWR=1 $([ -z "${LONG_DC:-}" ] && echo "-e LEG_EEPROM=captures/easy.eeprom") -e LEG_FRAMES="$last" ${LONG_CAP:+-e FLYCAST_CAP="$LONG_CAP"} -e FLYCAST_SHOT_EVERY="${LONG_SHOT:-300}" \
    -e FLYCAST_START_AT="$(python3 scripts/press_plan.py ${LONG_DC:+dc} long "$slot" "$seed" "$last" ${LONG_EASY:-})" -- \
    scripts/linux_leg.sh "$pre-${LONG_NAME:-long}$slot-$seed" $((last / 15 + 120)) "$rom" -config config:rend.Resolution=240 </dev/null &
  n=$((n+1))
done
while [ "$n" -gt 0 ]; do wait -n || fail=1; n=$((n-1)); done
exit $fail
