"""Settings the port boots with (kit contract: kit/README.md §5; the menu itself comes later)."""
# GAME ASSIGNMENTS record, 28 bytes, factory defaults (docs/kb/input-map.md): bytes 0-3 id, 4-14 name,
# 16 flags, 20 difficulty, 21 CPU rounds, 22 VS rounds, 23 round time, 24 practice time.
DEFAULT_RECORD = ("80c96304" + "akabkacdata".encode().hex() + "0000000000" + "0201010201" + "000000")
SYSTEM_COIN_SETTING = 27    # FREE PLAY
