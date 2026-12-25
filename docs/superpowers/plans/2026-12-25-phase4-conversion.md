# Phase 4 — Conversion: plan

Spec: `../specs/2026-12-25-phase4-conversion-design.md`.

- [x] **1. Toolchain.** `docker/Dockerfile.kos` (sh-elf GCC 15.2.0), KOS at the kit's pin, mkdcdisc, cdi4dc.
- [x] **2. Address map.** `shims/include/shim_iface.h`; host tests for the kit's constraints.
- [x] **3. Shim, cart side.** Port `cart.c`; hooks at `boot-binary.md` §10.
- [x] **4. Shim, controllers.** Port `maple`/`jvs` glue, five boot detours, kick hook; EEPROM writes accepted.
- [x] **5. Patch table.** `scripts/build_patch_table.py`, `scripts/test_patch_table.py` (its exempt list replaces `maple_allowlist.py`).
- [x] **6. Loader without menu; CDI; first boot (M1).**
- [x] **7. Attract and stream comparison (M2).**
- [x] **8. Play: pad, stick, two ports (M3).** Emulator only: `phase4-conversion.md`, "Full test set".
- [x] **9. Pre-game menu (M4).** Port-owned text menu instead of a kit change: `phase4-conversion.md`, "Pre-game menu".
- [ ] **10. Audit; GDI if the donor is supplied (M5).**
