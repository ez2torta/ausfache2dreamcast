# Phase 2 — Instrumented analysis: plan

Spec: `../specs/2026-12-25-phase2-instrumented-analysis-design.md`. Commands run from the
repo root; setup in `docs/kb/tooling.md` §Linux dev container. Raw legs stay in `captures/`.

## Done

- [x] Linux toolchain; Phase 1 boot reproduced
- [x] M4 semantics, `scripts/build_flat.py`, hybrid image boots
- [x] Attract leg; cart-read routine located
- [x] P1 inputs; GAME ASSIGNMENTS byte map
- [x] Roster sweep, 13 characters
- [x] Controller 2 input patch, separate build `build-linux-p2`

## Remaining

- [x] **1. Two players.** P2 input leg, versus leg, check on screenshots, record peaks.
- [x] **2. Losing.** Loss, continue screen, game over, return to attract. (Accepting the
  continue: add to task 3.)
- [x] **3. Late game.** Set difficulty 1 and one CPU round through a prepared EEPROM, then a
  long scripted leg. Record each stage reached. If mashing cannot get far, ask the operator
  to play one full run.
- [x] **4. Practice mode, and P2 joining mid-match.**
- [x] **5. Device verdicts.** `FLYCAST_HWLOG=1` on the interpreter, in a fight and in the test
  menu; list the RTC, SCIF and watchdog addresses with their PCs.
- [x] **6. Cart registers beyond attract.** The `FLYCAST_RDWATCH`/`FLYCAST_WRWATCH` pair of
  leg `p2-regs-m4`, in a fight and in the test menu.
- [x] **7. Streaming map.** `kit/scripts/parse_cartlog.py` over the accepted legs ->
  `docs/kb/cart-streaming-map.csv` and `.md`, reads mapped to AFS entries.
- [ ] **8. Close.** Update `00-status.md`, audit against the spec's gate, start the Phase 3 spec.

Tasks 1, 2 and 4 can share a batch; 5 and 6 can share a leg. No other legs while a batch runs.
