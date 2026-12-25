#!/usr/bin/env python3
"""build/bios_data.bin: the Naomi BIOS bytes the loader places (shims/include/shim_iface.h).
Usage: make_bios_data.py <naomi.zip> <hand-off RAM dump> <out>      Never commit the output.
"""
import hashlib, sys, zipfile
if len(sys.argv) != 4: sys.exit(__doc__)
bios = zipfile.ZipFile(sys.argv[1]).read("epr-21576h.ic27")
assert hashlib.md5(bios).hexdigest() == "d1e4be4862f1f9592b17a042abc5831e", "not the expected epr-21576h"
ram = open(sys.argv[2], "rb").read(0x3800)
assert ram[0x1000:0x3800] == bios[0x800:0x3000], "RAM dump does not carry the BIOS kernel at 0x1000"
assert not any(ram[0x800:0x1000]) and any(ram[0x600:0x800]), "RAM dump: unexpected 0x600-0x1000"
out = bios[0x60000:0x67000] + ram[0x600:0x3800]
assert len(out) == 0xA200
open(sys.argv[3], "wb").write(out)
