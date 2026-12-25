# Phase 2 — Instrumented analysis: design spec

**Date:** 2026-12-25
**Status:** draft for review. Written after the first legs had run (the M4 question
decided what to capture), so it records approach and results so far as well as the plan.
**Predecessor:** `2026-11-02-charter-phase1-foundation-design.md`. Method: the playbook,
phase 2. Reference: senkosp's Phase 2 spec (2026-08-19).

## Purpose

Observe what the untouched game does at run time and record it as data that Phase 3 can
decide against. Behaviour, not code: function boundaries and patch plans are Phase 3.

Questions, from the charter:

1. What do the M4 cartridge semantics require of the port?
2. What does the game stream, from where, to where?
3. Does real play fit in 16 MB main / 8 MB VRAM / 2 MB ARAM, and how much is left at the
   top of main RAM for the isoldr carve?
4. Which inputs does it read, and where do its settings live?
5. Does it touch the serial port, the RTC or the watchdog?

## Approach

**Scripted legs on the instrumented fork.** One leg = one headless Flycast run with its own
cartlog, data directory and screenshots (`scripts/linux_leg.sh`). `scripts/press_plan.py`
generates timed presses, so legs repeat without a player.

- Legs that must reach a scene stop at a **frame**, not a time (`LEG_FRAMES`): a busy host
  silently shortened the first roster sweep.
- A leg counts as coverage only after its screenshot shows the scene.
- At most three legs at once on the 7 GB host.
- Register watches need the interpreter; everything else runs on the dynarec.
- **Fork change:** `docker/flycast-start-at2.patch` adds scripted controller 2 input and a P2
  JVS log line. Later it also got `FLYCAST_RAMDUMPS` and `FLYCAST_CAP`, which lowers a fighter's health and so changes
  the game; only the legs marked "aided" in the measurements use it.

Rejected: operator-played legs, as in senkosp (slower, not repeatable; still the fallback for
anything scripting cannot reach).

## Coverage and status

| Target | Status |
|---|---|
| M4 semantics; correct flat image | done: measurements §1-2 |
| Cart-read site and request format | done: §3 |
| Attract streaming and memory | done: §4 |
| Roster, 1P, all 13 characters | done: §5 |
| P1 input map; settings byte map | done: `input-map.md` |
| P2 inputs; 2P versus | done: `input-map.md`; measurements §6, two pairings |
| Loss, continue, game over | done: §6; continues accepted: §8 |
| Later stages, boss, ending; every stage background | done with a health-capped CPU: §8; other characters' endings running |
| Practice mode; mid-match join by P2 | done: §6 |
| `0x34` / ROM_OFFSETH reads during play and in the test menu | open |
| RTC, watchdog, serial verdicts (`FLYCAST_HWLOG`), play and test menu | open; `SERIALPOKE` is 0 so far |
| Merged streaming map as CSV (kit `parse_cartlog.py`) | done with one deviation (attract anchor), see `cart-streaming-map.md`; to refresh with the late-game legs |

## Design consequences already fixed by the data

- **The disc carries the `build_flat.py` image**: boot blobs decrypted, data region raw.
- **One hook covers streaming**: a single DMA site, whose caller takes GD-ROM FADs. The
  shim can serve `(FAD, sectors, destination)` directly; Phase 3 confirms the boundaries and
  the completion signalling.
- **No relocation expected.** Nothing measured crosses a Dreamcast limit. This stays an
  expectation until the open play legs are in.
- **The kit needs a variable-length EEPROM record**: 28 bytes here, 16 hardcoded.

## Risks

- **Top of main RAM.** The game's heap ends at the 16 MiB line, set by one literal
  (measurements §7). The isoldr carve needs that literal lowered by 64 KB; Phase 3 must
  measure free heap first.
- **Scripted play is shallow.** It presses at random; long matches, supers and late stages can
  peak higher. The open rows above exist for this.
- **Emulator only.** Timing, cache behaviour and real GD access are unproven until Phase 5.

## Gate to Phase 3

1. Every coverage row is done, or waived with a reason.
2. The streaming map is committed with the parser's checks passing.
3. Per-region peaks are recorded for attract, 1P and 2P.
4. Each device (serial, RTC, watchdog) has a verdict with evidence.
5. `00-status.md` names the Phase 3 starting addresses.
