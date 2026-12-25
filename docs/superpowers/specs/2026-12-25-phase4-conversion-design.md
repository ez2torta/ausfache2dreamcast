# Phase 4 — Conversion: design spec

**Date:** 2026-12-25
**Status:** draft for the operator's review.
**Predecessor:** Phase 3 (`2026-12-25-phase3-reverse-engineering-design.md`, results in `docs/kb/boot-binary.md`).
**Precedent:** senkosp Phase 4 (2026-08-22) and its shims, consumed through the port kit (`kit/README.md`).

## Purpose

A disc image that boots in Flycast's Dreamcast profile, runs attract and is playable with a pad and a stick.
The emulator proves only that much; the verdict is Phase 5, on a console.

## Approach

senkosp's architecture on the kit: a KOS loader stages the patched program, the shim, and the BIOS slices, then
jumps to the game. The shim replaces the cart reads with disc reads and the Naomi I/O board with Dreamcast
controllers. The two games share the SDK, and the hook points were found by signature (`boot-binary.md` §10), so
senkosp's `cart.c`, `mtramp.S` and patch table are adapted by address. Its game-specific hooks (VRAM carve,
menu pre-free, compressed paks) are left out.

What this port adds:

- backup-SRAM redirect and the lowered heap top (`scripts/reloc_patchset.json`, dry-run proven);
- a 28-byte game settings record; the kit assumes 16 (`input-map.md`);
- acceptance of the game's own EEPROM writes.

## Discs

- **CDI first.** `kit/scripts/make_cdi.py` needs no donor disc. The cart image is 128 MB, so it fits a CD-R.
- **GDI second.** `kit/scripts/make_gdi.py` clones a donor image, `[GDI] Dolphin Blue.7z`, which only the
  operator can supply.

Neither image is ever committed or uploaded: both contain the game.

## Milestones

1. **M1, first boot:** CDI starts the game in the DC profile and reaches the title; no menu.
2. **M2, attract:** the reads match the Naomi legs for the same image; no access to flash or real G1 registers.
3. **M3, playable:** pad and stick with the approved layout, both ports; a full arcade run.
4. **M4, pre-game menu:** the seven settings, pad layout choice; free play fixed.
5. **M5, audit:** kit tripwires (Maple literals, VMU untouched), GDI if the donor is available.

## Later, not in this phase

**Custom button configuration** (operator, 2026-12-25: wanted, can come later). The kit already has a layouts library
with custom slots, so the shim keeps its layout words from the start and only the menu page is deferred.

## Risks

- Video: senkosp needed hooks for TV cables; this game's equivalents are not located yet.
- Disc throughput: each match reloads both characters while music streams. Unknown until Phase 5.
- The loader itself is linked where the shim goes; the kit's handoff stub handles it, but the memory map must be checked
  against this game's own.

## Gate

M1-M4 in the emulator, `make test` green, and the evidence recorded in `docs/kb/phase4-conversion.md`.
