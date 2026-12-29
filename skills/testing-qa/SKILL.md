---
name: testing-qa
description: Testing standards, Perft benchmarks, cross-engine parity verification, and build checks for Chess Coach Pro. Read before writing tests or claiming any feature is verified.
---

# Testing & Quality Assurance — Chess Coach Pro

## 1. Golden Rule of Verification
**Never report tests as passed unless you actually executed them after your latest edit.** Clearly distinguish between tested behavior and unverified UI/manual checks.

## 2. Current Automated Test Baseline
- **C++ Suite (`tests/test_chess.cpp`, run via `cmd /c build_tests.bat`)**: Currently **131 assertions**, covering:
  - Perft benchmarks: Startpos (`D1=20, D2=400, D3=8902`), Kiwipete (`D1=48, D2=2039`), En Passant horizontal pin (`D1=14, D2=191, D3=2812`), Underpromotions & castling (`D1=6, D2=264`).
  - FEN load/export round-trip & strict UCI validation (`e2e4q` rejected on non-promotion).
  - Underpromotions (`q`, `r`, `b`, `n`) + undo symmetry.
  - All FIDE draws: Stalemate, 50-move, Threefold Repetition, Insufficient Material (including same-color vs. opposite-color bishops).
  - SAN generation (including Knight disambiguation `Nbd2`/`Nfd2`, `O-O`, `Qxf7#`) and PGN export.
  - `SearchEngine` tactics (Mate-in-1, Back-rank mate, hanging Queen capture, 2-step PV prediction, Threat Radar, `isMoveUnsafe`, all 10 bot levels).
  - `CoachAnalyzer` ECO openings & mate-aware grading.
  - All 10 built-in puzzles in `include/Puzzles.h` (valid FEN + legal solution).
- **Web Syntax Check**: `node --check docs/chess_app.js`.
- **Zero-Warning Build Gate**: `cmd /c build.bat` must exit `0` with **0 compiler warnings** under MSVC `/W4` or GCC `-Wall -Wextra`.

## 3. Critical QA Gaps to Close in Phases 1–2
1. **Shared Cross-Engine Test Suite (Phase 1 Priority)**:
   - Create `tests/shared_positions.json` (FENs, Perft expected counts, legal move lists, draw statuses, SAN expected strings) and a Node.js runner (`tests/test_web_engine.mjs`) so **both C++ and JS engines** are tested against the exact same FIDE ground truth!
2. **Browser & Responsive Verification**:
   - Verify desktop (`1280x800`), tablet (`768x1024`), and mobile (`390x844`) viewports in Chrome DevTools / automated browser checks with zero console errors.
3. **Persistence & Recovery Tests**:
   - Verify saving/restoring unfinished games, corrupted `localStorage` fallback safety, and PGN import/export round-trip.
4. **Performance Benchmarks**:
   - Measure C++ nodes/sec and depth-5 latency; measure Web Worker search latency and confirm main-thread frame times remain `< 16.6ms` during AI search.
5. **Multiplayer Security Tests (Phase 4)**:
   - Test illegal move rejection, wrong-turn rejection, duplicate-ply idempotency, clock flagging, and mid-game disconnect/reconnect recovery.
