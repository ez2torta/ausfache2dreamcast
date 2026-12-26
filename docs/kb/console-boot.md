# Console boot: first hardware report and the check discs (2026-12-25)

**Report (operator):** this disc does not start (nor does another one built with the same tools). Setup: openMenu 1.7.3, a Chinese GDEMU clone,
DreamPSU. Not known yet: what the screen shows, clone firmware, cable, console model, whether other CDIs start.
**No cause is established.** Everything below is emulator evidence or other projects' reports.

## What we know
- The CDI layout itself has started on a console with GDEMU: senkosp, "Hardware round 5" (`../senkosp2dreamcast/docs/kb/tooling.md`),
  with the same `make_cdi.py` chain and an mkdcdisc IP.BIN. Ours are the first built on Linux.
- Sector checksums (EDC) in our CDI are right in about 800 sampled sectors; the two exceptions are the last two
  sectors of the track, which cdi4dc writes itself.
- The kit's CDI README sends GDEMU users to the GDI build (`kit/scripts/make_cdi.py`, `README`).

## Suspects outside the disc
- openMenu's Fast Boot: its developer reports that CDIs fail to start with it on one new clone, KatanaDrive, which announces
  a GD-ROM for a CD image, and says other clones have shown no such problem (https://x.com/DerekPascarella/status/2102045791397302425).
- Consoles whose BIOS refuses MIL-CD start no CDI at all; a GDI is not affected.

## Discs
| Disc | Built by | Tells |
|---|---|---|
| check CDI | `scripts/build_diag.sh` | console + clone + menu can start a CDI (mkdcdisc end to end) |
| check CDI, game layout | same | our own CDI chain (scramble, mkisofs, cdi4dc) |
| check GDI | same | a GDI made without a donor disc |
| game, debug, CDI and GDI | `scripts/build_hw.sh` | numbered loader steps on screen, then coloured blocks at the top while the game starts |

`scripts/make_plain_gdi.py` makes the GDI without a donor: the kit's track layout, mkdcdisc's IP.BIN with the device string
`GD-ROM1/1`, and the track table that GDIBuilder writes (`GDromBuilder.cs`, `UpdateIPBIN`). It has run only in the emulator with
its built-in BIOS, which is more lenient than a console.

**Emulator:** the three check discs reach their screen; both debug discs pass loader steps 1-7 and start the game.

## First console results with the check discs (2026-12-25, operator's video)

Setup read from the video: GDEMU 5.15.0, openMenu 1.7.3-ateam, VGA, region 110, system rev 0x10. openMenu's Boot Mode showed Fast Boot when the video starts.

| Disc | Result |
|---|---|
| check CDI, check CDI in game layout, check GDI | **all three start** and read the disc |
| Akatsuki, debug CDI | loader steps 1-7 pass, the pre-game menu works; then "NOW LOADING" stays. One green block (slot 1: first controller transaction served). No magenta block (slot 4: first disc stream), which the emulator shows |

So the disc images, the clone and the menu are not the problem, and the loader runs to its last step: **the hang is after the hand-off to the game.** The game GDI
discs are not in the video. Cause not established. Flycast does not show it; things it does not model, such as the operand cache, are candidates only.

### Cause of the hang, found on an emulator that models the cache (2026-12-25)

Every earlier run used Flycast's default build, which has no SH-4 caches. Built with `-DSTRICT_MODE` (`core/build.h`; instruction and operand cache in `core/hw/sh4/sh4_cache.h`)
and run with `config:Dynarec.Enabled=no`, the console discs stop on the same screen as on the console ("NOW LOADING / 7 READY"). The hand-off stub read its copy records from RAM
and found them not written (first length 0), so it jumped to the game without having copied it: the records were still only in the operand cache.

The loader wrote them back with KOS `dcache_purge_range`, which above 39936 bytes purges the whole cache through a dummy buffer (KOS `arch/cache.h`, `arch_dcache_purge_all`). Why that
left them unwritten is not established (candidates: the inline asm has no "memory" clobber, so the compiler may move stores past it; or the emulator's `movca.l` path).
Fix: `write_back()` in `loader/main.c`, one `ocbp` per line with a memory clobber. With it the debug disc runs past the hand-off on the same emulator build.
**Not yet verified on a console.**

The emulator build and how to run it: `tooling.md`.

### Verified on the console (2026-12-26)

Operator, GDEMU 5.15.0, openMenu 1.7.3, VGA: "el akatsuki funciono hermoso". Modes and duration tried are not recorded. What is left: `../superpowers/plans/2026-12-26-pendientes.md`.
