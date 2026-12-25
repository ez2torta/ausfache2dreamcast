# Input map — ausfache (Phase 2, measured)

Leg `p2-input`, 2026-12-25: scripted presses (`FLYCAST_START_AT`), 60 frames apart, held
10 frames. Source: `JVSREPORT`, the P1 JVS digital word. Baseline `0000`; every press
changed exactly one bit.

| Control | JVS bit |
|---|---|
| Weak (A) | `0x0200` |
| Medium (B) | `0x0100` |
| Strong (C) | `0x0080` |
| Up / Down | `0x2000` / `0x1000` |
| Left / Right | `0x0800` / `0x0400` |
| Start | `0x8000` |
| Service | `0x4000` |
| Coin, Test | outside this 16-bit word (fork `maple_devs.h`: bits 19 and 18) |

- The button names come from the fork's descriptor (`naomi_roms_input.h:195`).
- Test works: leg `p2-gametest` opened the system menu with it.
- The emulator also reports buttons 4-6 (`0x0040`, `0x0020`, `0x0010`); the cabinet has
  only three. Whether the game reads them is not checked.
- P2 (leg `p2-inputs2`, `JVSREPORT2`): A, B, C, the four directions, Service and Start give the
  same bits in the P2 word.

## Test menu

GAME TEST MODE holds INPUT TEST, GAME ASSIGNMENTS, BACKUP DATA CLEAR, EXIT (leg
`p2-gametest`). GAME ASSIGNMENTS is what the pre-game menu must expose; its items are
in the next section. It runs the second boot blob (cart `0x400000`).

## GAME ASSIGNMENTS and the EEPROM game record

Measured 2026-12-25 with scripted presses (`scripts/press_plan.py assign`), the EEPROM
copied on every save. Leg `p2-assign-flips`: one item changed and saved at a time; each
changed one record byte. Leg `p2-assign-values`: every value of the first five items
shown, then one save that confirmed bytes 20-24.

| Item | Record byte | Values (byte = label) | Default |
|---|---|---|---|
| GAME DIFFICULTY | 20 | 0-4 = 1-5 | 2 (3) |
| CPU ROUND | 21 | 0-4 = 1-5 | 1 (2) |
| VS ROUND | 22 | 0-4 = 1-5 | 1 (2) |
| ROUND TIME | 23 | 0 = 60, 1 = 70, 2 = 80, 3 = 90, 4 = 99 | 2 (80) |
| PRACTICE MODE TIME | 24 | 0 = 180, 1 = 300, 2 = 420, 3 = 600 | 1 (300) |
| VS CHARACTER CHANGE | 16, bit 1 | 0 = OFF, 1 = ON | OFF |
| EVENT MODE | 16, bit 0 | 0 = OFF, 1 = ON | OFF |

The byte order is not the menu order. Byte = position in the list; the saves directly
confirmed difficulty 0/2/3, CPU and VS ROUND 1/2, time 2/3, practice 0/1/2; the rest is
inferred from the display order.

Record layout (EEPROM, 128 bytes):

- Header at `0x24`, repeated at `0x28`: CRC (LE), then the length `0x1c` (28) twice.
  senkosp's record is 16 bytes.
- Record at `0x2c`, second copy at `0x48`. The kit's `crc16` over the 28 bytes matches the
  header on the default record (`0x913c`) and on both modified ones (`0x63cc`, `0x130c`).
- Bytes 0-3 `80 c9 63 04`; 4-14 `akabkacdata`; 15-19 zero except the flags in 16; 20-24 settings;
  25-27 zero.

Kit gap for Phase 4 (kit `d42e228`): the 16-byte record is hardcoded in
`loader/naomi_crc.c:23-30` (`naomi_build_game_area`), `scripts/gen_mie_blobs.py:141,161` and
`scripts/eeprom_game_diff.py`. The kit needs a per-port record length.

## Dreamcast layout (approved by the operator 2026-12-25)

Rules from the playbook (Definition of done §3): the shim tells pad from stick by capability bits; sticks have one
fixed layout; no gameplay function sits only on a trigger or the analog stick.

| Game | Pad "1" (default) | Pad "2" | Arcade stick |
|---|---|---|---|
| Weak | X | A | X, and A |
| Medium | Y | B | Y, and B |
| Strong | B | X | Z, and C |
| unused | A | Y | - |
| Directions | D-pad, analog stick | same | lever |
| Start | Start | Start | Start |

- The two stick rows carry the same three buttons, so either row works.
- L and R stay free: only three game buttons exist.
- Coin and Test are not mapped: the port runs in free play, and settings are in the pre-game menu. Service is not mapped either.
- **Later:** a custom button configuration, requested by the operator the same day; not part of the first playable build.
