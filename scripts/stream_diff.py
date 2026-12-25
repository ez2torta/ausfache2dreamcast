#!/usr/bin/env python3
"""Compare the (cart offset, length) sequence of two legs; destinations are ignored (relocation moves them).
Usage: stream_diff.py <leg a> <leg b>
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cart_map import reads
if len(sys.argv) != 3: sys.exit(__doc__)
a, b = ([(s, n) for s, _, n in reads(l)] for l in sys.argv[1:])
n = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
print(f"{sys.argv[1]}: {len(a)} reads, {sys.argv[2]}: {len(b)}; identical for the first {n}" + ("" if n == min(len(a), len(b)) else f"; then {a[n]} vs {b[n]}"))
moved = {db - da for (_, da, _), (_, db, _) in list(zip(*(reads(l) for l in sys.argv[1:])))[:n]}
print("destination shifts over that part:", sorted(hex(m) for m in moved))
