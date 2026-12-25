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

## 5. Roster sweep (1P arcade, stage 1)

All 13 characters fought, plus the `?` slot (random; it gave Blitztank). Scripted legs
(`scripts/roster_sweep.sh`), figures from `scripts/leg_summary.py`, each checked on a
screenshot. Slots 0-3 and 5 are the 110 s legs `p2-char0/2/3`, `p2-try1/5`; the rest ran to
frame 3720 (`p2-roster<slot>`). The other `p2-char*` legs never reached a fight: do not use them.

| Slot | Character | DMAs | Highest DMA end | Main-RAM high |
|---|---|---|---|---|
| 0 | Akatsuki | 61 | `0x48d4a0` | `0xf93f80` |
| 1 | Mycale | 61 | `0x4c14a0` | `0xf96820` |
| 2 | Sai | 60 | `0x47dca0` | `0xf96f60` |
| 3 | Kanae | 60 | `0x45c4a0` | `0xf97f80` |
| 4 | Fritz | 62 | `0x4504a0` | `0xf95700` |
| 5 | Marilyn | 59 | `0x4614a0` | `0xf95460` |
| 6 | Wei | 63 | `0x488ca0` | `0xf97be0` |
| 7 | Anonym | 62 | `0x43f4a0` | `0xf947e0` |
| 8 | Elektrosoldat | 63 | `0x489ca0` | `0xf92fa0` |
| 9 | Adler | 63 | `0x4deca0` | `0xf977e0` |
| 10 | Blitztank | 62 | `0x44dca0` | `0xf94e20` |
| 11 | Murakumo | 62 | `0x4794a0` | `0xf9b360` |
| 12 | Perfecti | 63 | `0x4ca4a0` | `0xfa4120` |
| 13 | `?` (Blitztank) | 62 | `0x44dca0` | `0xf99b00` |

- Every leg: one DMA site (`8c028898`), 2048-aligned sources and lengths, `SERIALPOKE` 0.
- Worst main-RAM high `0xfa4120`: 376,544 B under 16 MiB. The kit's isoldr carve is 64 KB,
  but the peak is a high-water of *content*; for what sits up there see §7.
- VRAM high `0x786e80`, ARAM high `0x1ffff0`: under the caps in every leg.

## 6. Versus, loss, practice and mid-match join

| Leg | Scene | DMAs | Highest DMA end | Main-RAM high | VRAM high |
|---|---|---|---|---|---|
| `p2-vs` | Akatsuki mirror match, to frame 5400 | 78 | `0x4594a0` | `0xf93c40` | `0x776680` |
| `p2-vs-heavy` | Murakumo vs Perfecti, to frame 4200 | 63 | `0x46f4a0` | `0xf9adc0` | `0x776680` |
| `p2-lose` | 1P loses two rounds, CONTINUE countdown, GAME OVER, ranking; to frame 9600 | 139 | `0x48d4a0` | `0xf9bb80` | `0x786e80` |
| `p2-practice` | Practice mode, Akatsuki, to frame 5400 | 79 | `0x4694a0` | `0xf939c0` | `0x786e80` |
| `p2-join` | P2 joins during a 1P match, new character select, versus; to frame 6000 | 104 | `0x4944a0` | `0xf9ce00` | `0x786e80` |

One DMA site, aligned reads, `SERIALPOKE` 0, ARAM high `0x1ffff0`, as before. The 1P
Perfecti leg (`0xfa4120`) is still the worst main-RAM peak.

## 7. Top of main RAM

From the disassembly of the boot blob and the `SQWR` lines of legs `p2-roster12` and `p2-vs`:

- **The heap ends at the 16 MiB line.** The init code at `0x8c06a92e` loads a start pointer from
  `*(u32*)0x8c0bf9a8`, rounds it up to 32, and calls `0x8c02db14` with `(start, 0x8d000000 - start)`.
  The top is one literal, at `0x8c06a9c0`. (The other `0x8d000000`, at `0x8c02ec2c`, is in an
  address translator for the `0xe1000000` range.)
