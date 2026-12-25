# ausfache's per-game values, read by the kit (kit/scripts/kitpath.py; contract: kit/README.md §5).
# Phase 3 needs only these; the mastering and release values come with Phase 4.
GAME_NAME = "Akatsuki Blitzkampf Ausf. Achse"
DAT = "captures/flat/ausfache.dat"      # scripts/build_flat.py: boot region decrypted, data region raw
CART_SIZE = 134217728                   # len(DAT)
GHIDRA_PROJECT = "ausfache3"            # kit/scripts/ghidra/run.sh
ENTRY_PC = "8c021000"                   # docs/kb/game.md; hex without 0x
STREAM_FLOOR = 0x800000                 # first streamed byte: below it, boot blob and test program
