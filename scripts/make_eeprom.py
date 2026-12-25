#!/usr/bin/env python3
"""Change GAME ASSIGNMENTS in a saved EEPROM (map: docs/kb/input-map.md).
Usage: make_eeprom.py <in.eeprom> <out.eeprom> <byte>=<value>...     e.g. 20=0 21=0 (difficulty 1, one CPU round)
"""
import sys
OFF, LEN = 0x2C, 28

def crc16(buf):                      # Naomi EEPROM CRC, as kit/scripts/eeprom_game_diff.py
    n = 0xDEBDEB00
    for b in buf:
        n = (n & 0xFFFFFF00) + b
        for _ in range(8):
            n = ((n << 1) + 0x10210000) & 0xFFFFFFFF if n & 0x80000000 else (n << 1) & 0xFFFFFFFF
    for _ in range(8):
        n = ((n << 1) + 0x10210000) & 0xFFFFFFFF if n & 0x80000000 else (n << 1) & 0xFFFFFFFF
    return n >> 16

def main(src, dst, *sets):
    e = bytearray(open(src, "rb").read())
    rec = bytearray(e[OFF:OFF + LEN])
    assert len(e) == 128 and e[0x26] == LEN and crc16(rec) == e[0x24] | e[0x25] << 8, "not a valid ausfache EEPROM"
    for s in sets:
        i, v = (int(x, 0) for x in s.split("="))
        assert 16 <= i <= 24, "only bytes 16-24 are settings"
        rec[i] = v
    hdr = crc16(rec).to_bytes(2, "little") + bytes([LEN, LEN])
    e[0x24:0x24 + 8 + 2 * LEN] = hdr * 2 + rec * 2
    open(dst, "wb").write(e)
    print("OK", dst, rec[16:25].hex(" "), "crc", hdr[:2].hex())

if __name__ == "__main__":
    if len(sys.argv) < 4: sys.exit(__doc__)
    main(*sys.argv[1:])
