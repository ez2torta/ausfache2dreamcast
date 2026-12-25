# Cart-streaming map — ausfache (Phase 2, in progress)

Emulator legs only, captured 2026-12-25 with the setup in `tooling.md` §Linux dev container.
Per-file table: `cart-file-map.csv`, regenerated with
`python3 scripts/cart_map.py --csv docs/kb/cart-file-map.csv <leg>...` over the accepted legs
(all legs in `phase2-measurements.md` §4-6, `p2-gametest`, the stopped `p2-long*` and
`p2-boss10-2` legs, and `p2-boss12-5` while still running). A read counts for the file it starts in.

## What is on the cart

Above the boot region the cart holds two AFS archives (offsets in `phase2-measurements.md`).
Each `DATA.AFS` entry is a pack that starts with a file count, then a 0x100-byte record per file
that begins with the original path; the `content` column comes from the first path.

| Pack | Content (from the names; roles as seen on screen where a leg reached them) | Read so far |
|---|---|---|
| `chr/*` (14) | 13 characters and `cmn` | 14 |
| `demo/<chr>/1000` (13) | loaded after character select | 13 |
| `demo/<chr>/000n`, `demo/cmn/*` | probably story scenes | none |
| `demo/<chr>/2000` (13) | probably endings | none |
| `stg/00`-`stg/12` | stages | all but 00, 01, 09, 10 |
| other `stg/*`, `eft`, `system` | screens, effects, common data | all |
| `BGM` (24) | music | all but 0, 1, 7, 8, 14, 15, 18 |

Total: DATA 50/110, BGM 17/24. The unread set is what the final stages should load, so a leg
that reaches the boss and ending is still required.

Character codes confirmed by the 1P legs: `aka` Akatsuki, `myc` Mycale, `sai` Sai, `kan` Kanae,
`fri` Fritz, `mar` Marilyn, `pow` Wei, `ano` Anonym, `sol` Elektrosoldat, `adl` Adler,
`tan` Blitztank, `bos` Murakumo, `per` Perfecti.

## Load order

1. Boot: volume headers, `system/1000`, `stg/cmn/0000`, `chr/cmn`, `eft/cmn`, `stg/logo`, `stg/title`,
   then `chr/aka`, `chr/sol`, `stg/howto`.
2. Select: BGM 3, `stg/charsel`; after the pick, `demo/<chr>/1000` with BGM 16 (arcade only).
3. Each match: `system/0100`, `stg/versus`, BGM 22 (arcade) or 23 (versus, practice), both
   `chr/*` packs, `stg/nn`, then the stage's music. A continue reloads the same set.
4. After a win: BGM 6, `stg/result`. After game over: BGM 5, `stg/rank`.

Both character packs are read again for every match, even when the player's has not changed.
Music streams into `0x0c152ec0`-`0x0c18e6c0` while the packs load, so the GD driver has to serve
interleaved requests for two files.

## Kit parser

`../naomi-dc-port-kit/scripts/parse_cartlog.py` over the accepted legs: every check passes except
`attract_anchor`. The assessment's attract high-water is 5,065,888 (`0x4d4ca0`,
`../naomi2dreamcast/assessments/ausfache.metrics.json`); `p2-control` is a shorter run and stops at
`0x4bb4a0`. The parser rightly refuses to write its CSV, so a longer attract leg is being captured.
No DMA lands above the Dreamcast's 16 MB: the highest end is `0x5074a0`.