- **The main-RAM peak is one buffer.** Store-queue writes start at `0x0cf80000` (16 MiB - 512 KB)
  and run up without a break in either leg's range to `0x0cfa4120` and `0x0cf93c40`: exactly the
  main-RAM high of each leg. It grows with what is on screen; probably the display-list
  staging buffer. `0x0cf80000` is not a literal in the blob, so it is probably allocated.
- **isoldr carve lead (Phase 3):** lowering the literal at `0x8c06a9c0` to `0x8cff0000` would give up
  the top 64 KB, the carve senkosp uses. Not tested; free heap is not measured.

## 8. Long arcade legs

Seeded mashing, difficulty 1, one CPU round. DMAs aligned, one DMA site, `SERIALPOKE` 0 and ARAM
high `0x1ffff0` in all of them.

| Leg | Reached | DMAs | Highest DMA end | Main-RAM high | VRAM high |
|---|---|---|---|---|---|
| `p2-long9-1` (stopped by us) | Adler, NORMAL, stage 2 | 232 | `0x5074a0` | `0xf97220` | `0x786e80` |
| `p2-long10-2` (stopped by us) | Blitztank, NORMAL, stage 3 | 216 | `0x4764a0` | `0xf99b00` | `0x786e80` |
| `p2-long12-3` (stopped by us) | Perfecti, NORMAL | 203 | `0x4f2ca0` | `0xfa4120` | `0x792800` |
| `p2-boss10-2` (stopped by us) | Blitztank, NORMAL, stage 5, game over | 445 | `0x4764a0` | `0xf99e40` | `0x786e80` |
| `p2-boss12-5` | Perfecti, NORMAL, stage 6, game over; to frame 45000 | 747 | `0x4f2ca0` | `0xfa54c0` | `0x792800` |
| `p2-easy10-2` (stopped by us) | Blitztank, ARCADE EASY cleared: five stages, ending pack loaded (skipped by our Start presses) | 548 | `0x4e9ca0` | `0xf99b00` | `0x786e80` |
| `p2-attract` | Attract to frame 39000 | 481 | `0x4bb4a0` | `0xf9745c` | `0x786e80` |

| `p2-normal10-2`, `p2-normal10-7` | Blitztank, NORMAL, stuck on stage 5 (Kanae) with unlimited continues; to frame 60000 | 999, 999 | `0x4764a0` | `0xf99b00` | `0x786e80` |
| `p2-normal12-5` | Perfecti, NORMAL, stuck on Kanae; to frame 60000 | 967 | `0x4f2ca0` | `0xfa54c0` | `0x792800` |
| `p2-cap10-1` (aided) | Blitztank, NORMAL cleared: final stage, ending, new record | 450 | `0x4764a0` | `0xf99e40` | `0x786e80` |
| `p2-cap12-1` (aided) | Perfecti, NORMAL, kept losing stage 8; to frame 24000 | 585 | `0x4f2ca0` | `0xfa3be0` | `0x792800` |
| `p2-cap0-1` (aided) | Akatsuki, NORMAL, kept losing stage 9; to frame 24000 | 503 | `0x4b5ca0` | `0xfa9b00` | `0x786e80` |
| `p2-end*-1` (12 legs, aided + P1 refilled) | every character but Blitztank, NORMAL, to frame 18000: stage 9 or final | 375-408 | `0x5074a0` | `0xfb14e0` | `0x79b800` |
| `p2-full*-1` (12 legs, aided + P1 refilled) | the same to frame 23400: all but Wei cleared NORMAL (ending pack read) | 451-526 | `0x5074a0` | `0xfaade0` | `0x79b800` |
| `p2-full6-2` (aided + P1 refilled) | Wei cleared NORMAL; to frame 27000 | 593 | `0x5034a0` | `0xfa5300` | `0x797c00` |

**Aided legs.** Random presses do not beat stage 5 on NORMAL, so these legs hold the CPU fighter at
1 health (`FLYCAST_CAP`, `docker/flycast-start-at2.patch`). The `p2-end*` and `p2-full*` legs also refill
P1 every frame. They prove what the late game loads and
shows, not how it plays; fights are shorter than real ones, so their peaks are lower bounds.
Fighter structures: `*(u32*)0x0c19630c` (P1) and `*(u32*)0x0c196e94` (P2); health at `+0x90`, its full
value at `+0x94` (14400 for the four characters dumped: Blitztank, Akatsuki, Perfecti, Marilyn).

