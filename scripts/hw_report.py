#!/usr/bin/env python3
"""Hardware registers the GAME touches (PC in 0x8c/0xac..; the BIOS runs at 0x0c..), by device.
Usage: hw_report.py <leg>...    legs captured with FLYCAST_HWLOG=uniq on the interpreter
"""
import collections, re, sys
DEV = [("cart/G1 (Naomi)", 0x005F7000, 0x005F70FF), ("G1 bus/GD", 0x005F7400, 0x005F74FF), ("G2 DMA", 0x005F7800, 0x005F78FF),
       ("Maple", 0x005F6C00, 0x005F6CFF), ("Holly system", 0x005F6800, 0x005F6BFF), ("PVR DMA", 0x005F7C00, 0x005F7CFF),
       ("PVR", 0x005F8000, 0x005F9FFF), ("AICA RTC", 0x00710000, 0x0071FFFF), ("AICA regs", 0x00700000, 0x0070FFFF),
       ("modem/serial board", 0x00600000, 0x006FFFFF), ("CCN/cache", 0x1F000000, 0x1F0000FF), ("UBC", 0x1F200000, 0x1F2000FF),
       ("BSC", 0x1F800000, 0x1F9FFFFF), ("DMAC", 0x1FA00000, 0x1FA000FF), ("CPG/WDT", 0x1FC00000, 0x1FC000FF),
       ("SH4 RTC", 0x1FC80000, 0x1FC800FF), ("INTC", 0x1FD00000, 0x1FD000FF), ("TMU", 0x1FD80000, 0x1FD800FF),
       ("SCI", 0x1FE00000, 0x1FE000FF), ("SCIF", 0x1FE80000, 0x1FE800FF), ("cache arrays", 0x10000000, 0x17FFFFFF)]
def dev(a):
    if a >> 24 in (0xF0, 0xF1, 0xF4, 0xF5): return "cache arrays"
    return next((n for n, lo, hi in DEV if lo <= a & 0x1FFFFFFF <= hi), f"other {a >> 16:04x}xxxx")
if len(sys.argv) < 2: sys.exit(__doc__)
for leg in sys.argv[1:]:
    t = collections.defaultdict(lambda: collections.defaultdict(set))
    for m in re.finditer(r"^HW(.) pc=(\w+) addr=(\w+)", open(f"captures/{leg}.log", errors="replace").read(), re.M):
        if m[2][0] in "8a": t[dev(int(m[3], 16))][(m[1], m[3])].add(m[2])
    print(f"== {leg}")
    for d in sorted(t):
        if d == "cache arrays" or len(t[d]) > 40: print(f"{d}: {len(t[d])} registers"); continue
        print(f"{d}: " + "; ".join(f"{rw} {a} @{','.join(sorted(p)[:3])}{'+' if len(p) > 3 else ''}" for (rw, a), p in sorted(t[d].items(), key=lambda x: x[0][1])))
