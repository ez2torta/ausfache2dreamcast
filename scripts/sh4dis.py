#!/usr/bin/env python3
"""SH-4 disassembly of the boot program (capstone, no Ghidra start-up). Usage: sh4dis.py <lo>-<hi>...   (hex RAM addresses)"""
import sys
from capstone import CS_ARCH_SH, CS_MODE_LITTLE_ENDIAN, CS_MODE_SH4, Cs
BASE = 0x8C020000
if len(sys.argv) < 2: sys.exit(__doc__)
img = open("tools/boot.bin", "rb").read()
md = Cs(CS_ARCH_SH, CS_MODE_SH4 | CS_MODE_LITTLE_ENDIAN); md.skipdata = True
for r in sys.argv[1:]:
    lo, hi = (int(x, 16) for x in r.split("-")); print("----", r)
    for i in md.disasm(img[lo - BASE:hi - BASE], lo): print(f"{i.address:x} {i.bytes[::-1].hex()} {i.mnemonic} {i.op_str}")
