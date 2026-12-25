# Phase 4: conversion

Emulator evidence only (Flycast fork, Dreamcast profile, its built-in BIOS replacement `reios`; no real BIOS and no
console yet). Leg names are files under the gitignored `captures/`.

## What the disc does

1. `loader/main.c` (KOS) reads the 1 MB boot program from the disc, re-reads its last sector with the shim's own raw-ATA
   driver and compares, applies the patch table (each entry checks the old bytes first), and jumps to the kit's hand-off stub.
2. The stub places the game (`0x8c020000`), the shim (`0x8c010000`), the BIOS slices (`0x8c000600`, `0x8c018000`) and a
   zeroed backup-SRAM twin (`0x8cfee000`), then enters the game at `0x8c021000`.
3. The shim (`shims/src/`) answers cart reads from the disc and turns Dreamcast controllers into the arcade I/O board's replies.

Patch table: 72 entries (`scripts/build_patch_table.py`): 12 relocation words, 29 cart/G1 and 18 Maple register words,
4 function hooks, the Maple kick pointer, 5 boot-time Maple detours, the restart jump, 2 display words. `scripts/test_patch_table.py` checks that no
cart/G1/Maple register literal of the boot program is left, except the crash-dump list.

Settings start as the factory ones, in free play. The kit's generator only takes 16-byte records, so
`scripts/gen_mie_port.py` wraps it for this game's 28 (`input-map.md`).

## Not in this build

Prefetch ring, warm boot (A+B+X+Y+Start does a cold reboot), GDI, DreamShell. TV-cable video, the menu and custom
buttons came after the first disc, see below.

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

The operator ran the first disc (md5 `0cc0a9b6...`) in their own Flycast on 2026-12-25: "funciona".

## Video on TV cables (2026-12-25)

Same SDK code as senkosp, so its fix applies (`../senkosp2dreamcast/docs/kb/phase6-release.md`, where a real TV and a
real VGA monitor confirmed it; **not tried on hardware for this game**):

| Word | Old value | New | Purpose |
|---|---|---|---|
| `0x8c03d728` | `0x8c02aa2e` (returns the monitor code the Naomi BIOS stores) | `shim_monitor_sense` | 31 kHz on VGA, 15 kHz otherwise |
| `0x8c0abc68` | `0x8c03d60e` (SDK display init; the game passes `0x80000038`, "auto") | `shim_vid_init` | calls it, then puts the loader's raster timing back |

Each old value appears once as an aligned word in the boot program. Serial legs `tv-comp2` and `tv-vga2` (`Dreamcast.Cable` 3 and 0),
registers after the SDK's init:

| Register | Composite | VGA |
|---|---|---|
| `FB_R_CTRL` | `00000005` | `00800005` |
| `FB_R_SIZE` | `1413b53f` (the value senkosp's composite leg gave) | `0017753f` |
| `SPG_CONTROL` | `00000150` (interlaced NTSC) | `00000100` |
| `SPG_LOAD` | `020c0359`, as the loader left it | same |

The picture is normal in both (`tv-comp`, `tv-vga`, 900 frames). Flycast draws a picture whatever the timing, so only a TV can confirm sync.
Earlier `dc-*` legs ran on Flycast's default cable, composite, with the first disc still asking for 31 kHz.

## Full arcade runs from the disc (2026-12-25)

First disc, `LONG_DC=1 LONG_NAME=full LONG_CAP=... scripts/long_legs.sh 30000 12:1 9:1 0:1`, health-capped like the Phase 2 and 3 runs
(the CPU is held at 1 health and P1 refilled, so these show loading and flow, not balance). No shim error in any.

| Leg | Result | Reads |
|---|---|---|
| `dc-full12-1`, Perfecti | Beat Murakumo, ending pack `demo/per/2000`, GAME OVER, new record, started a second game | 573 |
| `dc-full9-1`, Adler | Beat Murakumo, ending pack `demo/adl/2000`, GAME OVER, new record | 552 |
| `dc-full0-1`, Akatsuki | Reached Murakumo; the leg ended at frame 30,000 before the result | 549 |

## Pre-game menu (2026-12-25)

`loader/textmenu.c` (screens) and `loader/textmenu_core.h` (logic, host test `shims/test/test_menu.c`): START GAME, GAME SETTINGS (the seven GAME
ASSIGNMENTS items plus factory reset), CONTROLS (pad and stick layout per player; any of six buttons can be Weak, Medium, Strong, none, or a
two- or three-button press). Choices last until power-off: the port never writes a VMU. It edits the EEPROM image and the layout
words inside the staged shim, so the game reads them as its own saved settings.

It does not use the kit's `loader/menu.c`: that one takes 16-byte records and senkosp's artwork, and a kit change needs the
senkosp gate, whose game image is not on this machine.

| Leg | What it shows |
|---|---|
| `menu1` | `MENU_SCRIPT` presses move through every screen; the final record and layout words are the predicted ones |
| `menu2` | ROUND TIME 60 and pad A = Weak chosen in the menu. In the game A confirms and attacks (unused by default), and the timer drops 2.78 per 100 frames: 99 units in 60 s. The factory 80 s gives 2.08 (`dc-confirm`) |
| `rel-menu` | The release disc boots to the menu and waits |

The other settings were checked as stored bytes, not in play. A scripted build is needed to get past the menu in the emulator, because
`FLYCAST_START_AT` counts 3D frames; `scripts/menu_leg.sh` saves the menu's screens.

## Rebuild with GCC 15.2.0 (2026-12-25)

`make cdi` with the pinned compiler, disc md5 `d858c62889261126e6d66d5d2a1871a5`.

| Leg | Result |
|---|---|
| `gcc15-rel` | Release disc boots to the menu; the screen is byte-identical to the earlier build's |
| `gcc15-menu` | The `menu2` test again: same menu record, all 75 common disc reads equal, timer at the same value at frame 3,600, no shim error. The CPU opponent moves differently |

### Full test set on the 15.2.0 build

`scripts/disc_regress.sh g15`, on `build/cdi-auto/disc.cdi`: same sources and compiler as the release disc plus `MENU_SCRIPT=WS`, which
presses Start in the menu.

| Leg | Result |
|---|---|
| `g15-vs`, 5,400 frames | Two pads, both pick Akatsuki, versus fight. Differs from `dc-vs` after 41 reads because that older leg's presses picked Mycale |
| `g15-practice`, 5,400 | Practice fight and its menu |
| `g15-stick`, 4,200 | Emulated arcade stick (`input:device1=4`): A confirms and attacks (unused on the pad's default layout), stage 1 fight. First test of the stick path |
| `g15-comp`, `g15-vga`, 900 | `FB_R_CTRL`, `FB_R_SIZE`, `SPG_CONTROL` and `SPG_LOAD` equal the table in "Video on TV cables" for each cable |
| `g15-attract`, 9,000 | Demo loop; first 101 of 122 reads equal `dc-attract`, then another demo fight, as between earlier images |
| `g15-full12`, Perfecti, 33,000 | Health-capped like the earlier runs. Beat Murakumo, ending pack `demo/per/2000`, new record; 625 reads |
| `g15-full9`, Adler, 33,000 | Same, `demo/adl/2000`; 640 reads |
| `g15-full0`, Akatsuki, 33,000 | Reached Murakumo, fight not finished when the leg ended; 606 reads |
| `g15-full0b`, Akatsuki, 36,000 | Same disc and presses, longer: beat Murakumo, ending pack `demo/aka/2000`, new record; 679 reads |

No shim error or loader halt in any leg of the set.
