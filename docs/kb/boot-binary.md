# Boot program map — ausfache (Phase 3)

The main program: cart offset 0 → RAM `0x8c020000`, `0x100000` bytes, entry `0x8c021000`
(`game.md` §Parsed .dat header). Static evidence is Ghidra 12.1.2 output from `tools/boot.bin` (md5
`50668738aa5d151b867d13267c4bcf19`); reproduce with `scripts/gh.sh script <name> <address>` (`tooling.md`
§Ghidra). Dynamic evidence is emulator legs only. Main-RAM offsets below 16 MB are written as `0x0c...`.

The SDK is the one senkosp was built on: several library functions sit at the same addresses
(`FUN_8c02532a`, `FUN_8c026b30`), so senkosp's `docs/kb/boot-binary.md` is a useful companion. Addresses above about
`0x8c027000` differ.

## Answers

| # | Target | Answer | Phase 4 action |
|---|---|---|---|
| 1 | Entry, stacks | entry `0x8c021000`; SP `0xac00f400`; second stack in BSS near `0x8c110434` | none; keep the shim out of `0x0c00e000`-`0x0c010000` |
| 2 | Cart read | `FUN_8c0283aa`, kick in `FUN_8c028898` | hook; request already holds FAD, count, destination |
| 3 | Controllers, EEPROM | one Maple path, `FUN_8c02532a`; the game writes its EEPROM itself (sub `0x0b`) | serve sub `0x33`, `0x15`, `0x17`, `0x01`/`0x03`, `0x0b` |
| 4 | BIOS dependencies | two ROM reads, interrupt vector code at `0x0c000600`, restart jumps into the BIOS | loader places the slices; own the restart |
| 5 | RTC, SCIF, WDT | RTC read only; SCIF only in the crash console and one init write; WDT untouched | none |
| 6 | Backup SRAM | 11 literals, two CRC-checked copies | redirect to RAM (`scripts/reloc_patchset.json`) |
| 7 | Memory | heap `0x0c19e8c0`-`0x0d000000`, 287 KB never used | lower the top by 128 KB |
| 8 | Register literals | 13 cart + 19 G1 + 20 Maple | repoint to the shim's mirrors |

## 1. Entry and stacks

`0x8c021000` calls `0x8c0210c4` through P2, masks interrupts, loads r15 from the pool word
`0x8c021038` = `0xac00f400`, calls `0x8c0210b8`, then fills memory at `0xac00fc00` (`FUN_8c067264`).
`CARTDMAPC` stack pointers over the character legs form two groups: `0x8c00eef0`-`0x8c00ef24` (boot stack) and
`0x8c110434` (a task stack in BSS).

## 2. Cart read

`FUN_8c0283aa(request, device)`, body `0x8c0283aa`-`0x8c0284a1`:

- `request[0]` = GD-ROM FAD, `request[1]` = sector count, `request[2]` = destination.
- `device+0x84` = sector size, `device+0x58` = `0xa05f7000` (pool `0x8c027f2c`).
- It writes G1 `0x4b8`, `0x404` (destination), `0x408` (length), `0x40c`, then ROM_OFFSETH and the DMA offset
  `(FAD - 45150) * sector_size + 0x800000`, and calls `FUN_8c028898`.
- `FUN_8c028898` sets SB_GDEN and SB_GDST, polls through `FUN_8c0287a2` (which yields to other tasks between polls,
  `FUN_8c06296c`) and returns 0, or 0xb after an abort.
- Errors go to `device+0x10`/`+0x14`: 2/0x3a when the drive state is 6 or 7, 5/0x21 for a FAD past the request.

Every game `CARTDMA` seen came from this kick: `8c028898` with the dynarec (block address), `8c0288b8` with
the interpreter (the store itself). **Patch boundary:** the
call to `FUN_8c028898` at `0x8c02847c`, or its whole body. At that point the registers hold the full request,
which is how the kit's `cart.c` expects to find it (via the G1 mirror).

## 3. Controllers and EEPROM

`FUN_8c02532a` starts the Maple DMA for everything the game does over Maple (`MAPLEPC pc=8c02543a`, base from
`FUN_8c026b30`):

| Sub-command | Seen from game code | Purpose |
|---|---|---|
| `0x33` | every frame (3378 in `p2-char0`) | input poll |
| `0x15`, `0x17`, `0x13`, `0x21`, `0x31` | start-up | I/O board setup |
| `0x0b` | 16 per boot | **EEPROM write** |

Correction to an expectation from senkosp: there, all `0x0b` writes were the BIOS's. Here the game writes 128 bytes
(16 blocks of 8) itself at start-up, in ordinary play legs as well. The shim must accept them and
return success; it must not turn them into a VMU write.

A second Maple driver at `FUN_8c064096`/`FUN_8c0643fc` has its own literals and runs at start-up
(`p2-hw-fight`: `8c0641ba`, `8c06447c`).

## 4. BIOS dependencies

