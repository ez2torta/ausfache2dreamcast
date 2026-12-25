#!/bin/bash
# Console check discs from the host: scripts/build_diag.sh -> build/diag/{check-cdi,check-cdi-chain,check-gdi}/   (no game data inside)
set -euo pipefail; cd "$(dirname "$0")/.."
AUSF_IMAGE=ausfache-kos docker/run.sh --memory 1200m --cpus 4 -- bash -ec '
. tools/kos/environ.sh; O=build/diag; mkdir -p $O/{check-cdi,check-cdi-chain/fs,check-gdi}
mk() { kos-cc $KOS_CFLAGS -DDISC_NAME="\"$1\"" -DDATA_FAD=$2 -o $O/hello.elf diag/hello.c; sh-elf-objcopy -R .stack -O binary $O/hello.elf $O/hello.bin; }
mk "1: CDI" 11852
tools/mkdcdisc/build/mkdcdisc -q -b $O/hello.bin -o $O/check-cdi/disc.cdi -N --allow-overwrite -n "CONSOLE CHECK 1 CDI" -H 0619810
mk "2: CDI, GAME LAYOUT" 11852
tools/mkdcdisc/build/mkdcdisc -q -b $O/hello.bin -o $O/ip.cdi -I -N --allow-overwrite -n "CONSOLE CHECK 2 CDI" -H 0619810
head -c 32768 $O/ip.iso > $O/ip.bin; rm $O/ip.iso $O/ip.cdi
tools/kos/utils/scramble/scramble $O/hello.bin $O/check-cdi-chain/fs/1ST_READ.BIN
mkisofs -quiet -no-pad -iso-level 1 -V CHECK -C 0,11702 -G $O/ip.bin -o $O/c.iso $O/check-cdi-chain/fs
truncate -s 4M $O/c.iso; tools/img4dc/build/cdi4dc/cdi4dc $O/c.iso $O/check-cdi-chain/disc.cdi; rm -r $O/c.iso $O/check-cdi-chain/fs
mk "3: GDI" 45150
python3 scripts/make_plain_gdi.py $O/check-gdi $O/hello.bin "CONSOLE CHECK 3 GDI"
rm $O/hello.* $O/ip.bin; ls -la $O/*'
