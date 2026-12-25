#!/usr/bin/env python3
"""Print a FLYCAST_START_AT plan (<frame>:<DC kcode mask>, each press held 10 frames).

  press_plan.py play <slot>   1P arcade: pick roster slot (0 = Akatsuki, counting right), mash to the end
  press_plan.py gametest      system menu -> GAME TEST MODE
  press_plan.py assign <presses>  ... -> GAME ASSIGNMENTS, then one press per 30 frames:
                              s = Service (next item), t = Test (change/enter)
Frames were measured on ausfache legs: attract is up by 1500, character select by about 1750.
"""
import sys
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

if __name__ == "__main__":
    if sys.argv[1:2] == ["play"] and len(sys.argv) == 3: plan = play(int(sys.argv[2]))
    elif sys.argv[1:2] == ["assign"] and len(sys.argv) == 3: plan = assign(sys.argv[2])
    elif sys.argv[1:] == ["gametest"]: plan = gametest()
    else: sys.exit(__doc__)
    print(",".join(f"{f}:{m:x}" for f, m in plan))
