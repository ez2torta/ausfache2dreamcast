#!/bin/bash
# Regenerate docs/kb/cart-streaming-map.csv with the kit's parser. Usage: scripts/streaming_csv.sh <leg>...
# 0x4bb4a0 is our own attract high-water, not the assessment's: see docs/kb/cart-streaming-map.md.
set -euo pipefail
cd "$(dirname "$0")/.."; port="$PWD"; mkdir -p captures/filtered
for l in "$@"; do
  f="captures/filtered/$l.log"
  [ -s "$f" ] && [ "$f" -nt "captures/$l.log" ] || grep -avE '^(SQWR|MDODMA|PVRW|C2D|TAREG|TAEND|SOFWR)' "captures/$l.log" > "$f"
done
cd captures/filtered
python3 -B "$port/../naomi-dc-port-kit/scripts/parse_cartlog.py" "${@/%/.log}" --attract-hw 0x4bb4a0 --boot-end 0x100000 \
  --carve-end 0x120000 --attract-leg p2-attract --csv "$port/docs/kb/cart-streaming-map.csv" | grep -E 'CHECK|unique|high-water'
