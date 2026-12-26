# Tooling

Every tool this project uses: exact install/reuse steps, version, usage.
The environment must be rebuildable from this file. Deep recipes that live
in `../senkosp2dreamcast/docs/kb/tooling.md` are referenced, not duplicated.

### Instrumented Flycast (reused build)

- **Binary:** `../flycast4naomi2dreamcast/build/Flycast.app/Contents/MacOS/Flycast`
  (Mach-O arm64, built 2026-10-24 19:16:05), fork HEAD `5a67c8d87`.
  Provenance: at Phase 1 start the tree was `4a7e80240` + two uncommitted
  logging-only changes (`FLYCAST_WRWATCH`, `BLOCKEDEXC`) that the binary
  includes by mtime (binary 19:16:05 is newer than `addrspace.cpp` 19:16:03
  and `sh4_interrupts.cpp` 18:17:58) and by content (`grep -a -c
  FLYCAST_WRWATCH` = 1, `grep -a -c BLOCKEDEXC` = 1 in the binary); committed locally 2026-11-02 as
  `5a67c8d87` (35 insertions, 0 deletions; no push).
- **Source of truth:** `../flycast4naomi2dreamcast`. Build recipe (submodules,
  Syphon patch, cmake flags): `../senkosp2dreamcast/docs/kb/tooling.md`
  §Decoupling (2026-09-21). Not rebuilt in Phase 1. Caveat before any
  rebuild: the fork's Syphon submodule is clean and `4a7e80240` moved the
  Syphon fix into the top-level CMake, so that recipe's step
  `git -C core/deps/Syphon apply …` may no longer apply to this tree —
  verify first.
- **Headless (always):** `FLYCAST_HEADLESS=1` — hidden SDL window, background
  app that never activates, null audio; `FLYCAST_SHOT`/`_RAWFB` and the
  cartlog still work (fork commit `a54f70116`; `INSTRUMENTATION.md`
  §9 "Seeing the screen without asking the OS: FLYCAST_SHOT"; sources `core/sdl/sdl.cpp:841-843,965-975`,
  `core/audio/audiostream.cpp:70-74`). The binary contains the knob
  (`grep -a -c FLYCAST_HEADLESS` = 1; plain `grep -c` prints nothing on this
  binary, use `-a`).
- **BIOS:** `~/Library/Application Support/Flycast/data/naomi.zip`, md5
  `9a50ea3c17d32b7ea450c9539fbc71cb`, identical to `bios/naomi.zip` (copied from
  `../senkosp2dreamcast/bios/`, verified 2026-11-02).
- **Launch line (every leg in this repo):**
  `defaults write com.flyinghead.Flycast ApplePersistenceIgnoreState -bool YES`
  once per session, then
  `FLYCAST_BIN=/Users/captainkoffski/AntigravityProjects/flycast4naomi2dreamcast/build/Flycast.app/Contents/MacOS/Flycast`
  and
  `FLYCAST_HEADLESS=1 FLYCAST_CARTLOG=<abs log> FLYCAST_SHOT=<abs png> FLYCAST_SHOT_EVERY=3600 "$FLYCAST_BIN" -config config:rend.vsync=no -config config:pvr.rend=0 <abs rom> > <abs stdout log> 2>&1 & echo $! > <pidfile>`.
  Absolute paths only. `pvr.rend=0` pins OpenGL (a leftover Vulkan setting
  segfaults this bundle — senkosp `test_vmu_save.sh`). Stop by PID, never by
  name (other projects run Flycast). Known startup flake: SH4 vmem
  `Verify Failed` in stdout within seconds → relaunch (up to 3×).
- **Screenshots:** `FLYCAST_SHOT` is rewritten every `FLYCAST_SHOT_EVERY`
  frames and on `kill -USR1 <pid>` (the reliable on-demand grab); copy before
  reading. `FLYCAST_CARTLOG` lines start with an uppercase tag;
  `ARAMHANDOFF`/`VRAMHANDOFF` mark the BIOS→game handoff, `CARTDMA`/`CARTPIO`
  the cart reads (`INSTRUMENTATION.md` §3).
