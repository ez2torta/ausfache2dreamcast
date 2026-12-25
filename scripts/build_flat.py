#!/usr/bin/env python3
"""Build the correct flat cart image: boot region decrypted, data region raw.

The game's cart DMAs run with bit 30 (M4 encrypted-read flag) CLEAR, so everything from
0x800000 up must be the chips' raw bytes. cart2dat.py decrypts the whole ROM, which scrambles it.
Usage: build_flat.py <romset.zip> <cart2dat .dat> <out.dat>
"""
import sys, zipfile
SPLIT = 0x800000          # boot blobs (0x0, 0x400000) below; plaintext GD-style image above
CHIPS = ("ic8.bin", "ic9.bin")

def main(zip_path, dat_path, out_path):
    with zipfile.ZipFile(zip_path) as z:
        raw = b"".join(z.read(c) for c in CHIPS)
    with open(dat_path, "rb") as f:
        boot = f.read(SPLIT)
    assert len(raw) == 0x8000000, hex(len(raw))
    assert boot[:5] == b"NAOMI", "boot region is not decrypted"
    assert raw[SPLIT:SPLIT + 15] == b"SEGA SEGAKATANA", "data region is not plaintext"
    with open(out_path, "wb") as f:
        f.write(boot); f.write(memoryview(raw)[SPLIT:])
    print("OK", out_path, len(raw))

if __name__ == "__main__":
    if len(sys.argv) != 4: sys.exit(__doc__)
    main(*sys.argv[1:])
