# Phase 4 — Conversion: plan

Spec: `../specs/2026-12-25-phase4-conversion-design.md`.

- [ ] **1. Toolchain.** `docker/Dockerfile.kos` (sh-elf GCC 15.2.0), KOS at the kit's pin, mkdcdisc, cdi4dc.
- [ ] **2. Address map.** `shims/include/shim_iface.h`; host tests for the kit's constraints.
- [ ] **3. Shim, cart side.** Port `cart.c`; hooks at `boot-binary.md` §10.
- [ ] **4. Shim, controllers.** Port `maple`/`jvs` glue, five boot detours, kick hook; EEPROM writes accepted.
- [ ] **5. Patch table.** `scripts/build_patch_table.py`, `maple_allowlist.py`, tests.
- [ ] **6. Loader without menu; CDI; first boot (M1).**
- [ ] **7. Attract and stream comparison (M2).**
- [ ] **8. Play: pad, stick, two ports (M3).**
- [ ] **9. Kit: 28-byte settings record; pre-game menu (M4).**
- [ ] **10. Audit; GDI if the donor is supplied (M5).**
