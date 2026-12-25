# Phase 3 — Reverse engineering: design spec

**Date:** 2026-12-25
**Status:** written alongside the first results; the operator asked to proceed without a separate
design review.
**Predecessor:** Phase 2 (`2026-12-25-phase2-instrumented-analysis-design.md`), accepted by the
operator on 2026-12-25 together with the attract-anchor deviation.
**Precedent:** senkosp's Phase 3 spec (2026-08-19). Same method, fewer targets.

## Purpose

Give every hardware touchpoint an exact address and a patch plan (playbook, phase 3 gate), and
prove the memory plan in the emulator before Phase 4 spends anything on it.

What is different from senkosp:

- **No content relocation.** Everything the game places in RAM and VRAM is already under the
  Dreamcast's 16 MB / 8 MB (Phase 2, §5-8).
- **Backup SRAM is used.** The game writes `0xa0200000`, which is flash on a Dreamcast.
- **The game writes its own EEPROM record** (Maple sub `0x0b` from game code); in senkosp only the
  BIOS did.
- **M4 cartridge:** the port runs from the `build_flat.py` image; the game never probes for M4.

## Targets

1. Entry chain and stacks.
2. Cart-read function and its request format.
3. Controller and EEPROM path.
4. BIOS dependencies: ROM data reads, code run from low RAM, restart path.
5. RTC, SCIF, watchdog: static verdicts to back the Phase 2 measurements.
6. Backup SRAM: every access site, and a redirect.
7. Memory budget: heap bounds, free space, room for shim, SRAM twin and isoldr.
8. Every cart, G1 and Maple register literal in the boot program.
9. Dry run of targets 6 and 7 on the Naomi profile.

## Method

Ghidra 12.1.2 headless through the kit's `scripts/ghidra/run.sh` (`scripts/gh.sh` runs it in the dev
container) for the static side; Phase 2 captures and new legs for the dynamic side. An address counts as
established when both agree, or when the code cannot run in a capture and the verdict says so.

Dry run: `scripts/reloc_patchset.json` applied to the flat image with `kit/scripts/apply_reloc.py`.
Checks: no game access to `0x0020xxxx`; the attract stream (offset, length) identical to `p2-attract`;
full arcade runs through the ending; memory peaks under the lowered top.

Limits: the dry run shows that the game tolerates the patches on Naomi emulation. It says nothing about
a Dreamcast. The second program on the cart (test mode, cart `0x400000`) is not part of the port's image;
settings come from the pre-game menu (playbook, Definition of done §4).

## Gate

1. Targets 1-8 answered in `docs/kb/boot-binary.md`, each with address, evidence and Phase 4 action.
2. The dry run passes, or its failure is recorded and another plan chosen.
3. The Dreamcast pad and stick layout is agreed with the operator (`input-map.md`).
4. `00-status.md` names Phase 4's inputs.
