# ausfache's per-game values, read by the kit (kit/scripts/kitpath.py; contract: kit/README.md §5).
GAME_NAME = "Akatsuki Blitzkampf Ausf. Achse"
DAT = "captures/flat/ausfache.dat"      # scripts/build_flat.py: boot region decrypted, data region raw
CART_SIZE = 134217728                   # len(DAT)
GHIDRA_PROJECT = "ausfache3"            # kit/scripts/ghidra/run.sh
ENTRY_PC = "8c021000"                   # docs/kb/game.md; hex without 0x
STREAM_FLOOR = 0x800000                 # first streamed byte: below it, boot blob and test program
IP_PRODUCT = "T-ABK001M"                # IP.BIN: made-up serial, same convention as senkosp's
IP_VERSION = "V0.100"
IP_DATE = "20261225"
IP_COMPANY = "SEGA LC-T-99"             # string the kit's ports use
IP_TITLE = "AKATSUKI BLITZKAMPF AUSF ACHSE"
ISOLDR_MEMORY = "8cff0000"              # above the lowered heap top and the SRAM twin; not tried on hardware
ISOLDR_HEAP = "8cff7a00"
CDI_FILE = "ausfache.cdi"
ISO_VOLUME = "AUSFACHE"
TEXPATCH = False
PATCH_PREFIX = "ausfache"
