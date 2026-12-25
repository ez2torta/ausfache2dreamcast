#!/usr/bin/env python3
"""Where match loads land in main RAM: BASE + P1 pack + P2 pack + stage pack, each rounded to 2 KB.
In an ending the same three packs load above the ending packs (demo/<chr>/2000, demo/cmn/*).
Usage: match_load.py <leg>...   check the model against captured legs, then print the worst case
       match_load.py --find <hex end>   list the matches that would end at that offset
"""
import sys, itertools
from cart_map import AFS, IMAGE, entries, label, reads
BASE = 0x1E64A0                                 # main-RAM offset, measured (docs/kb/cart-streaming-map.md)
img = open(IMAGE, "rb")
FILES = [(label(img, n, o), o, (s + 2047) & ~2047) for n, _, o, s in entries() if n == "DATA"]
SIZE = {n: s for n, _, s in FILES}
CHARS = [n for n in SIZE if n.startswith("chr/") and "cmn" not in n]
STAGES = [n for n in SIZE if n.startswith("stg/") and n[4:].isdigit()]
ENDING = [n for n in SIZE if n.startswith("demo/cmn/") or n.startswith("demo/") and n.endswith("/2000")]
end = lambda a, b, s: BASE + SIZE[a] + SIZE[b] + SIZE[s]

def matches(leg):
    """(chr, chr, stage, observed end, bytes of ending packs below) for each run of loads that finishes with a numbered stage."""
    packs = []
    for src, dest, n in reads(leg):
        name = next((f for f, o, s in FILES if o <= src < o + s), None)
        if name not in CHARS + STAGES + ENDING: continue
        top = (dest & 0x1FFFFFFF) - 0x0C000000 + n
        # one pack arrives in several reads; a mirror match loads the same pack twice, back to back
        if packs and packs[-1][0] == name and packs[-1][1] == top - n and packs[-1][2] < SIZE[name]:
            packs[-1][1] = top; packs[-1][2] += n
        else: packs.append([name, top, n])
    for i in range(2, len(packs)):
        if packs[i][0] in STAGES and packs[i-1][0] in CHARS and packs[i-2][0] in CHARS:
            below = 0
            for name, _, _ in reversed(packs[:i-2]):
                if name not in ENDING: break
                below += SIZE[name]
            yield packs[i-2][0], packs[i-1][0], packs[i][0], packs[i][1], below

if __name__ == "__main__":
    if not sys.argv[1:]: sys.exit(__doc__)
    every = [(end(a, b, s), a, b, s) for a, b in itertools.combinations_with_replacement(CHARS, 2) for s in STAGES]
    if sys.argv[1] == "--find":
        for r in every:
            if r[0] == int(sys.argv[2], 16): print(*r[1:])
        sys.exit()
    ok = bad = endings = 0
    for leg in sys.argv[1:]:
        for a, b, s, top, below in matches(leg):
            if top == end(a, b, s) + below: ok += 1; endings += below > 0
            else: bad += 1; print(f"MISMATCH {leg}: {a} {b} {s} ends {top:#x}, model {end(a, b, s) + below:#x}")
    print(f"model: {ok} matches agree ({endings} of them in an ending), {bad} differ")
    w = max(every); print(f"worst case of {len(every)}: {w[0]:#x} {w[1:]}")
    demo = lambda pick: max(SIZE[n] for n in SIZE if n.startswith("demo/") and pick(n))
    story = demo(lambda n: "cmn" not in n and n.split("/")[2][0] == "0")
    ending = demo(lambda n: n.endswith("/2000")) + demo(lambda n: "cmn" in n)
    print(f"upper bound with the largest story pack above: {w[0] + story:#x}; with the largest ending packs below: {w[0] + ending:#x}")
    sys.exit(1 if bad or not ok else 0)
