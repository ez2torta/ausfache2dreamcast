# Phase 3 — Reverse engineering: plan

Spec: `../specs/2026-12-25-phase3-reverse-engineering-design.md`. Tools: `docs/kb/tooling.md` §Ghidra.

- [x] **1. Tools.** JDK 21 in the dev image, Ghidra 12.1.2, kit submodule at `v0.1.0`, `scripts/port_def.py`.
- [x] **2. Static scans.** MMIO literals, BIOS targets, entry chain; decompile the touchpoints.
- [x] **3. Memory budget.** Heap bounds from code; lowered-top legs to find the real margin.
- [ ] **4. Dry run.** Patch set; register leg, attract leg, two full arcade legs.
- [ ] **5. Control layout.** Propose; the operator decides.
- [ ] **6. Close.** Audit against the gate, then the Phase 4 spec.
