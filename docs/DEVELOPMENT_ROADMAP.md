# Development Roadmap — Chess Coach Pro

## Phase 0 — Repository Audit & Persistent Skills *(Current — Complete)*
- Full audit of C++17 native app and static GitHub Pages web edition.
- Baseline verification: `build_tests.bat` (**131/131 passed**, 0 warnings), `node --check docs/chess_app.js` passed.
- Created 8 persistent skills in `/skills/`, `AGENTS.md`, and 4 core docs in `docs/`.

## Phase 1 — Core Product Quality, Web Polish & Cross-Engine Parity *(Recommended Next Milestone)*
1. **Shared Cross-Engine Test Suite**: `tests/shared_positions.json` + `tests/test_web_engine.mjs` running Perft, FEN, SAN, and FIDE draw checks against **both** C++ and JS.
2. **Fix Web Functional Gaps Found in Audit**:
   - Populate `#topCaptured` / `#botCaptured` + material advantage badge (`+N`).
   - Implement full SAN piece disambiguation (`Nbd2`, `R1e2`) & `toFen()` in JS.
   - Implement ply-by-ply **Move History Review** (click any move or press `Left`/`Right`/`Home`/`End` to inspect board & eval).
   - Add **pointer drag-and-drop** + **dual-piece castling animation** in Canvas2D.
   - Add **browser persistence** (`localStorage` for settings & unfinished game recovery, PGN export/import).
3. **Intentional Mobile Layout & Accessibility**: Dedicated mobile viewport layout (`<= 768px`), ARIA labels, focus states, and touch-friendly tap targets.

## Phase 2 — Engine Strength, Web Worker & Pro Analysis Mode
1. Modularize `docs/` into ES modules (`engine.js`, `ai-worker.js`, `coach.js`, `ui.js`, `storage.js`).
2. Move browser AI into a **Web Worker** with cancellation, **Quiescence Search**, **Zobrist Transposition Table**, and tapered PSTs.
3. Evaluate **Stockfish WASM** (separate analysis role, keeping lightweight engine for gameplay; document GPLv3/bundle trade-offs in `TECHNICAL_DECISIONS.md`).
4. Build dedicated **Game Analysis Mode** (move-by-move review, critical moments, missed tactics/mates, level-adapted explanations).
5. Expand Web opening book from 16 lines to match C++'s 70+ ECO lines.

## Phase 3 — Chess Training Academy & Real Player Dashboard
1. Categorized tactical puzzle sets (Forks, Pins, Skewers, Discovered Attacks, Mates, Endgames) with verified FENs & attribution.
2. Daily Puzzle, streak tracking, adaptive difficulty, and post-solve explanations.
3. Interactive **Opening Explorer** & **Endgame Trainer** (K+P opposition, basic mates, rook endgames).
4. **Player Progress Dashboard** backed by real recorded games & training sessions in `IndexedDB`.

## Phase 4 — Online Multiplayer Platform
1. Finalize backend architecture (Supabase Auth/Postgres/Realtime + server-authoritative move/clock validation).
2. User registration, authentication, and persistent player profiles.
3. Public matchmaking, private invite rooms, real-time moves, synchronized clocks, reconnection handling, resign/draw offers.
4. Glicko-2 / Elo ratings per time control (`Bullet`, `Blitz`, `Rapid`, `Classical`) and fair-play telemetry.

## Phase 5 — Premium Ecosystem
- Achievements, leaderboards, tournaments, spectator mode, optional WebGL 3D board, and advanced visual/audio customization.
