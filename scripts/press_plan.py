#!/usr/bin/env python3
"""Print a FLYCAST_START_AT plan (<frame>:<DC kcode mask>, each press held 10 frames).

  press_plan.py play <slot>   1P arcade: pick roster slot (0 = Akatsuki, counting right), mash to the end
  press_plan.py gametest      system menu -> GAME TEST MODE
  press_plan.py assign <presses>  ... -> GAME ASSIGNMENTS, then one press per 30 frames:
                              s = Service (next item), t = Test (change/enter)
  press_plan.py vs1 | vs2     2P versus, controller 1 / controller 2 plan (P2 joins at character select)
  press_plan.py vs1h | vs2h   same, Murakumo vs Perfecti (P2's cursor starts on Perfecti)
  press_plan.py inputs        every control once, 60 frames apart
  press_plan.py practice      1P practice mode, mashing with Start presses mixed in
  press_plan.py join1 | join2 P1 plays arcade; P2 presses Start mid-match, both pick and fight
  press_plan.py long <slot> <seed> <last frame> [1]   1P arcade to the end, seeded mashing, Start accepts
                              continues; ARCADE NORMAL, or ARCADE EASY with the final 1
  press_plan.py lose          1P arcade, then hands off: lose, continue screen, game over
A leading "dc" (press_plan.py dc play 0) translates the plan for the Dreamcast disc, default pad layout:
Weak = X, Medium = Y, Strong = B (docs/kb/input-map.md); a "long" plan also waits 200 frames more after Start,
because the disc reaches character select later.
Frames were measured on ausfache legs: attract is up by 1500, character select by about 1750.
"""
import random, sys
C, B, A, START, UP, DOWN, LEFT, RIGHT = (1 << i for i in range(8))
SERVICE, TEST = 0x1000, 0x2000
SLOTS = 14                                      # 13 characters + "?"

def play(slot):
    p = [(1500, START), (1700, START)]
    f = 1820
    left = slot > SLOTS // 2                    # the cursor wraps
    for _ in range(SLOTS - slot if left else slot):
        p.append((f, LEFT if left else RIGHT)); f += 24
    p += [(f + 40, A), (f + 240, A)]            # character, then mode (ARCADE NORMAL is preselected)
    f += 440
    seq = [START, A, RIGHT, B, RIGHT, C, RIGHT, A, DOWN, B, LEFT, C]
    p += [(f + 20 * i, seq[i % len(seq)]) for i in range(600)]
    return p

def gametest():
    p = [(1500, TEST)] + [(1800 + 30 * i, SERVICE) for i in range(11)]
    return p + [(2200, TEST)]

def assign(presses):
    p = gametest() + [(2560, SERVICE), (2600, SERVICE), (2640, TEST)]
    return p + [(2760 + 30 * i, {"s": SERVICE, "t": TEST}[c]) for i, c in enumerate(presses)]

MASH = [A, RIGHT, B, RIGHT, C, A, DOWN, B, LEFT, C]

def vs(player, heavy=False):
    if player == 1: p = [(1500, START), (1700, START)] + ([(1860 + 24 * i, LEFT) for i in range(3)] if heavy else [])
    else: p = [(1760, START), (1800, START)] + ([] if heavy else [(1840, RIGHT), (1870, RIGHT)])
    p += [(f + 15 * player, A) for f in range(2000, 2800, 120)]      # confirm whatever is on screen
    mash = [LEFT if player == 2 and b == RIGHT else RIGHT if player == 2 and b == LEFT else b for b in MASH]
    return p + [(2900 + 20 * i + 7 * player, mash[(i + 3 * player) % len(mash)]) for i in range(400)]

def long(slot, seed, last, easy=0):
    rng = random.Random(seed)
    p = play(slot)[:-600]
    if easy: p.insert(-1, (p[-1][0] - 40, UP))  # ARCADE EASY: five stages
    f = p[-1][0] + 200
    n = 0
    while f < last:
        n += 1
        if n % 4 == 0: p.append((f, START))     # other buttons speed the CONTINUE? countdown up
        else: p.append((f, rng.choice([A, B, C, C, B | DOWN, C | DOWN, A | RIGHT, B | RIGHT, C | RIGHT,
                                       B | LEFT, C | LEFT, RIGHT, UP | RIGHT, B | C])))
        f += 14
    return p

def practice():
    p = [(1500, START), (1700, START), (1860, A), (2030, DOWN), (2060, DOWN), (2100, A)]
    p += [(f, A) for f in range(2220, 2900, 80)]                     # dummy pick, any prompts
    return p + [(2960 + 20 * i, START if i % 40 == 39 else MASH[i % len(MASH)]) for i in range(200)]

def join(player):
    if player == 1:
        p = play(0)
        return [x for x in p if x[0] < 3400] + [(f, A) for f in range(3700, 4500, 110)] + \
               [(4600 + 20 * i, MASH[i % len(MASH)]) for i in range(120)]
    return [(3400, START), (3440, START)] + [(f, A) for f in range(3750, 4500, 110)] + \
           [(4607 + 20 * i, MASH[(i + 5) % len(MASH)]) for i in range(120)]

def inputs():
    keys = [A, B, C, UP, DOWN, LEFT, RIGHT, SERVICE, START]
    return [(1500 + 60 * i, k) for i, k in enumerate(keys)]

def lose():
    return [(1500, START), (1700, START), (1860, A), (2060, A)] + [(f, START) for f in range(2260, 2700, 80)]

def to_dc(m):
    return m & ~(A | B | C) | (0x400 if m & A else 0) | (0x200 if m & B else 0) | (B if m & C else 0)

if __name__ == "__main__":
    dc = sys.argv[1:2] == ["dc"]
    if dc: del sys.argv[1]
    if sys.argv[1:2] == ["play"] and len(sys.argv) == 3: plan = play(int(sys.argv[2]))
    elif sys.argv[1:2] == ["assign"] and len(sys.argv) == 3: plan = assign(sys.argv[2])
    elif sys.argv[1:] in (["vs1"], ["vs2"], ["vs1h"], ["vs2h"]):
        plan = vs(int(sys.argv[1][2]), sys.argv[1].endswith("h"))
    elif sys.argv[1:2] == ["long"] and len(sys.argv) in (5, 6): plan = long(*map(int, sys.argv[2:]))
    elif sys.argv[1:] == ["practice"]: plan = practice()
    elif sys.argv[1:] in (["join1"], ["join2"]): plan = join(int(sys.argv[1][4]))
    elif sys.argv[1:] == ["inputs"]: plan = inputs()
    elif sys.argv[1:] == ["lose"]: plan = lose()
    elif sys.argv[1:] == ["gametest"]: plan = gametest()
    else: sys.exit(__doc__)
    if dc: plan = [(f + (200 if f > 1700 and sys.argv[1] == "long" else 0), to_dc(m)) for f, m in plan]
    print(",".join(f"{f}:{m:x}" for f, m in plan))
