#!/bin/bash
# Discs for a console session, from the host: scripts/build_hw.sh [make variables] -> build/hw/{debug-cdi,debug-gdi}/
# Same game as the normal disc, built with BOOT_DEBUG=1 (loader/bootdebug.h). They contain the game: never upload them.
set -euo pipefail; cd "$(dirname "$0")/.."; mkdir -p captures
AUSF_IMAGE=ausfache-kos docker/run.sh --memory 1500m --cpus 4 -- bash -c 'set -e
make objclean; make loader CDI=1 BOOT_DEBUG=1 "$@"; python3 scripts/test_patch_table.py
python3 kit/scripts/make_cdi.py --out build/hw/debug-cdi
make objclean; make loader BOOT_DEBUG=1 "$@"
P="$(PORT_ROOT=$PWD python3 kit/scripts/kitpath.py port_def DAT)"; T="$(PORT_ROOT=$PWD python3 kit/scripts/kitpath.py port_def IP_TITLE)"
python3 scripts/make_plain_gdi.py build/hw/debug-gdi build/1ST_READ.BIN "$T DEBUG GDI" "$P"' _ "$@" > captures/build-hw.log 2>&1 ||
  { grep -iE 'error|assert|mismatch|missing' captures/build-hw.log | tail -n 8; exit 1; }
ls -la build/hw/*
