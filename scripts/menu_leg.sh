#!/bin/bash
# A Dreamcast leg that also saves the framebuffer screens (loader, menu), which FLYCAST_SHOT never sees.
# Inside the container: scripts/menu_leg.sh <leg> <seconds> <disc> [flycast args]  -> captures/<leg>/fb-NNN.png, one per distinct screen
set -uo pipefail
cd "$(dirname "$0")/.."
leg="$1"; raw="/tmp/fb.png"; export FLYCAST_SHOT_RAWFB="$raw"
scripts/linux_leg.sh "$@" & run=$!
n=0; last=; pid=
while kill -0 $run 2>/dev/null; do
  sleep 0.12; [ -n "$pid" ] || pid="$(pgrep -x flycast | head -n 1)"; [ -n "$pid" ] || continue   # it renames itself later
  # signal only once Flycast handles SIGUSR2 (bit 11): before that it would kill it
  cgt="$(awk '/^SigCgt/{print $2}' "/proc/$pid/status" 2>/dev/null)"; [ -n "$cgt" ] && (( 0x$cgt & 0x800 )) || continue
  kill -USR2 "$pid"
  [ -s "$raw" ] || continue; h="$(md5sum < "$raw")"
  [ "$h" != "$last" ] && { last="$h"; cp "$raw" "captures/$leg/fb-$(printf %03d $n).png"; n=$((n+1)); }
  [ "$n" -gt 80 ] && break
done
wait $run