**NORMAL route.** Six or seven matches in a character-dependent order, then Elektrosoldat (`stg/06`) and
Adler (`stg/11`), Mycale (`stg/00`) and Perfecti (`stg/12`), Blitztank (`stg/09`), and FINAL STAGE: Murakumo
on `stg/10`. Characters skip their own match (Blitztank skips
`stg/09`, Adler `stg/11`; Mycale and Perfecti skip the whole Mycale/Perfecti pair), except Elektrosoldat, who
fights a mirror match. Murakumo ends on Mycale (`stg/00`) and Perfecti (`stg/12`) instead, after Blitztank. Stage numbers
on screen: for Fritz, Mycale and Perfecti are both STAGE 8, Blitztank STAGE 9. After the last win come the
ending pack, the "完" card, GAME OVER and the new-record screen. Losing to Perfecti sends the player back to
Mycale (`p2-cap0-1`).

New worst peaks: main RAM `0xfb14e0` (Perfecti, `p2-end12-1`, about 315 KB under 16 MiB), VRAM
`0x79b800` (Marilyn, 402 KB under 8 MB). `p2-boss10-2` and `p2-boss12-5` also show continues being accepted.

## 9. Devices and registers the game touches

Legs `p2-hw-fight` (attract, select, a match and the next loading screen) and `p2-hw-test` (system menu,
GAME TEST MODE, GAME ASSIGNMENTS), interpreter, `FLYCAST_HWLOG=uniq`: every distinct (PC, register) pair
outside RAM, VRAM and sound RAM. Report: `python3 scripts/hw_report.py <leg>...`. The game runs at
`0x8c...`/`0xac...` and the BIOS at `0x0c...`, which is how the two are told apart. Read values in these lines are
not reliable (the log prints 0); addresses and PCs are.

| Device | Verdict | Evidence |
|---|---|---|
| Watchdog | not used by the game | no access to `0xffc000xx` |
| SH4 RTC | not used | no access to `0xffc800xx` |
| AICA RTC | read only | `0xa0710000`/`04` at `8c02b6ca` and `8c06571c`/`8c065724`; same device and address on a Dreamcast |
| SCIF | no serial traffic | one write, `0xffe80020` at `8c02cf2a`, next to the interrupt-priority writes `8c02cf12`-`24`; `SERIALPOKE` 0 in every leg |
| Cart registers | written, never read | `0x5f7000` (ROM offset), `0x5f700c`/`7010` (DMA offset). No read of `0x5f7034` or of ROM_OFFSETH: the game does not probe for an M4 cart in play or in the test menu |
| G1 DMA | the cart-read routine | `0x5f7404`-`7418` from `8c028428`-`8c0288b6` |
| BIOS ROM | **data reads** | 28 KB at `0xa0060000` (`8c063a98`, `8c063ab0`) and 0x70 bytes at `0xa01ffd00` (`8c064b3e`) |
| Backup SRAM | **read and written** | `0xa0200000`-`0xa0201ad4`, PCs `8c063108`-`8c06345c`, `8c065172`-`8c06573c`; two copies of a 0xc60-byte block at `+0x218` and `+0xe78` |

The test program loaded from cart `0x400000` is a second binary at the same RAM address, with its own copies of
these routines (for example `8c062cac`, `8c06363c`, `8c0646e2`).

**Phase 3 consequences.** On a Dreamcast, `0x00000000` holds a different boot ROM and `0x00200000` is flash, not
SRAM (fork `core/hw/holly/sb_mem.cpp`, area 0 map).

- The two BIOS reads are the ones senkosp met: the 28 KB blob is copied to `0x0c018000` and *executed*,
  and the 0x70 bytes are a boot-ROM identity check (`../senkosp2dreamcast/docs/kb/boot-binary.md`). The kit's
  README describes the loader's slices for both.
- The backup-SRAM writes must be redirected to RAM before the first hardware boot. They cannot be left to
  hit the console's flash.

## Still open

- See the coverage table in `../superpowers/specs/2026-12-25-phase2-instrumented-analysis-design.md`.