- **`FUN_8c063a88`**: if eight words at `0xa0060000` match `(w & 0x0fff0000) == 0x0c010000`, copies 0x1c00 words to
  `0xac018000`; the pointer at `0x8c0fbd6c` is set in any case. Same routine as senkosp's `FUN_8c065ff0`, whose copy
  is executed later. The loader must place the 28 KB.
- **`FUN_8c064b1c`**: compares 0x70 bytes at `0xa01ffd00` with a masked string; on a mismatch the flag stays 0 and
  `FUN_8c0651d2` derives the value from the DIP switches. No action needed.
- **Interrupt vector code**: `PCSAMPLE pc=0c000600`. As in senkosp, the loader must place the kernel slice
  there. **Measured:** in all 95 hand-off RAM dumps `0x0c001000`-`0x0c003800` equals the BIOS (`epr-21576h`) from ROM offset
  `0x800`, `0x0c000800`-`0x0c001000` is zero, and `0x0c018000`-`0x0c01f000` equals ROM `0x60000`: senkosp's slices, unchanged.
  Bytes `0x600`-`0x800` have no ROM source and come in two variants (87 and 8 legs); take them from an
  ordinary leg's dump.
- **Restart**: `FUN_8c0658b0` copies a stub to `0xadfff000` and jumps to `0x8dfff000`; called from `FUN_8c02bb80`. On a
  Dreamcast `0x0dfff000` mirrors to `0x0cfff000`, inside isoldr's region. Phase 4 must replace it with its own
  return to the loader. The crash screen (`FUN_8c02d5c0`) also holds BIOS addresses.
- The other values reported by `ScanBiosTargets.java` are bit masks (`0x80000001`, `0x80000200`, ...) and one
  computed-jump artifact at `0x8c08d7aa`. No other call into BIOS ROM was found; a target computed at run time could
  escape this scan.

## 5. RTC, SCIF, watchdog

- RTC: read by `FUN_8c06571a` (a clock tick) and by the generic copier `FUN_8c02b5b0`. Same address on a Dreamcast.
- SCIF: `FUN_8c02cf0c` writes SCSPTR2 once with the interrupt priorities; `FUN_8c02d334` and `FUN_8c02d49e` are a
  serial console called only from the exception handler `FUN_8c02cf74`.
- Watchdog: the `0xffc000xx` literals in `FUN_8c02d334` and `FUN_8c02d4d8` are STBCR (`0xffc00004`), a clock-gate
  register, in the same console. The others are floats (`0xbfc00000` = -1.5). None ran in `p2-hw-*`.

## 6. Backup SRAM

| Offset | Content | Code |
|---|---|---|
| `+0x000`, `+0x004` | session stamp | `FUN_8c0652d4`, `FUN_8c06573e` |
| `+0x008`, `+0x100` | two copies of the bookkeeping block, each with a CRC | `FUN_8c0632bc` checks, `FUN_8c063228` copies, `FUN_8c0631a8` resets |
| `+0x1f8`, `+0x208` | two headers for the game's own data | `FUN_8c0633cc` |
| `+0x218`, `+0xe78` | two copies of the game's data (0xc60 bytes) | `FUN_8c06342a`, `FUN_8c063448` |

If both CRCs fail, the code writes defaults, so an all-zero twin is a valid first boot (the legs start that
way). The twin is at `0x0cfee000`, 8 KB, addressed through P2 like the original. **Its content is lost at power-off:**
rankings and bookkeeping do not persist, because the port never writes a VMU (playbook, phase 6).

## 7. Memory

`FUN_8c06a90c` creates the heap from `*(u32*)0x8c0bf9a8` = `0x8c19e8c0` to the literal at `0x8c06a9c0` =
`0x8d000000`. The game allocates downwards from the top: with the top lowered by 128 KB and 256 KB every
load moved down by exactly that much.

| Heap top | Lowest load | Result |
|---|---|---|
| `0x8d000000` | `0x0c1e64a0` | original |
| `0x8cfe0000` (-128 KB) | `0x0c1c64a0` | dry run, below |
| `0x8cfc0000` (-256 KB) | `0x0c1a64a0` | reaches frame 1200 |
| -512 KB, -768 KB, -1 MB, -2 MB, -4 MB | - | hangs during start-up |

So `0x0c1e64a0 - 0x0c19e8c0` = 293,856 bytes (287 KB) is free, and the plan uses 128 KB of it:

| Range | Use |
|---|---|
| `0x0c010000`-`0x0c018000` | shim (kit default) |
| `0x0c018000`-`0x0c01f000` | BIOS blob |
| `0x0c020000`-`0x0c19e8c0` | program, BSS |
| `0x0c19e8c0`-`0x0cfe0000` | heap; about 159 KB still free, room for the kit's 64 KB prefetch ring |
| `0x0cfe0000`-`0x0cfee000` | reserved for the shim (56 KB) |
| `0x0cfee000`-`0x0cff0000` | backup SRAM twin |
| `0x0cff0000`-`0x0d000000` | DreamShell isoldr |

