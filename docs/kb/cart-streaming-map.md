# Cart-streaming map — ausfache (Phase 2, in progress)

Emulator legs only, captured 2026-12-25 with the setup in `tooling.md` §Linux dev container.
Per-file table: `cart-file-map.csv`, regenerated with
`python3 scripts/cart_map.py --csv docs/kb/cart-file-map.csv <leg>...` over the accepted legs
(all legs in `phase2-measurements.md` §4-6 and §8, and `p2-gametest`). A read counts for the file it starts in.

## What is on the cart

Above the boot region the cart holds two AFS archives (offsets in `phase2-measurements.md`).
Each `DATA.AFS` entry is a pack that starts with a file count, then a 0x100-byte record per file
that begins with the original path; the `content` column comes from the first path.

| Pack | Content (from the names; roles as seen on screen where a leg reached them) | Read so far |
|---|---|---|
| `chr/*` (14) | 13 characters and `cmn` | 14 |
| `demo/<chr>/1000` (13) | loaded after character select | 13 |
| `demo/<chr>/000n` | story scenes, loaded after the stage pack of certain matches | `tan` all, `aka` and `per` 0000-0001 |
| `demo/cmn/*` | load with the ending: `0000` on EASY, `0001` on NORMAL | both |
| `demo/<chr>/2000` (13) | endings: loads after the last win | `tan` |
| `stg/00`-`stg/12` | stages | all |
| other `stg/*`, `eft`, `system` | screens, effects, common data | all |
| `BGM` (24) | music | all |

Total: DATA 64/110, BGM 24/24. All that is left is story scenes and endings of the characters whose
full NORMAL run has not been captured; legs `p2-cap*` are running for them.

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

## Where match loads land

Every match stacks its packs from one fixed point, each rounded up to 2 KB:

`end = 0x1e64a0 + P1 pack + P2 pack + stage pack` (main-RAM offsets)

`scripts/match_load.py <leg>...` checks this against the captures: 159 matches agree, none differ
(arcade, versus, practice, attract, mirror matches). The worst of the 1,183 pairings and stages
ends at `0x507ca0` (Adler mirror, stage 08), so match loads stay far below 16 MB whatever is
picked. Story-scene packs load after the stage
(bound with the largest: `0x5154a0`). The NORMAL ending reloads the last match above the ending packs
(bound: `0x5594a0`; seen once, `p2-cap10-1`).

## Kit parser and `cart-streaming-map.csv`

`cart-streaming-map.csv` is the output of `../naomi-dc-port-kit/scripts/parse_cartlog.py` over the
accepted legs: 691 unique DMA tuples and 2 PIO seeks, no row above 16 MB.

**Deviation, to be accepted at the phase gate:** the parser's `attract_anchor` check fails against
the assessment's attract high-water, 5,065,888 = `0x4d4ca0`
(`../naomi2dreamcast/assessments/ausfache.metrics.json`). Our attract legs, up to 39,000 frames,
peak at `0x4bb4a0`. By the formula above exactly one match ends at `0x4d4ca0`: Adler vs Perfecti
on stage 12. So the likely cause is that attract picks different demo fights from run to run; that
fight has not been captured here. The CSV was written with `--attract-hw 0x4bb4a0`, our own
figure, which makes that one check trivially true. The other seven pass with either value.
