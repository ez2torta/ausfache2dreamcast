#!/usr/bin/env python3
"""One line per leg: cart DMAs, destinations and per-region peaks. Usage: leg_summary.py <leg>..."""
import re, sys
from concurrent.futures import ThreadPoolExecutor
from subprocess import run

CAP = {"MAIN": 16 << 20, "VRAM": 8 << 20, "ARAM": 2 << 20}
PAT = r"^(CARTDMA src|CARTDMAPC|SERIALPOKE|(MAIN|VRAM|ARAM)PROFILE)"

def summary(leg):
    out = run(["grep", "-aE", PAT, f"captures/{leg}.log"], capture_output=True, text=True).stdout
    dma, pcs, ser, mx = [], set(), 0, {}
    for l in out.splitlines():
        kv = dict(re.findall(r"(\w+)=([0-9a-f]+)", l))
        if l.startswith("CARTDMA src"): dma.append(tuple(int(kv[k], 16) for k in ("src", "dest", "len")))
        elif l.startswith("CARTDMAPC"): pcs.add(kv["pc"])
        elif l.startswith("SERIALPOKE"): ser += 1
        else:
            r = l[:4]; v = int(kv["high" if r == "MAIN" else "content_high"], 16); mx[r] = max(mx.get(r, 0), v)
    al = all(s % 2048 == 0 == n % 2048 for s, _, n in dma)
    hi = max((d & 0x1ffffff) + n for _, d, n in dma) if dma else 0
    fit = " ".join(f"{r}={mx.get(r, 0):x}{'' if mx.get(r, 0) <= CAP[r] else ' OVER'}" for r in CAP)
    return f"{leg}: dma={len(dma)} aligned={al} dest_end={hi:x} pcs={sorted(pcs)} serial={ser} {fit}"

if __name__ == "__main__":
    if len(sys.argv) < 2: sys.exit(__doc__)
    with ThreadPoolExecutor(3) as ex:
        for s in ex.map(summary, sys.argv[1:]): print(s)