- **Capture disk budget:** ~580 MB of cartlog per 10-min Naomi leg (845 MB
  for 15 min), plus a 32 MiB `<cartlog>.ram.bin` per leg (the RNDREG probe's
  one-shot RAM dump at render 1500, `INSTRUMENTATION.md` §14).

### dat-extract (../naomi2dreamcast/tools/dat-extract)

- **Purpose:** romset → flat decrypted `.dat` (`NAOMI` header) for Ghidra and
  the port build. M4 carts: assemble the chips at their `Games[]` offsets,
  then `m4dec` (whole-ROM stream cipher, 32-byte independent blocks;
  subkeys from the PIC Key blob at `0x5e0`/`0x5e4`). Flycast runs the romset
  directly and does not need the `.dat`.
- **Prereqs (verified 2026-11-02):** `/opt/homebrew/bin/7zz` (7-Zip 26.00
  arm64), clang (Apple clang 21.0.0); `m4dec` and `extract_dat` already built
  in the tool dir.
- **ROM table:** `cart2dat.py`'s `ROMS` default points at the retired
  `../cleopatra/tools/flycast-src` checkout; this repo always runs it with
  `NAOMI_ROMS=/Users/captainkoffski/AntigravityProjects/flycast4naomi2dreamcast/core/hw/naomi/naomi_roms.cpp`.
- **Invocation for this game:** §ausfache.dat below.

### Reuse pointers (not exercised in Phase 1)

- Ghidra 12.1.2: `../cleopatra/tools/ghidra_12.1.2_PUBLIC/` (senkosp symlinks it as `tools/ghidra_12.1.2_PUBLIC`); recipe `../senkosp2dreamcast/docs/kb/tooling.md` §Ghidra.
- KOS: `../senkosp2dreamcast/tools/kos` (commit `705c862957b2f…`); recipe §Decoupling.
- mkdcdisc / cdi4dc / dcload-serial: `../senkosp2dreamcast/tools/` (`mkdcdisc/`, `img4dc/cdi4dc`, `dcload-serial/`); recipes §CDI mastering, §dcload-serial.
- `parse_header.py`: `../cleopatra/scripts/parse_header.py` (Naomi header parser, offsets cross-checked vs netboot `rom.py`).

### ausfache.dat

Extracted 2026-11-02 (romset md5 `b54bd62d3c5024da23cfef211a304f61`, see `game.md` §Our dump):

```bash
mkdir -p roms && cp ../naomi2dreamcast/naomi/ausfache.zip roms/ausfache.zip
cd ../naomi2dreamcast/tools/dat-extract
NAOMI_ROMS=/Users/captainkoffski/AntigravityProjects/flycast4naomi2dreamcast/core/hw/naomi/naomi_roms.cpp python3 cart2dat.py ausfache
cd /Users/captainkoffski/AntigravityProjects/ausfache2dreamcast
cp ../naomi2dreamcast/tools/dat-extract/out/ausfache.dat ausfache.dat
python3 ../cleopatra/scripts/parse_header.py ausfache.dat
```

Tool output, verbatim:

```
OK  ausfache  M4 assembled+decrypted  134217728 bytes  hdr@0x0  title='AKATSUKI BK AUSF. ACHSE' -> /Users/captainkoffski/AntigravityProjects/naomi2dreamcast/tools/dat-extract/out/ausfache.dat
```

`ausfache.dat`: 134,217,728 bytes (2 x 0x4000000, the two flash blobs at `naomi_roms.cpp:4580-4581`), md5 `97467a0eb4d875da272743d797bcd8de`. Gitignored (`.gitignore:10 *.dat`), as is `roms/` (`.gitignore:2`).

**Correct for the boot region only** (`phase2-measurements.md` §1). For anything that
streams data, build the flat image; keep the basename `ausfache.dat`:

```bash
mkdir -p captures/flat && python3 scripts/build_flat.py roms/ausfache.zip ausfache.dat captures/flat/ausfache.dat
```

### Linux dev container (2026-12-25)

For hosts without the macOS setup (first used on ZimaOS x86_64, Docker only).
Siblings are public clones of `github.com/CaptainKoffski/*` next to this repo;
`cleopatra` is the `cfp2dreamcast` repo.

