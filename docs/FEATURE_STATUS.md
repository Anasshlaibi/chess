# Feature Status Inventory — Chess Coach Pro

> Honest audit of every feature across the **Native C++ App** and **Web Edition (`docs/`)** as of Phase 0 (`6321480`).
> Legend: **Working** = implemented & verified · **Partial** = exists with known gaps · **UI-Only** = element exists in DOM/UI without full behavior · **Not Implemented** = planned in roadmap.

| Feature | Native C++ (`chess_coach_2d.exe`) | Web Edition (`docs/`) | Notes & Known Gaps |
|---|---|---|---|
| **FIDE Rules (Castling, EP, Promo, Check/Mate/Stalemate)** | **Working** (Perft verified) | **Working** (not yet Perft tested) | Shared C++/JS Perft test suite needed in Phase 1. |
| **Draw Rules (50-move, 3-fold, Insufficient Material)** | **Working** (tested) | **Working** (untested) | Both handle same-color bishops; needs automated JS tests. |
| **FEN Import / Export** | **Working** (`loadFen`, `toFen`) | **Partial** (`loadFen` only) | Web engine lacks `toFen()` export. |
| **SAN Notation** | **Working** (full disambiguation) | **Partial** | Web `uciToSan()` omits piece disambiguation (e.g., `Nbd2`). |
| **PGN Export / Import** | **Partial** (Export SAN PGN) | **Not Implemented** | Neither edition supports PGN import yet; Web lacks PGN export. |
| **Save / Load Local Game** | **Working** (`moves_save.txt`) | **Not Implemented** | Web loses game on refresh; needs `localStorage`/`IndexedDB`. |
| **Embedded AI Engine** | **Working** (Alpha-Beta + QSearch + TT + PSTs, 10 levels) | **Partial** (Depth 1–3 sync Alpha-Beta) | Web AI lacks QSearch, TT, and runs on main thread (no Web Worker). |
| **Stockfish Integration** | **Working** (`UciClient` if `stockfish.exe` present) | **Not Implemented** | Optional Stockfish WASM for deep analysis planned in Phase 2. |
| **Humanized Bot Pacing** | **Working** (620–1700ms + Thinking indicator) | **Working** (680–1580ms + Thinking pill) | Works in both editions. |
| **Per-Move Grading (Both Sides)** | **Working** (9 grades, win% + mate-aware) | **Partial** (9 grades, no mate-in-N override) | Web uses depth-2 sync eval; needs Worker + mate awareness. |
| **Beginner Threat Radar & Danger Dots** | **Working** (tested) | **Working** | Detects hanging pieces & unsafe legal squares. |
| **2-Step Prediction Arrows (`H`)** | **Working** (Cyan + Dashed Red) | **Working** (Cyan + Dashed Red) | Solid cyan suggested move + dashed red predicted reply. |
| **Board Themes (4) & Reference Piece Artwork** | **Working** (Zero-flicker GDI+) | **Working** (Canvas2D vector) | Classic Caramel default + Emerald, Midnight, Obsidian. |
| **Dual-Piece Castling Animation** | **Working** | **Partial** | Web animates King only; Rook teleports. |
| **Drag-and-Drop Pieces** | **Working** | **Not Implemented** | Web currently supports click/tap-to-move only. |
| **Captured Pieces & Material Advantage** | **Working** | **UI-Only** | `#topCaptured` / `#botCaptured` exist in `docs/index.html` but are not populated in `docs/chess_app.js`. |
| **Move History Review Scrubbing** | **Working** (`Left`/`Right`/`Home`/`End`) | **UI-Only** | Web "Review" button closes modal but does not scrub plies yet. |
| **Chess Clocks (Casual, 5+3, 10+5)** | **Working** | **Working** | Low-time visual alert & timeout handling. |
| **Premoves** | **Working** | **Working** | Queued crimson highlight executes after bot move. |
| **Built-in Tactical Puzzles** | **Working** (10 verified puzzles) | **Working** (10 puzzles) | Needs motif categories, daily puzzle, & adaptive progression (Phase 3). |
| **Dedicated Post-Game Analysis Mode** | **Not Implemented** | **Not Implemented** | Planned in Phase 2. |
| **Player Stats Dashboard (Multi-Game)** | **Not Implemented** | **Not Implemented** | Planned in Phases 2–3. |
| **Online Multiplayer, Auth, Rooms, Ratings** | **Not Implemented** | **Not Implemented** | Planned in Phase 4. |
