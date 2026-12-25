#!/usr/bin/env python3
"""No register literal of the boot program is left unpatched, except the listed ones."""
import struct, sys
sys.dont_write_bytecode = True
from build_patch_table import BASE, build
g = build()
img = bytearray(g.dat[:0x100000])
for off, _, old, new, _ in g.patches:
    assert img[off:off + len(old)] == old; img[off:off + len(new)] = new
KEEP = {0x8C0C1318, 0x8C0C131C, 0x8C0C1320, 0x8C0C1324, 0x8C0C1328,     # crash-dump register list, read only
        0x8C06E5EC}                                                     # code, not a literal
left = set()
for i in range(0, len(img), 4):
    v = struct.unpack_from("<I", img, i)[0]
    p = v & 0x1FFFFFFF
    if v >> 29 in (4, 5) and (0x5F7000 <= p < 0x5F7800 or 0x5F6C00 <= p < 0x5F6D00): left.add(BASE + i)
assert left == KEEP, f"unexpected: {[hex(a) for a in left ^ KEEP]}"
print(f"patch table OK: {len(g.patches)} entries")