## 8. Register literals

52 words in the boot program (4-byte aligned, P1/P2 form). The scan gives a 53rd, `0x8c06e5ec`, which is code
(`add #8,r0` / `bra`) and must not be patched:

| Block | Addresses |
|---|---|
| Cart `0x5f70xx` (13) | `8c027f2c 8c063d0c 8c063d14 8c063ec4 8c063ec8 8c063ed4 8c063fcc 8c063fd4 8c063fd8 8c063fdc 8c063fe8 8c064520 8c065598` |
| G1 `0x5f74xx` (19) | `8c063d04 8c063e00 8c063e04 8c063e08 8c063e0c 8c063e10 8c063ebc 8c063fc8 8c063fec 8c063ff0 8c063ff4 8c065408 8c065574 8c0656dc 8c0658ac 8c0c1258 8c0c1320 8c0c1324 8c0c1328` |
| Maple `0x5f6cxx` (20) | `8c026b58 8c0640e4 8c064224 8c0642c4 8c0643f0 8c064558 8c064560 8c064568 8c06456c 8c064570 8c064574 8c0c10d0 8c0c10d8 8c0c10e0 8c0c10e8 8c0c10f0 8c0c10f8 8c0c1250 8c0c1318 8c0c131c` |

Whether each is code-referenced or data is for Phase 4's classification (`maple_allowlist.py`). The table at
`0x8c0c10d0`-`0x8c0c1328` is the register-initialisation list walked by `FUN_8c02cf0c`. The BIOS blob and kernel
slice carry more, outside this program.

## 9. Dry run on the Naomi profile

`scripts/reloc_patchset.json` (12 words: heap top, 11 SRAM literals) applied to the flat image.

- **Register leg** (`p3-dry-hw`, interpreter, 4,200 frames of scripted arcade play): 0 game accesses to `0x0020xxxx`; the unpatched
  `p2-hw-fight` logs 2,315 such lines. The twin is in use: the highest non-zero byte in main RAM is `0x0cfefacd`, inside
  the second game-data copy (`+0xe78`, `0xc60` bytes), and nothing is above it.
- **Full arcade legs** (`p3-dry-full12` Perfecti, `p3-dry-full9` Adler, 23,400 frames): both beat the final boss, loaded their
  ending and went on (Adler into the ranking and a new game). Highest load end `0x0c4e74a0`; VRAM `0x792800`,
  ARAM within 2 MB. Both used the health cap, like the Phase 2 legs.
- **Attract** (`p3-dry-attract`, 15,000 frames): runs without faults, but **is not read-for-read identical**, so that spec check
  failed as written. The first 101 reads match; then attract picks another demo fight. It is the patches, not chance:
  two unpatched legs agree with each other (108 of 108) and two patched legs agree (112 of 112). Applied separately
  (`p3-split-heap`, `p3-split-sram`, 9,000 frames), the heap patch alone matches the unpatched leg (116 of 116) and the
  SRAM patch alone gives the other fight. So the memory plan changes nothing visible, and moving the SRAM changes
  which demo fight is drawn. The likely reason is that the twin starts without what the BIOS keeps in the real SRAM;
  not proven. Accepted as harmless: only the choice of demo fight was seen to change.
- `stream_diff.py` can only judge whole legs in attract. Scripted arcade legs are not repeatable: two unpatched
  runs with the same slot and seed (`p2-end12-1`, `p2-full12-1`) already differ after 55 reads.

## 10. Hook points for the shim

Found by matching senkosp's hook sites (its `cart.c`, `mtramp.S`, `build_patch_table.py`) against this program;
listing with `scripts/sh4dis.py`.

| Hook | senkosp | Here | Match |
|---|---|---|---|
| Cart wait, `(flag, device)` | `8c027e5e` | `8c0287a2` | same device fields `+0x58`, `+0x5c`, `+0x60`, `+0x70` |
| Cart settle, `(device)` | `8c027e34` | `8c028778` | clears `+0x7c`, spins on GDST |
| Boot cart DMA `(offset, dest, length, async)` | `8c066440` | `8c063ed8` | same prologue and mask |
| Boot PIO read `(offset, dest, length)` | `8c0663e6` | `8c063e7e` | same loop |
| Cart base word | `8c1bf18c` | `8c0fbacc` | pools `8c063ec0`, `8c063fd0` |
| Maple kick function pointer | `8c0254c0` | `8c0254c0`, holds `8c02aac2` | same slot |
| Boot Maple windows a, b, c, d, e | five | `8c0641bc 8c0642a6 8c064338 8c0643bc 8c0644f4` | byte-identical windows, in address order |
| Restart jump target | `8c067e4c` | `8c0658e4` | `0x8dfff000` |

With wait and settle replaced, the kick at `8c028898` runs unmodified on the register mirror. This table is static
evidence; nothing has run on it yet. The video hooks came later: `phase4-conversion.md`, "Video on TV cables".
