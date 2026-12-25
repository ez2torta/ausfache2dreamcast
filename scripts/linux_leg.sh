#!/bin/bash
# One headless Naomi-profile Flycast leg on Linux (runs INSIDE the ausfache-dev container).
# Usage: docker/run.sh [-e FLYCAST_...=... --] scripts/linux_leg.sh <leg> <seconds> [rom] [extra flycast args...]
# Writes captures/<leg>.{log,out} and captures/<leg>/shot-<frame>.png. Each leg has a private
# Flycast data dir (fresh EEPROM), so legs can run concurrently.
set -euo pipefail
leg="${1:?leg}"; secs="${2:?seconds}"; rom="${3:-roms/ausfache.zip}"; shift $(( $# < 3 ? $# : 3 ))
port="$(cd "$(dirname "$0")/.." && pwd)"
case "$rom" in /*) ;; *) rom="$port/$rom";; esac
bin="${FLYCAST_BIN:-$port/../flycast4naomi2dreamcast/build-linux/flycast}"
log="$port/captures/$leg.log"
[ -e "$log" ] && { echo "refusing to overwrite $log" >&2; exit 1; }
mkdir -p "$port/captures/$leg"
home="$(mktemp -d)"; export HOME="$home" XDG_DATA_HOME="$home/data" XDG_CONFIG_HOME="$home/config"
mkdir -p "$XDG_DATA_HOME/flycast" "$XDG_CONFIG_HOME/flycast"
cp "$port/bios/naomi.zip" "$XDG_DATA_HOME/flycast/"
export FLYCAST_HEADLESS=1 FLYCAST_CARTLOG="$log" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS="${LP_NUM_THREADS:-2}"
export FLYCAST_SHOT="$port/captures/$leg/shot-%06u.png" FLYCAST_SHOT_EVERY="${FLYCAST_SHOT_EVERY:-600}"
rc=0
timeout --signal=TERM --kill-after=10 "$secs" xvfb-run -a -s "-screen 0 640x480x24" \
  "$bin" -config config:rend.vsync=no -config config:pvr.rend=0 "$@" "$rom" >"$port/captures/$leg.out" 2>&1 || rc=$?
find "$home" -name '*.eeprom' -exec cp {} "$port/captures/$leg/" \;
[ "$rc" = 124 ] && echo "$leg: ran the full ${secs}s window" || echo "$leg: flycast exited early rc=$rc (see captures/$leg.out)"
wc -l "$log"