- **Image:** `docker build -t ausfache-dev docker/` (Ubuntu 24.04: gcc, clang, cmake,
  ninja, Xvfb, Mesa llvmpipe, 7zip, genisoimage, Pillow, capstone 5.0.6; a `7zz` link at
  the Homebrew path and a `dot_clean` stand-in for the kit).
- **Run anything:** `docker/run.sh [docker options --] <command>` (no network).
- **Fork submodules:** all except the macOS/Windows/Android-only ones
  (Syphon, Spout, gamesdk, oboe, libadrenotools).
- **Fork build** (`5a67c8d87`, unmodified; 3.5 min at `-j5`):
  `cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DUSE_VULKAN=OFF -DUSE_BREAKPAD=OFF -DUSE_DISCORD=OFF -DUSE_LUA=OFF`,
  then `cmake --build build-linux -j5`.
- **Legs:** `docker/run.sh --memory 1200m --cpus 3 -- scripts/linux_leg.sh <leg> <seconds> [rom] [flycast args]`.
  Private data dir per leg (fresh EEPROM), so legs can run in parallel. Watches need
  the interpreter: `-config config:Dynarec.Enabled=no`.
- **Controller 2 build:** `docker/flycast-start-at2.patch` on `5a67c8d87` adds
  `FLYCAST_START_AT2` (controller 2 presses) and `JVSREPORT2` log lines. Built into
  `build-linux-p2/`; select it with `-e FLYCAST_BIN=/w/flycast4naomi2dreamcast/build-linux-p2/flycast`.
  The same patch adds `FLYCAST_NO_SQWR=1`, which drops the `SQWR` lines (9 M in one long leg).
  Also `FLYCAST_RAMDUMPS=<prefix>:<first>:<step>:<last>` (16 MB dumps) and
  `FLYCAST_CAP=<pointer>:<offset>:<max>` (holds a health field down, or refills it with max 0; changes the game),
  and `FLYCAST_HWLOG=uniq` (each distinct PC/register pair once; interpreter; read with `scripts/hw_report.py`).
  `LONG_CAP=0c196e94:90:1,0c19630c:90:0 LONG_NAME=full scripts/long_legs.sh 27000 <slot>:1` clears NORMAL.
- **Long legs:** `scripts/make_eeprom.py <saved.eeprom> captures/easy.eeprom 20=0 21=0`, then
  `scripts/long_legs.sh <last frame> <slot>:<seed>...`. `LEG_EEPROM` starts a leg from that file.
- **Scripted play:** `scripts/press_plan.py` writes the press lists, `scripts/roster_sweep.sh` runs
  the roster, `scripts/leg_summary.py <leg>...` prints DMAs and memory peaks. Add
  `-e LEG_FRAMES=<n>` (a multiple of `FLYCAST_SHOT_EVERY`) to stop a leg at a frame.
- **BIOS:** this host's `naomi.zip` md5 is `526eda1e2a7920c92c88178789d71d84`, not the
  one recorded above; `epr-21576h.ic27` has CRC `d4895685`, as the fork's table expects.
- **Checks:** `ausfache.dat` rebuilt here has the md5 recorded above; the kit's
  `make test` scripts pass (run individually); the BIOS handoff lands on the
  same cartlog lines as the macOS leg (10951-10952).

### Ghidra (Phase 3, 2026-12-25)

- **JDK:** `openjdk-21-jdk-headless` in the dev image (reports 21.0.13.1).
- **Ghidra 12.1.2** from the NSA GitHub release, 572,803,866 bytes, sha256
  `b62e81a0390618466c019c60d8c2f796ced2509c4c1aea4a37644a77272cf99d`, unpacked at `tools/ghidra_12.1.2_PUBLIC`
  (gitignored).
- **Kit submodule:** `kit/` at `v0.1.0` (`d42e228`); after a clone run `git submodule update --init`.
- **Input:** `tools/boot.bin` = first 1,048,576 bytes of the flat image, md5 `50668738aa5d151b867d13267c4bcf19`,
  base `0x8c020000`. Project `ausfache3` in `tools/ghidra-proj`; the import takes about 2 min.
- **Run a script:** `scripts/gh.sh script Decomp.java 0x8c0283aa` (about 14 s); the kit's `scripts/ghidra/` lists the others.
- **Patch the image:** `python3 kit/scripts/apply_reloc.py captures/flat/ausfache.dat scripts/reloc_patchset.json -o captures/dryrun/ausfache.dat`.
  The output must be named `ausfache.dat`.
