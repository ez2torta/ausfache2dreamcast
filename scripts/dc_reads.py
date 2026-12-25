#!/usr/bin/env python3
"""Cart reads of a Dreamcast leg (TRACE=1 SERIAL=1 disc) against a Naomi leg.
Usage: dc_reads.py <dc leg> <naomi leg>      (captures/<dc leg>.out, captures/<naomi leg>.log)
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cart_map import reads
if len(sys.argv) != 3: sys.exit(__doc__)
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
a = [tuple(int(x, 16) for x in m) for m in re.findall(rb"CART off=(\w+) len=(\w+) dst=(\w+) n=", open(f"{root}/captures/{sys.argv[1]}.out", "rb").read())]
b = [(s, n, d) for s, d, n in reads(sys.argv[2])]
m = min(len(a), len(b))
def eq(k): return next((i for i in range(m) if a[i][:k] != b[i][:k]), m)
print(f"{sys.argv[1]}: {len(a)} reads, {sys.argv[2]}: {len(b)}; same offset+length for the first {eq(2)}, with the same destination {eq(3)}")
if eq(2) < m: print("first difference:", [hex(x) for x in a[eq(2)]], [hex(x) for x in b[eq(2)]])
