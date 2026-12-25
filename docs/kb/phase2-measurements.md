# Phase 2 measurements — ausfache

Fork `5a67c8d87`, Linux build (`tooling.md` §Linux dev container). Legs live in
`captures/` (gitignored). All 2026-12-25. Emulator evidence only; nothing here has
run on hardware.

## 1. The M4 questions — answered

**Only the boot region is encrypted; the game reads its data raw.**

- After the handoff the game writes ROM_OFFSETH (`0x5f7000`) only as `0xa000`
  (PCs `8c028464`, `8c028952`): bit 14 (= PIO-offset bit 30, the M4 encrypted-read
  flag, fork `m4cartridge.cpp:113-117`) is clear. Its DMA offset-high writes
  (`8c02847a`) are `0x8000 | offset>>16`, bit 14 also clear. Leg `p2-regs-m4`
  (interpreter, `FLYCAST_RDWATCH`/`FLYCAST_WRWATCH`).
- The BIOS loads the boot blob with ROM_OFFSETH `0xc000` (bit 30 set; PC `ac019636`).
- The raw chips at `0x800000` start `SEGA SEGAKATANA SEGA ENTERPRISES`; the
  `cart2dat.py` image has noise there because `m4dec` "decrypts" the whole ROM.
- **Proof:** boot region `[0, 0x800000)` from `ausfache.dat` + raw chips above it
  (`scripts/build_flat.py`, md5 `7d04dddf19230924e7f9fd49a6bdcf74`) boots as a plain
  cartridge: 37 of 37 CARTDMA tuples in an 80 s leg equal the romset's first 37, no
  return to the BIOS menu (`p2-hybrid2`; `img/ausfache-flat-hybrid.png`).

This is the cause Phase 1 left "not established". Consequence: **the root
`ausfache.dat` is right for code (Ghidra) and wrong for data; the disc must carry the
`build_flat.py` image.**

**Cart-ID register `0x34`:** read by the BIOS only (PC `0c032f78`, before the
handoff). No game read of `0x34` or ROM_OFFSETH appeared in `p2-regs-m4` (150 s of
attract). Gameplay and test menu not yet covered. The hybrid boot shows attract does
not need the M4 answers.

Trap: the fork picks the BIOS by ROM basename (`FindGame`, `naomi_cart.cpp`). A flat
image not named `ausfache.dat` gets another region's BIOS and stops at `ERROR 02 THIS
GAME IS NOT ACCEPTABLE BY MAIN BOARD` (leg `p2-hybrid`).

## 2. Cart layout

| Cart offset | Content |
|---|---|
| `0x0000000` | main boot blob, 1 MiB, encrypted |
| `0x0400000` | test-mode boot blob, 1 MiB, encrypted |
| `0x0800000` | GD-ROM data-track image, plaintext: IP.BIN, ISO9660 PVD at `+0x8000`, LBA base 45000 |
| `0x080a800` | `BGM.AFS`, LBA 45021, 42,405,888 B, 24 entries |
| `0x307b800` | `DATA.AFS`, LBA 65727, 34,160,640 B, 110 entries |
| `0x510f800` | end of data; the rest is fill |

About 73 MiB of streamed data.

## 3. The cart-read routine (Phase 3 lead)

One DMA kick site in every leg: `CARTDMAPC` `8c028898` (dynarec block PC). Its caller, at
`0x8c028400`-`0x8c02849a`, takes a **GD-ROM FAD**, from the disassembly:

    cart_offset = (FAD - 45150) * sector_size + *(u32*)0x8c0c3dc8   ; = 0x800000

`r13` points at the request: `[0]` FAD, `[4]` sector count, `[8]` destination.
So the game already asks for GD sectors, which is close to the kit's
GD driver interface. Function boundaries still to be confirmed in Ghidra.

The other game writes to `0x5f700c` (value `0xc000`, PCs `8c063f5c`, `8c064424`) are
not yet explained.

`0x8c02e09a`, seen in the failing flat leg, is a leaf that stores 0 to
`0xff000010` (MMUCR): the symptom of the exit, not its cause.

## 4. Attract streaming and memory

Leg `p2-control` (romset, dynarec, 430 s wall, last grab at frame 18600, so about 310
emulated seconds; the host ran below real time). Title, live demo fight and rankings seen.

- 241 DMAs, sources `0x800000`-`0x510e000`, all from the one kick site; every source
  and length a multiple of 2048; highest destination end `0x4bb4a0`.
- Main-RAM write-truth: high `0xf9437c` (about 430 KB under 16 MiB), nothing above 16 MiB.
- VRAM: high `0x786e80`, nothing above 8 MiB.
- ARAM: content high `0x1ffff0`, no content above 2 MiB (the rest is fill).
- `SERIALPOKE`: 0.

## Still open

- Real play: roster, 2P, continue, test menu.
- Input map; serial/RTC verdicts; top-of-RAM headroom for the isoldr carve.