- **Compare streams:** `scripts/stream_diff.py <leg a> <leg b>` compares (offset, length) and prints the destination shift.

### Dreamcast toolchain (Phase 4, 2026-12-25)

- **Image:** `docker build -t ausfache-kos -f docker/Dockerfile.kos tools/kos`; run with `AUSF_IMAGE=ausfache-kos docker/run.sh`.
  Builds sh-elf GCC 15.2.0 with KOS's own `utils/kos-chain` (C and C++; Objective-C off).
- **Sources, all gitignored, at the kit's pins** (`kit/docs/kb/tooling.md` §Pins): `tools/kos` `705c8629`,
  `tools/mkdcdisc` `2b98b0d`, `tools/img4dc` `d28df15`.
- **First discs used a stand-in compiler:** GCC 14.2.0 from the image `kallistios/dc-kos-toolchain:15.1.0-dev-amd64` already on
  the host. Since the evening of 2026-12-25 `build/cdi/disc.cdi` comes from 15.2.0 (check: `phase4-conversion.md`).
- **KOS library, once per checkout:** `AUSF_IMAGE=ausfache-kos docker/run.sh bash -c '. tools/kos/environ.sh; make -C tools/kos/kernel -j5'`.
- **mkdcdisc:** `meson setup build && ninja -C build` (needs `meson`, `libisofs-dev`; both in `Dockerfile.kos`).
  **cdi4dc:** `cmake .. -DCMAKE_POLICY_VERSION_MINIMUM=3.5 && make cdi4dc` in `tools/img4dc/build`. **scramble:**
  `make -C tools/kos/utils/scramble`. `tools/kos/environ.sh` = `doc/environ.sh.sample` with `KOS_BASE=/w/ausfache2dreamcast/tools/kos`.
- **Local inputs of the build:** `bios/naomi.zip`; `tools/ram-snapshot.bin` = first 64 KB of a hand-off RAM dump (`captures/*.log.ram.bin`).
- **Build:** `AUSF_IMAGE=ausfache-kos docker/run.sh make cdi` (`SERIAL=1 TRACE=1` for messages) -> `build/cdi/disc.cdi`.
- **Menu legs:** `MENU_SCRIPT=WDARS make cdi` presses buttons in the pre-game menu by itself; never ship that disc. `scripts/menu_leg.sh`
  needs the fork patch in `docker/flycast-start-at2.patch`, which now also takes framebuffer dumps before the first 3D frame.
- **Sound and clock logging** (same fork patch): `FLYCAST_KEYLOG=1` logs every note start, `FLYCAST_TICKS=<addr>,...` main-RAM words at
  every vblank, both with emulated time; `FLYCAST_SPGLOAD=<old>:<new>` replaces a video timing the game programs.
  `FLYCAST_PCMOUT=<file>` writes the mixed sound (raw 44.1 kHz stereo).
- **Quick disassembly:** `docker/run.sh -- python3 scripts/sh4dis.py 8c0287a2-8c028804`.

## Flycast with the SH-4 caches modelled (2026-12-25)

In the fork: `cmake -S . -B build-linux-strict -G Ninja -DCMAKE_BUILD_TYPE=Release -DUSE_VULKAN=OFF -DUSE_BREAKPAD=OFF -DUSE_DISCORD=OFF -DUSE_LUA=OFF -DCMAKE_CXX_FLAGS=-DSTRICT_MODE -DCMAKE_C_FLAGS=-DSTRICT_MODE`,
then `cmake --build build-linux-strict -j4` (inside `docker/run.sh`). Run with `-config config:Dynarec.Enabled=no` (interpreter only; several times slower).
**Run every disc through it before it goes to a console.** Local debug options added to the fork (`docker/flycast-start-at2.patch`): `FLYCAST_RING=1` (last 64 instructions at the first exception),
`FLYCAST_RAMFILL=1` (main RAM starts as noise), `FLYCAST_BSCLOG=1` (bus and clock register writes, and the AICA 8 MB sound memory bit: it must never be set).
`FLYCAST_PRESS_MS` only works when `FLYCAST_SHOT_RAWFB` is also set.
