# Project Architecture — Chess Coach Pro

> Reflects actual repository state at commit `6321480` (Phase 0 baseline).

## 1. High-Level Overview
Chess Coach Pro is a **dual-edition** chess application living in a single repository:

1. **Native Windows Desktop Edition (C++17)**
   - **GUI Binary (`chess_coach_2d.exe`)**: Win32 API + GDI+ double-buffered 2D/3D-styled desktop app with WinMM procedural audio (`src/main_gui.cpp`, `src/chess_motion_gfx.h`).
   - **CLI Binary (`chess_coach.exe`)**: ANSI terminal chess & coaching interface (`src/main.cpp`).
   - **Shared C++ Core**: `ChessEngine`, `SearchEngine`, `CoachAnalyzer`, `UciClient`, `Puzzles`.
2. **Playable Web Edition (Static HTML/CSS/JS in `docs/`)**
   - Deployed directly to **GitHub Pages** (`https://anasshlaibi.github.io/chess/`) from `main:/docs` with zero build step.
   - Files: `docs/index.html`, `docs/styles.css`, `docs/chess_app.js`.

---

## 2. Native C++17 Architecture

```mermaid
flowchart LR
    GUI["src/main_gui.cpp (Win32 UI Thread)"] --> GFX["src/chess_motion_gfx.h (GDI+ / SoundFx)"]
    GUI --> CE["ChessEngine (Rules, FEN, Zobrist, SAN, PGN)"]
    GUI --> PZ["include/Puzzles.h (10 Puzzles)"]
    GUI -- "EngineJob queue" --> WL["workerLoop (Background Thread)"]
    WL --> UCI["UciClient (stockfish.exe pipes)"]
    WL --> SE["SearchEngine (Alpha-Beta, QSearch, TT)"]
    WL -- "PostMessageW(WM_APP_ENGINE_DONE)" --> GUI
    GUI --> CA["CoachAnalyzer (Win%, 9 Grades, 70+ ECO)"]
    CLI["src/main.cpp"] --> CE
    CLI --> SE
    CLI --> UCI
    CLI --> CA
```

### Key Threading & Rendering Design (`main_gui.cpp`)
- **Zero-Flicker Pipeline**: Main window uses `WS_CLIPCHILDREN`; `paintScene()` renders into a persistent cached `HBITMAP` backbuffer (`ensureBackbuffer`); owner-drawn buttons (`WM_DRAWITEM`) are individually double-buffered.
- **Async Worker Isolation**: All engine evaluations, bot moves, and 2-step predictions execute on `g_workerThread`. Stale jobs after `Undo` or `New Game` are discarded via an atomic generation counter (`g_gameGen`).
- **Humanized Bot Pacing**: Bot results are held until a natural delay (`620–1700ms`) elapses, checked on `ID_TIMER_CLOCK` (100ms), while displaying an animated `Thinking...` status.

---

## 3. Web Edition Architecture (`docs/`)

Currently implemented as a single self-contained IIFE (`docs/chess_app.js`, ~530 lines) driving:
- `ChessEngine`: Board array, legal move generator, castling, en passant, promotion, draw detection, SAN (partial).
- `alphaBeta` / `searchBest`: Depth 1–3 synchronous search + Threat Radar + `isMoveUnsafe`.
- `SoundFx`: Web Audio API procedural wood/chime synthesizer.
- `render(now)`: `requestAnimationFrame` Canvas2D renderer matching the C++ vector piece artwork, eval sparkline graph, arrows, capture particles, and checkmate fireworks.

### Known Architectural Gaps (Targeted in Phases 1–2)
- JS AI runs **synchronously on the main UI thread** (must move to a Web Worker in Phase 2).
- JS engine lacks **Quiescence Search**, **Transposition Table**, and **SAN piece disambiguation**.
- No **browser persistence** (`localStorage`/`IndexedDB`) yet.
- No **shared cross-engine test harness** verifying C++ and JS parity.

---

## 4. Build & Toolchain
- **Compiler**: Auto-detects `g++` or Visual Studio 2019/2022 BuildTools (`cl.exe`, `/std:c++17 /O2 /W4`).
- **Commands**:
  - `cmd /c build.bat` -> builds `chess_coach.exe` and `chess_coach_2d.exe`
  - `cmd /c build_tests.bat` -> compiles and runs `tests/test_chess.cpp` (`chess_tests.exe`)
  - `node --check docs/chess_app.js` -> validates browser JS syntax
