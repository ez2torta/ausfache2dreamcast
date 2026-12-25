# Phase 3 — Reverse engineering: plan

Spec: `../specs/2026-12-25-phase3-reverse-engineering-design.md`. Tools: `docs/kb/tooling.md` §Ghidra.

- [x] **1. Tools.** JDK 21 in the dev image, Ghidra 12.1.2, kit submodule at `v0.1.0`, `scripts/port_def.py`.
- [x] **2. Static scans.** MMIO literals, BIOS targets, entry chain; decompile the touchpoints.
- [x] **3. Memory budget.** Heap bounds from code; lowered-top legs to find the real margin.
- [x] **4. Dry run.** Patch set; register leg, attract legs with controls, two full arcade legs (`boot-binary.md` §9).
- [x] **5. Control layout.** Approved by the operator 2026-12-25; custom configuration comes later.
- [x] **6. Close.** Gate audited; one spec check failed as written and is explained (attract stream, §9). Phase 4 spec drafted.
