#!/usr/bin/env python3
"""Map cart DMAs of the given legs onto the cart's files (AFS entries).
Usage: cart_map.py [--csv out.csv] <leg>...     prints entries nobody has read
Needs captures/flat/ausfache.dat (scripts/build_flat.py).
"""
import csv, re, struct, subprocess, sys
IMAGE = "captures/flat/ausfache.dat"
AFS = {"BGM": 0x80A800, "DATA": 0x307B800}

def entries():
    with open(IMAGE, "rb") as f:
        for name, base in AFS.items():
            f.seek(base); magic, n = struct.unpack("<4sI", f.read(8)); assert magic == b"AFS\0"
            for i, (off, size) in enumerate(struct.iter_unpack("<II", f.read(8 * n))):
                if size: yield name, i, base + off, size

def reads(leg):
    out = subprocess.run(["grep", "-aE", "^CARTDMA src", f"captures/{leg}.log"], capture_output=True, text=True).stdout
    return [tuple(int(x, 16) for x in m) for m in re.findall(r"src=(\w+) dest=(\w+) len=(\w+)", out)]

def main(argv):
    path = argv[argv.index("--csv") + 1] if "--csv" in argv else None
    legs = [a for a in argv if a not in ("--csv", path)]
    if not legs: sys.exit(__doc__)
    dma = {l: reads(l) for l in legs}
    empty = [l for l in legs if not dma[l]]
    if empty: sys.exit(f"no DMAs in: {empty}")
    rows = []
    for name, i, off, size in entries():
        hit = {l: [(d, n) for s, d, n in r if s < off + size and s + n > off] for l, r in dma.items()}
        hit = {l: h for l, h in hit.items() if h}
        dests = sorted({d for h in hit.values() for d, _ in h})
        rows.append([name, i, f"{off:#09x}", size, len(hit), f"{dests[0]:#010x}" if dests else "", f"{dests[-1]:#010x}" if dests else "", next(iter(hit), "")])
    if path:
        with open(path, "w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow("file,entry,cart_offset,size,legs_reading,lowest_dest,highest_dest,first_leg".split(",")); w.writerows(rows)
    for name in AFS:
        mine = [r for r in rows if r[0] == name]
        print(f"{name}: {sum(r[4] > 0 for r in mine)}/{len(mine)} read; never read: {[r[1] for r in mine if not r[4]]}")

if __name__ == "__main__": main(sys.argv[1:])
