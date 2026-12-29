---
name: project-architecture
description: Authoritative architecture guide for Chess Coach Pro (dual C++17 native Windows app + static GitHub Pages web edition). Read before modifying modules, build scripts, or adding new subsystems.
---

# Project Architecture — Chess Coach Pro

## 1. Repository Structure

```text
final_project_chess/
├── AGENTS.md                   # Entry point & mandatory rules for all AI coding agents
├── README.md                   # Project overview, build & GitHub Pages setup
├── build.bat                   # Auto-detects MSVC BuildTools (VS 2019/2022) or MinGW g++
├── build_tests.bat             # Compiles and executes tests/test_chess.cpp
├── include/                    # C++17 public headers
│   ├── ChessEngine.h           # FIDE rules, FEN, Zobrist, SAN, PGN, Perft
│   ├── SearchEngine.h          # Embedded Negamax/Alpha-Beta/QSearch/TT + Threat Radar
│   ├── CoachAnalyzer.h         # Win% accuracy, 9 move grades, 70+ ECO openings
│   ├── UciClient.h             # Optional Win32 pipe client for external Stockfish UCI
│   └── Puzzles.h               # 10 verified built-in tactical puzzles
├── src/                        # C++17 implementations
│   ├── ChessEngine.cpp
│   ├── SearchEngine.cpp
│   ├── CoachAnalyzer.cpp
│   ├── UciClient.cpp
│   ├── chess_motion_gfx.h      # Header-only Win32 GDI+ 3D tabletop, pieces, VFX, SoundFx
│   ├── main.cpp                # CLI target -> chess_coach.exe
│   └── main_gui.cpp            # Win32 GUI target -> chess_coach_2d.exe
├── tests/
│   └── test_chess.cpp          # 131-assertion C++ unit, Perft, AI, and puzzle test suite
├── docs/                       # Static GitHub Pages web app + living architecture docs
│   ├── index.html              # Web UI shell
│   ├── styles.css              # Design system & responsive styles
│   ├── chess_app.js            # Browser engine, AI, Canvas2D renderer, Web Audio
│   ├── PROJECT_ARCHITECTURE.md
│   ├── DEVELOPMENT_ROADMAP.md
│   ├── FEATURE_STATUS.md
│   └── TECHNICAL_DECISIONS.md
└── skills/                     # Persistent domain skills for coding agents
```

## 2. Dual-Runtime Architecture

The repository maintains **two separate runtimes** that must stay behaviorally consistent:

1. **Native Windows Desktop (C++17 + Win32 + GDI+ + WinMM)**
   - **Core Logic Layer** (`ChessEngine`, `SearchEngine`, `CoachAnalyzer`, `Puzzles`): Pure standard C++17, OS-independent except `UciClient` (Win32 pipes).
   - **CLI Layer** (`src/main.cpp`): Synchronous terminal loop using `UciClient` when `stockfish.exe` is found, otherwise `SearchEngine`.
   - **GUI Layer** (`src/main_gui.cpp` + `src/chess_motion_gfx.h`): Single UI thread with persistent cached GDI backbuffer (`WS_CLIPCHILDREN`) + dedicated background worker thread (`workerLoop`) communicating via `std::queue` + `PostMessageW(WM_APP_ENGINE_DONE)` and generation counters (`g_gameGen`) to discard stale jobs.

2. **Web Edition (`docs/index.html`, `docs/styles.css`, `docs/chess_app.js`)**
   - Served directly as static files by GitHub Pages (`main` branch, `/docs` folder).
   - Currently a zero-dependency vanilla JS IIFE containing `ChessEngine`, `alphaBeta` search, Canvas2D renderer, and Web Audio synthesizer.
   - **Planned evolution (Phases 1–2):** Modularize `docs/` into ES modules (`engine.js`, `ai-worker.js`, `coach.js`, `ui.js`, `storage.js`), move AI search into a **Web Worker**, and optionally integrate Stockfish WASM for deep analysis while keeping the lightweight engine for instant gameplay.

## 3. Build & Verification Commands

- **Build CLI + GUI (Windows):** `cmd /c build.bat` (must compile with **0 warnings** under MSVC `/W4` or GCC `-Wall -Wextra`).
- **Run C++ Test Suite:** `cmd /c build_tests.bat` (runs `chess_tests.exe`, currently 131/131 passing).
- **Check Web JS Syntax:** `node --check docs/chess_app.js`.

## 4. Architecture Constraints & Rules

- **Zero external runtime DLLs** for the native Windows binaries (`chess_coach_2d.exe` links only Windows system libs: `gdiplus`, `gdi32`, `user32`, `comctl32`, `winmm`).
- **Never block the UI thread**: C++ engine work must run on `workerLoop` with `g_gameGen` cancellation; browser search above depth 2 must move to a Web Worker.
- **No `using namespace Gdiplus;`** in C++ headers or `.cpp` files (collides with `enum class Color` in `ChessEngine.h` on MSVC).
- **Preserve working features**: Never delete or rewrite `ChessEngine`, `SearchEngine`, `CoachAnalyzer`, `UciClient`, or `chess_motion_gfx.h` from scratch — refactor incrementally.
- **Adding new modules**: Keep new C++ modules in `include/` + `src/` and register them in `build.bat` and `build_tests.bat`. Keep new Web modules inside `docs/` so GitHub Pages continues to deploy with zero build pipeline unless a build step is explicitly approved.
