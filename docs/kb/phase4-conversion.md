# Phase 4: conversion

Emulator evidence only (Flycast fork, Dreamcast profile, its built-in BIOS replacement `reios`; no real BIOS and no
console yet). Leg names are files under the gitignored `captures/`.

## What the disc does

1. `loader/main.c` (KOS) reads the 1 MB boot program from the disc, re-reads its last sector with the shim's own raw-ATA
   driver and compares, applies the patch table (each entry checks the old bytes first), and jumps to the kit's hand-off stub.
2. The stub places the game (`0x8c020000`), the shim (`0x8c010000`), the BIOS slices (`0x8c000600`, `0x8c018000`) and a
   zeroed backup-SRAM twin (`0x8cfee000`), then enters the game at `0x8c021000`.
3. The shim (`shims/src/`) answers cart reads from the disc and turns Dreamcast controllers into the arcade I/O board's replies.

Patch table: 70 entries (`scripts/build_patch_table.py`): 12 relocation words, 29 cart/G1 and 18 Maple register words,
4 function hooks, the Maple kick pointer, 5 boot-time Maple detours, the restart jump. `scripts/test_patch_table.py` checks that no
cart/G1/Maple register literal of the boot program is left, except the crash-dump list.

Settings are the factory ones, in free play. The kit's generator only takes 16-byte records, so
`scripts/gen_mie_port.py` wraps it for this game's 28 (`input-map.md`).

## Not in this build

Pre-game menu, prefetch ring, warm boot (A+B+X+Y+Start does a cold reboot), 15 kHz video for TV cables (hooks not
located; senkosp got no sync on a TV cable without them, so assume VGA only), custom button configuration, GDI, DreamShell.

## M1: first boot (2026-12-25)

Leg `dc1`, trace build, 2,040 frames: warning screen, logos and the opening, "FREE PLAY" shown, no shim error. Its 30 cart
reads equal the first 30 of the patched Naomi leg `p3-dry-attract2` in offset, length and destination
(`scripts/dc_reads.py`).

## Further legs of the same build (2026-12-25)

All but `dc-attract` and `dc-confirm` (trace build) use the release disc without serial output. No shim error or loader halt in any.

| Leg | What it shows |
|---|---|
| `dc-attract`, 9,000 frames | Title screen and demo loop. First 98 reads equal `p3-dry-attract2`; then attract draws another demo fight, the behaviour `boot-binary.md` §9 already saw between images |
| `dc-confirm`, 4,200 frames, full resolution | 1P: character, ARCADE NORMAL, story scene, stage 1 fight against Marilyn under pad control |
| `dc-vs`, 5,400 frames | Second controller joins, both pick, versus fight |
| `dc-play`, `dc-arcade640` | Practice mode and its menu |
| `dc-hw`, 4,000 frames, interpreter, `FLYCAST_HWLOG=uniq` | From game code: no access to the cart, Maple or `0x0020xxxx` ranges. The two BIOS probes (`0xa0060000`, `0xa01ffd00`) fail their compare as planned. One G1 read (`0x5f74b0`, PC `8c026412`) is attributed to the loader, which runs over that address first: the game's instruction there is a byte store |

- **Weak confirms and Strong goes back** in the character and mode menus.
- Legs with `rend.Resolution=240` show horizontal stripes on the fighters. The Naomi legs do the same at that setting and
  full-resolution frames are clean, so it is the capture, not the port.
- Not covered: a full arcade run on the disc, the arcade stick, load times, sound (null audio), a real BIOS, a console.
