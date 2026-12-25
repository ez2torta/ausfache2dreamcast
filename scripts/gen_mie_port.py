#!/usr/bin/env python3
"""The kit's gen_mie_blobs.py for a game record that is not 16 bytes long (this game's has 28).
Same options. EEPROM layout: docs/kb/input-map.md. The output embeds the game ID: never commit it.
"""
import os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.environ.setdefault("PORT_ROOT", ROOT)
sys.path.insert(0, os.path.join(ROOT, "kit/scripts"))
import gen_mie_blobs as kit

RECORD_LEN = 28

def game_area(record):
    head = kit.crc16(record).to_bytes(2, "little") + bytes([RECORD_LEN] * 2)
    return head * 2 + record * 2

kit_check = kit.check_inputs
def check_inputs(header, record, coin_setting):
    if len(record) != RECORD_LEN: sys.exit(f"gen_mie_port: DEFAULT_RECORD is {len(record)} B, need {RECORD_LEN}")
    kit_check(header, record[:16], coin_setting)      # the kit's other checks

kit.game_area, kit.check_inputs = game_area, check_inputs
if __name__ == "__main__":
    # measured CRC of the factory record (input-map.md)
    assert kit.crc16(bytes.fromhex(kit.menu_def.DEFAULT_RECORD)) == 0x913C, "DEFAULT_RECORD is not the factory record"
    kit.main()
